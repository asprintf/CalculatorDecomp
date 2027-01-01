#!/usr/bin/env python3
"""Fast, clean, ARM926EJ-S GCC 4.4.1 C permuter for CalculatorDecomp.

Unlike stock decomp-permuter (MIPS-tuned, mutates preprocessed headers, injects
fake volatile / new_var / if(1) / UB), this tool:
  - Freezes everything outside the target function body (headers, prototypes,
    structs, globals, and CFLAGS stay identical to `make match`).
  - Applies only clean, idiomatic C transforms (decl/stmt reorder, if/else
    polarity, loop forms, switch case order, commutative/comparison flips,
    assign forms, pointer/index, literal u-suffix, ternary<->if, single-use
    sink, clean local signedness), and rewrites of which variables exist: local
    copy of a parameter, separate loop counter, named argument or result,
    do/while <-> for, register base pointer. --aggressive adds integer widths,
    dropped casts and branch hints; results using those are marked [CHECK] and
    may change behaviour, so read the diff and run `make test`.
  - Searches until the time is up or nothing is left to try: states that compile to the same code
    share two beam slots, and the others wait in a pool.
  - Scores directly in memory with tools/match_c.py + tools/match_lib.py
    (no objdump, no shell wrapper, no pycparser), with an ARM-aware cost:
      0 = exact match_c.py byte-match
      12 = same ARM opcode/cond/imm, different register (regalloc swap)
      25 = same opcode family, different cond/imm/target
      100 = mismatched/inserted/deleted instruction
  - Strips unrelated non-target function bodies for fast GCC iteration, then
    re-verifies every winner and every 0-score match against the FULL TU.
  - Optional --diag runs safe compiler-pass ablations (diagnostic only — never
    modifies project files) to pinpoint which GCC pass explains the gap.

usage:
  tools/arm_permuter.py FUNC [FUNC ...] [-t SECS] [-j JOBS] [--diag] [--aggressive]
"""
import argparse
import concurrent.futures
import difflib
import hashlib
import os
import random
import re
import struct
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import build
import match_c

DEFAULT_ROM = ROOT / "rom/btrom.img.tns"
RAM_TMP = Path("/dev/shm") if Path("/dev/shm").is_dir() else None

# Safe-only vs check-needed transform tags.
CHECK_TAGS = {"stmt_swap_loose", "local_type", "lit_suffix", "hoist_expr", "cond_reorder_mem", "early_ret", "decl_move", "stmt_move",
              "drop_cast", "narrow_local", "branch_hint", "name_result", "split_counter_inner"}

# Diagnostic-only GCC pass flags (never applied to repo files).
DIAG_FLAGS = [
    "-fno-schedule-insns",
    "-fno-schedule-insns2",
    "-fno-sched-interblock",
    "-fno-ivopts",
    "-fno-tree-fre",
    "-fno-tree-sink",
    "-fno-tree-ter",
    "-fno-if-conversion",
    "-fno-if-conversion2",
    "-fno-cse-follow-jumps",
    "-fno-rerun-cse-after-loop",
    "-fno-caller-saves",
    "-fno-strict-aliasing",
    "-fno-guess-branch-probability",
    "-fno-gcse",
    "-fno-peephole2",
    "-fno-tree-dominator-opts",
    "-fno-unroll-loops",
]

C_KEYWORDS = {
    "if", "else", "for", "while", "do", "switch", "case", "default", "return",
    "break", "continue", "goto", "sizeof", "struct", "union", "enum", "typedef",
    "unsigned", "signed", "int", "short", "long", "char", "void", "const",
    "volatile", "static", "extern", "register", "inline", "float", "double",
}

DECL_START_RE = re.compile(
    r"^\s*(?:const\s+|register\s+|unsigned\s+|signed\s+|struct\s+\w+\s+|union\s+\w+\s+|"
    r"enum\s+\w+\s+|void|char|short|int|long|float|double|size_t|uint\d+_t|int\d+_t)\b"
)


# ---------------------------------------------------------------------------
# Fast brace/comment-aware C utilities
# ---------------------------------------------------------------------------

def _scan_tokens_spans(text):
    """Yield (kind, start, end) where kind in {'code','str','chr','cmt'}."""
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c == "/" and i + 1 < n and text[i + 1] == "/":
            j = text.find("\n", i + 2)
            j = n if j == -1 else j + 1
            yield "cmt", i, j
            i = j
        elif c == "/" and i + 1 < n and text[i + 1] == "*":
            j = text.find("*/", i + 2)
            j = n if j == -1 else j + 2
            yield "cmt", i, j
            i = j
        elif c == '"':
            j = i + 1
            while j < n:
                if text[j] == "\\":
                    j += 2
                elif text[j] == '"':
                    j += 1
                    break
                else:
                    j += 1
            yield "str", i, j
            i = j
        elif c == "'":
            j = i + 1
            while j < n:
                if text[j] == "\\":
                    j += 2
                elif text[j] == "'":
                    j += 1
                    break
                else:
                    j += 1
            yield "chr", i, j
            i = j
        else:
            j = i + 1
            while j < n and text[j] not in "\"'/":
                j += 1
            yield "code", i, j
            i = j


def find_matching_brace(text, open_pos):
    """Return index of '}' matching '{' at open_pos, or -1."""
    depth = 0
    for kind, s, e in _scan_tokens_spans(text[open_pos:]):
        if kind != "code":
            continue
        seg = text[open_pos + s : open_pos + e]
        for k, ch in enumerate(seg):
            if ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return open_pos + s + k
    return -1


def find_matching_paren(text, open_pos):
    depth = 0
    for kind, s, e in _scan_tokens_spans(text[open_pos:]):
        if kind != "code":
            continue
        seg = text[open_pos + s : open_pos + e]
        for k, ch in enumerate(seg):
            if ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
                if depth == 0:
                    return open_pos + s + k
    return -1


def mask_noncode(text):
    """Return same-length string with comments/strings/chars replaced by spaces."""
    buf = list(text)
    nb = len(buf)
    for kind, s, e in _scan_tokens_spans(text):
        if kind != "code":
            for i in range(s, min(e, nb)):
                if buf[i] != "\n":
                    buf[i] = " "
    return "".join(buf)


def find_func_span(src_text, func_name):
    """Return (def_start, brace_open, brace_close) for func_name in src_text."""
    pat = re.compile(
        r"^(?!extern\b|typedef\b)[A-Za-z_][^;{}()\n:]*?\b" + re.escape(func_name) + r"\s*\([^;{}/]*\)\s*\{",
        re.M,
    )
    m = pat.search(src_text)
    if not m:
        # Fallback for multiline signatures.
        pat2 = re.compile(
            r"^(?!extern\b|typedef\b)[A-Za-z_][^;{}]*?\b" + re.escape(func_name) + r"\s*\([^;{}]*\)\s*\{",
            re.M | re.S,
        )
        m = pat2.search(src_text)
    if not m:
        return None
    brace_open = m.end() - 1
    brace_close = find_matching_brace(src_text, brace_open)
    if brace_close < 0:
        return None
    return m.start(), brace_open, brace_close


def find_source_file(func_name):
    for p in sorted((ROOT / "src").rglob("*.c")):
        txt = p.read_text(errors="replace")
        if func_name in txt and find_func_span(txt, func_name) is not None:
            return p, txt
    return None, None


def make_fast_tu(src_text, func_name, def_start, brace_open, brace_close):
    """Replace other non-static function definitions with prototypes for speed.

    Keeps all includes, structs, globals, macros, static helpers, and the target
    function untouched. Returns (prefix_before_body, target_body, suffix_after_body).
    """
    target_body = src_text[brace_open + 1 : brace_close]
    # Collect identifiers referenced in target body so we keep any static helper it calls.
    called_or_used = set(re.findall(r"\b[A-Za-z_]\w*\b", target_body))
    parts = []
    pos = 0
    pat = re.compile(r"^[A-Za-z_][^;{}()\n#:]*?\b(\w+)\s*\([^;{}]*\)\s*\{", re.M | re.S)
    spans = []
    for m in pat.finditer(src_text):
        s = m.start()
        if s == def_start:
            continue
        hdr = m.group(0)
        name = m.group(1)
        if name in C_KEYWORDS:
            continue
        if re.search(r"\b(inline|always_inline)\b", hdr):
            continue
        if re.search(r"\bstatic\b", hdr) and name in called_or_used:
            continue
        if name in called_or_used:
            continue
        bo = m.end() - 1
        bc = find_matching_brace(src_text, bo)
        if bc < 0 or (s < def_start < bc):
            continue
        # Only strip top-level definitions (check brace depth at s is 0).
        if src_text[:s].count("{") != src_text[:s].count("}"):
            continue
        spans.append((s, bo, bc, hdr[:-1].rstrip() + ";"))
    # Filter overlapping spans and ensure non-target.
    spans.sort()
    clean = []
    last_end = 0
    for s, bo, bc, proto in spans:
        if s >= last_end and not (s <= def_start <= bc) and not (def_start <= s <= brace_close):
            clean.append((s, bo, bc, proto))
            last_end = bc + 1

    def rebuild(region_start, region_end):
        out = []
        p = region_start
        for s, bo, bc, proto in clean:
            if s >= region_start and bc < region_end:
                out.append(src_text[p:s])
                out.append(proto)
                p = bc + 1
        out.append(src_text[p:region_end])
        return "".join(out)

    # Also skip stripping if any span crosses inside target — already filtered.
    fast_prefix = rebuild(0, brace_open + 1)
    fast_suffix = rebuild(brace_close, len(src_text))
    # Preserve line continuity around comments/macros safely.
    return fast_prefix, target_body, fast_suffix


# ---------------------------------------------------------------------------
# ARM-aware fast scoring
# ---------------------------------------------------------------------------

def _arm_shape(tok):
    """Return (family, shape_no_regs, full_key) for a match_c token."""
    if isinstance(tok, int):
        w = tok
        cond = (w >> 28) & 0xF
        opclass = (w >> 25) & 0x7
        if (w & 0x0FFFFFF0) == 0x012FFF10:  # bx
            return ("BX", (cond, "BX"), "bx")
        if opclass in (0, 1):
            # Data processing / multiply / halfword
            if opclass == 0 and (w & 0x00000090) == 0x00000090:
                # mul/mla/ldrh/strh/ldrsb/ldrsh
                if (w & 0x0FC000F0) in (0x00000090, 0x00200090):
                    return ("MUL", (cond, (w >> 20) & 0xF), "mul")
                return ("MEMH", (cond, (w >> 20) & 0x5, (w >> 4) & 0xF, w & 0xF00), "memh")
            if opclass == 0 and (w & 0x0FBF0FFF) == 0x010F0000:
                return ("MRS", (cond, "MRS"), "mrs")
            if opclass == 0 and (w & 0x0FB00000) == 0x03200000:
                return ("MSR", (cond, "MSR"), "msr")
            dp = (w >> 21) & 0xF
            sbit = (w >> 20) & 1
            if opclass == 1:
                # imm12 field kept
                return ("DPI", (cond, dp, sbit, w & 0xFFF), f"dpi_{dp}")
            # reg shift kept
            shift = (w >> 4) & 0xFF
            return ("DPR", (cond, dp, sbit, shift), f"dpr_{dp}")
        if opclass in (2, 3):
            # ldr/str/ldrb/strb
            flags = ((w >> 20) & 0x3F)  # P,U,B,W,L
            off = w & 0xFFF if opclass == 2 else ((w >> 4) & 0xFF)
            return ("MEM", (cond, opclass, flags, off), f"mem_{flags & 1}")
        if opclass == 4:
            # ldm/stm (exact reglist differs if regalloc changes)
            flags = (w >> 20) & 0x1F
            return ("LDM", (cond, flags), f"ldm_{flags & 1}")
        if opclass == 7:
            return ("SYS", (cond, (w >> 20) & 0xF), "sys")
        return ("RAW", (cond, opclass), f"op_{opclass}")
    if isinstance(tok, tuple):
        tag = tok[0]
        if tag == "LDR":
            # ("LDR", rd, flags, lit)
            return ("LDRL", (tok[2], tok[3]), "ldrl")
        if tag == "ADR":
            return ("ADR", ("ADR",), "adr")
        if tag == "BL":
            return ("BL", (tok[1],), "bl")
        if tag == "JT":
            return ("JT", (tok[1],), "jt")
        if isinstance(tag, tuple) and tag[0] == "B":
            return ("B", (tag[1],), "b")
        return ("TUP", (tag,), str(tag))
    return ("OTH", (tok,), "oth")


def tok_cost(a, b):
    if a == b:
        return 0
    fa, sa, ka = _arm_shape(a)
    fb, sb, kb = _arm_shape(b)
    if fa == fb and sa == sb:
        return 12  # Pure register allocation swap!
    if fa == fb and ka == kb:
        return 25  # Same opcode family, different cond/imm/target
    if {fa, fb} <= {"DPI", "DPR"} or {fa, fb} <= {"MEM", "MEMH", "LDRL"}:
        return 45
    return 100


def score_tokens(mine, theirs, status, ratio):
    if status == "match":
        return 0, {"exact": len(theirs), "reg": 0, "op": 0, "diff": 0, "dlen": 0, "ratio": 1.0}
    dlen = len(mine) - len(theirs)
    sm = difflib.SequenceMatcher(None, mine, theirs, autojunk=False)
    cost = 30 * abs(dlen)
    exact = reg = op = diff = 0
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            exact += i2 - i1
        elif tag == "replace":
            l1, l2 = i2 - i1, j2 - j1
            n = min(l1, l2)
            for k in range(n):
                c = tok_cost(mine[i1 + k], theirs[j1 + k])
                cost += c
                if c == 12:
                    reg += 1
                elif c in (25, 45):
                    op += 1
                else:
                    diff += 1
            extra = abs(l1 - l2)
            cost += 100 * extra
            diff += extra
        else:
            extra = (i2 - i1) + (j2 - j1)
            cost += 100 * extra
            diff += extra
    if cost == 0:
        cost = 1  # Ensure non-match never scores 0 (e.g. trailing literal bytes)
    return cost, {
        "exact": exact,
        "reg": reg,
        "op": op,
        "diff": diff,
        "dlen": dlen,
        "ratio": ratio,
    }


def compile_and_score(gcc, flags, tu_text, func_name, addr, rom, out_dir, idx, debug=False):
    obj_path = out_dir / f"c_{idx}.o"
    cmd = [str(gcc)] + flags + ["-x", "c", "-", "-c", "-o", str(obj_path)]
    try:
        res = subprocess.run(cmd, input=tu_text, text=True, capture_output=True, timeout=5)
    except subprocess.TimeoutExpired:
        return None
    if res.returncode != 0:
        if debug:
            print(res.stderr.strip()[:600])
        return None
    try:
        obj = match_c.ObjFuncs(obj_path)
        if func_name not in obj.funcs:
            return None
        status, ratio, note, toks = match_c.compare(rom, obj, func_name, addr)
        if not toks:
            return None
        mine, theirs = toks
        cost, info = score_tokens(mine, theirs, status, ratio)
        info["status"] = status
        info["note"] = note
        info["mine"] = mine
        info["theirs"] = theirs
        info["code"] = hash(tuple(mine))
        return cost, info
    except Exception:
        return None
    finally:
        try:
            obj_path.unlink()
        except OSError:
            pass


# ---------------------------------------------------------------------------
# Clean statement / block splitter
# ---------------------------------------------------------------------------

def split_top_level_items(block_body):
    """Split a block body into a list of (raw_item, kind) preserving trivia.

    Each item includes its leading whitespace/comments so joining items
    reproduces the exact original text. kind in {'decl','stmt','block','case','label','blank'}.
    """
    items = []
    n = len(block_body)
    masked = mask_noncode(block_body)
    i = 0
    brace = 0
    paren = 0
    start = 0

    def classify(s):
        st = mask_noncode(s).strip()
        if not st:
            return "blank"
        if re.match(r"^(case\b[^:]*:|default\s*:)", st):
            return "case"
        if re.match(r"^[A-Za-z_]\w*\s*:(?!:)", st):
            return "label"
        if re.match(r"^(if|else|for|while|do|switch)\b", st):
            return "block"
        if st.startswith("{"):
            return "block"
        if DECL_START_RE.match(st) and "(" not in st.split("=")[0]:
            return "decl"
        return "stmt"

    while i < n:
        ch = masked[i]
        if ch == "(":
            paren += 1
        elif ch == ")":
            paren = max(0, paren - 1)
        elif ch == "{":
            brace += 1
        elif ch == "}":
            brace = max(0, brace - 1)
            if brace == 0 and paren == 0:
                # Check if followed by 'else' or 'while (...) ;' (do-while)
                j = i + 1
                while j < n and masked[j].isspace():
                    j += 1
                rest = masked[j:]
                if rest.startswith("else") and (len(rest) == 4 or not (rest[4].isalnum() or rest[4] == "_")):
                    i = j
                    continue
                if masked[start:i].lstrip().startswith("do") and rest.startswith("while"):
                    i = j
                    continue
                items.append((block_body[start : i + 1], classify(block_body[start : i + 1])))
                start = i + 1
        elif ch == ";" and brace == 0 and paren == 0:
            # Handle trailing single-line comment on same line.
            j = i + 1
            while j < n and block_body[j] in " \t":
                j += 1
            if j + 1 < n and block_body[j : j + 2] == "//":
                nl = block_body.find("\n", j)
                j = n if nl == -1 else nl
            items.append((block_body[start:j], classify(block_body[start:j])))
            start = j
            i = j - 1
        elif ch == ":" and brace == 0 and paren == 0:
            seg = masked[start : i + 1].strip()
            if re.match(r"^(case\b[^:]*:|default\s*:|[A-Za-z_]\w*\s*:)$", seg):
                items.append((block_body[start : i + 1], classify(block_body[start : i + 1])))
                start = i + 1
        i += 1
    if start < n:
        items.append((block_body[start:], classify(block_body[start:])))
    return items


def _idents(code):
    return {w for w in re.findall(r"\b[A-Za-z_]\w*\b", mask_noncode(code)) if w not in C_KEYWORDS}


def _has_call_or_ptr(code):
    m = mask_noncode(code)
    return bool(re.search(r"\b[A-Za-z_]\w*\s*\(|->|\*|\[|volatile|\+\+|--", m))


def _is_pure_atom(expr):
    e = expr.strip()
    if not e:
        return False
    m = mask_noncode(e)
    if any(op in m for op in ("=", "++", "--", ",", ";", "?", ":")):
        return False
    # Allow identifiers, numbers, member access, simple casts/parens, array index.
    return bool(re.match(r"^[A-Za-z0-9_.\s\-\>\[\]\(\)\~]+$", m)) and not re.search(r"\b[A-Za-z_]\w*\s*\(", m)


def negate_cond(cond):
    c = cond.strip()
    # Strip balanced outer parens if they wrap the whole expression.
    while c.startswith("(") and find_matching_paren(c, 0) == len(c) - 1:
        c = c[1:-1].strip()
    if c.startswith("!") and len(c) > 1:
        inner = c[1:].strip()
        if inner.startswith("(") and find_matching_paren(inner, 0) == len(inner) - 1:
            return inner[1:-1].strip()
        if re.match(r"^[A-Za-z_]\w*$", inner):
            return inner
    # Top-level comparison flip (only if no top-level && / ||).
    m = mask_noncode(c)
    depth = 0
    top_logic = False
    top_cmp = None
    i = 0
    while i < len(m):
        ch = m[i]
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        elif depth == 0:
            if m[i : i + 2] in ("&&", "||"):
                top_logic = True
                break
            if m[i : i + 2] in ("==", "!=", "<=", ">=") and top_cmp is None:
                top_cmp = (i, i + 2, m[i : i + 2])
                i += 1
            elif ch in ("<", ">") and (i == 0 or m[i - 1] not in "<>-") and (i + 1 >= len(m) or m[i + 1] not in "<>="):
                if top_cmp is None:
                    top_cmp = (i, i + 1, ch)
        i += 1
    if not top_logic and top_cmp is not None:
        s, e, op = top_cmp
        inv = {"==": "!=", "!=": "==", "<": ">=", ">=": "<", "<=": ">", ">": "<="}[op]
        lhs, rhs = c[:s].strip(), c[e:].strip()
        return f"{lhs} {inv} {rhs}"
    if not top_logic and re.match(r"^[A-Za-z_]\w*$", c):
        return f"!{c}"
    return f"!({c})"


def _find_top_level_op(expr, ops):
    """Find first top-level occurrence of any op in ops outside parens/brackets."""
    m = mask_noncode(expr)
    depth = 0
    ops_sorted = sorted(ops, key=len, reverse=True)
    i = 0
    while i < len(m):
        ch = m[i]
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        elif depth == 0:
            for op in ops_sorted:
                if m.startswith(op, i):
                    # Guard against matching '<' inside '<=' or '<<', '&' inside '&&', etc.
                    prev = m[i - 1] if i > 0 else " "
                    nxt = m[i + len(op)] if i + len(op) < len(m) else " "
                    if op in ("&", "|", "<", ">") and (prev == op or nxt == op):
                        continue
                    if op in ("<", ">") and (nxt == "=" or (op == ">" and prev == "-")):
                        continue
                    if op == "=" and (prev in "=!<>+-*/%&|^" or nxt == "="):
                        continue
                    if op == "*" and prev in "(=,+*-/%&|^!~?:;":
                        continue
                    if op == "+" and (prev == "+" or nxt == "+" or nxt == "="):
                        continue
                    if op == "-" and (prev == "-" or nxt == "-" or nxt in "=>"):
                        continue
                    return i, op
        i += 1
    return -1, None


def _split_leading_ws(s):
    m = re.match(r"^(\s*)", s)
    ws = m.group(1) if m else ""
    return ws, s[len(ws):]


# ---------------------------------------------------------------------------
# Clean C mutation generators
# ---------------------------------------------------------------------------

def gen_transforms(body, aggressive=False, params=()):
    """Generate list of (tag, new_body) clean 1-step transforms."""
    out = []
    seen = {body}

    def emit(tag, new_b):
        if new_b != body and new_b not in seen:
            seen.add(new_b)
            out.append((tag, new_b))

    def walk_block(text, offset, depth=0):
        """Generate transforms within a block body (text[offset:...])."""
        if depth > 4:
            return
        items = split_top_level_items(text)

        def replace_items(new_items):
            return "".join(raw for raw, _ in new_items)

        # 1. Decl reorder (safe: second decl must not depend on first)
        for i in range(len(items) - 1):
            r1, k1 = items[i]
            r2, k2 = items[i + 1]
            if k1 == "decl" and k2 == "decl":
                ws1, c1 = _split_leading_ws(r1)
                ws2, c2 = _split_leading_ws(r2)
                m1 = re.match(r".*?\b(\w+)\s*(?:=|\[|;)", mask_noncode(c1))
                m2 = re.match(r".*?=\s*(.+);", c2, re.S)
                if m1 and m2 and m1.group(1) in _idents(m2.group(1)):
                    continue
                if m1 and m1.group(1) in _idents(c2):
                    continue
                ni = list(items)
                ni[i] = (ws1 + c2, k2)
                ni[i + 1] = (ws2 + c1, k1)
                yield "decl_swap", replace_items(ni)

        # 2. Decl init split: `T x = expr;` -> `T x; ... x = expr;`
        for i in range(len(items)):
            r, k = items[i]
            if k != "decl":
                continue
            ws, c = _split_leading_ws(r)
            if "," in mask_noncode(c):
                continue
            m = re.match(r"^((?:const\s+|unsigned\s+|signed\s+|struct\s+\w+\s+|[\w]+\s+)+\*?)\s*(\w+)\s*=\s*(.+);(\s*(?://.*)?)$", c, re.S)
            if not m:
                continue
            ty, var, expr, trail = m.groups()
            if "{" in expr:
                continue
            # Split right here (and optionally sink before first use).
            ni = list(items)
            ni[i] = (f"{ws}{ty.strip()} {var};{trail}{ws}{var} = {expr.strip()};", "decl")
            yield "decl_split", replace_items(ni)
            # Sink assignment to right before first use of var (skip if expr calls fn).
            if not _has_call_or_ptr(expr) or aggressive:
                expr_ids = _idents(expr)
                for j in range(i + 1, len(items)):
                    rj, kj = items[j]
                    if kj == "decl":
                        if var in _idents(rj):
                            break
                        continue
                    if kj in ("case", "label"):
                        break
                    r_ids = _idents(rj)
                    if var in r_ids:
                        wsj, cj = _split_leading_ws(rj)
                        ni2 = list(items)
                        ni2[i] = (f"{ws}{ty.strip()} {var};{trail}", "decl")
                        ni2[j] = (f"{wsj}{var} = {expr.strip()};{wsj}{cj}", kj)
                        yield ("decl_split" if not _has_call_or_ptr(expr) else "stmt_swap_loose"), replace_items(ni2)
                        break
                    if any(v in r_ids for v in expr_ids) and re.search(r"=(?!=)|\+\+|--", mask_noncode(rj)):
                        break

        # 3. Decl merge: `T x;` + `x = expr;` -> `T x = expr;`
        for i in range(len(items)):
            r, k = items[i]
            if k != "decl":
                continue
            ws, c = _split_leading_ws(r)
            m = re.match(r"^((?:unsigned\s+|signed\s+|struct\s+\w+\s+|[\w]+\s+)+\*?)\s*(\w+)\s*;(\s*(?://.*)?)$", c, re.S)
            if not m:
                continue
            ty, var, trail = m.groups()
            for j in range(i + 1, len(items)):
                rj, kj = items[j]
                if kj == "decl":
                    if var in _idents(rj):
                        break
                    continue
                if kj != "stmt":
                    break
                wsj, cj = _split_leading_ws(rj)
                ma = re.match(rf"^{re.escape(var)}\s*=\s*(.+);(\s*(?://.*)?)$", cj, re.S)
                if ma and var not in _idents(ma.group(1)):
                    ni = list(items)
                    ni[i] = (f"{ws}{ty.strip()} {var} = {ma.group(1).strip()};{trail}", "decl")
                    ni[j] = ("", "blank")
                    yield "decl_merge", replace_items(ni)
                break

        # 4. Statement swap (adjacent independent simple statements)
        for i in range(len(items) - 1):
            r1, k1 = items[i]
            r2, k2 = items[i + 1]
            if k1 != "stmt" or k2 != "stmt":
                continue
            ws1, c1 = _split_leading_ws(r1)
            ws2, c2 = _split_leading_ws(r2)
            if re.match(r"^(return|break|continue|goto)\b", c1) or re.match(r"^(return|break|continue|goto)\b", c2):
                continue
            id1, id2 = _idents(c1), _idents(c2)
            # Extract LHS if simple assignment `x = ...;`
            ml1 = re.match(r"^(\w+)\s*(?:[+\-*/%&|^]|<<|>>)?=(?!=)", c1)
            ml2 = re.match(r"^(\w+)\s*(?:[+\-*/%&|^]|<<|>>)?=(?!=)", c2)
            w1 = {ml1.group(1)} if ml1 else set()
            w2 = {ml2.group(1)} if ml2 else set()
            if (w1 & id2) or (w2 & id1) or (w1 & w2):
                continue
            if not _has_call_or_ptr(c1) and not _has_call_or_ptr(c2):
                if w1 and w2:
                    ni = list(items)
                    ni[i] = (ws1 + c2, k2)
                    ni[i + 1] = (ws2 + c1, k1)
                    yield "stmt_swap", replace_items(ni)
            elif aggressive:
                # Only allow call/ptr swap when no obvious shared identifier.
                if not (id1 & id2):
                    ni = list(items)
                    ni[i] = (ws1 + c2, k2)
                    ni[i + 1] = (ws2 + c1, k1)
                    yield "stmt_swap_loose", replace_items(ni)

        # 5. Assignment form toggles (`x += y` <-> `x = x + y`, `x++` <-> `++x` <-> `x += 1` <-> `x = x + 1`)
        for i, (r, k) in enumerate(items):
            if k != "stmt":
                continue
            ws, c = _split_leading_ws(r)
            mc = re.match(r"^(\w+)\s*(\+\+|--)\s*;(.*)$", c, re.S)
            if mc:
                v, op, tr = mc.groups()
                aop = "+" if op == "++" else "-"
                for repl in (f"{op}{v};{tr}", f"{v} {aop}= 1;{tr}", f"{v} = {v} {aop} 1;{tr}"):
                    ni = list(items); ni[i] = (ws + repl, k)
                    yield "assign_form", replace_items(ni)
            mp = re.match(r"^(\+\+|--)(\w+)\s*;(.*)$", c, re.S)
            if mp:
                op, v, tr = mp.groups()
                aop = "+" if op == "++" else "-"
                for repl in (f"{v}{op};{tr}", f"{v} {aop}= 1;{tr}", f"{v} = {v} {aop} 1;{tr}"):
                    ni = list(items); ni[i] = (ws + repl, k)
                    yield "assign_form", replace_items(ni)
            ma = re.match(r"^([A-Za-z_]\w*(?:\s*(?:\[[^\]]+\]|\.\w+|->\w+))?)\s*(\+=|-=|\|=|&=|\^=|<<=|>>=)\s*(.+);(.*)$", c, re.S)
            if ma:
                lhs, op, rhs, tr = ma.groups()
                if lhs.strip() == "1" or not re.match(r"^[A-Za-z_]\w*$", lhs.strip()):
                    pass
                else:
                    bop = op[:-1]
                    ni = list(items); ni[i] = (f"{ws}{lhs.strip()} = {lhs.strip()} {bop} ({rhs.strip()});{tr}", k)
                    yield "assign_form", replace_items(ni)
                    if rhs.strip() in ("1", "1u") and op in ("+=", "-="):
                        inc = "++" if op == "+=" else "--"
                        ni = list(items); ni[i] = (f"{ws}{lhs.strip()}{inc};{tr}", k)
                        yield "assign_form", replace_items(ni)
            me = re.match(r"^(\w+)\s*=\s*(\w+)\s*(\+|-|\||&|\^|<<|>>)\s*(.+);(.*)$", c, re.S)
            if me and me.group(1) == me.group(2):
                v, _, bop, rhs, tr = me.groups()
                ni = list(items); ni[i] = (f"{ws}{v} {bop}= {rhs.strip()};{tr}", k)
                yield "assign_form", replace_items(ni)

        # 6. Ternary <-> if/else on simple stmt
        for i, (r, k) in enumerate(items):
            if k != "stmt":
                continue
            ws, c = _split_leading_ws(r)
            mr = re.match(r"^return\s+([^?;]+)\?\s*([^:;]+):\s*([^;]+);(.*)$", c, re.S)
            if mr:
                cond, texpr, fexpr, tr = mr.groups()
                ni = list(items)
                ni[i] = (f"{ws}if ({cond.strip()}) return {texpr.strip()};{ws}else return {fexpr.strip()};{tr}", "block")
                yield "ternary_if", replace_items(ni)
            mx = re.match(r"^([A-Za-z_]\w*)\s*=\s*([^?;]+)\?\s*([^:;]+):\s*([^;]+);(.*)$", c, re.S)
            if mx:
                lhs, cond, texpr, fexpr, tr = mx.groups()
                ni = list(items)
                ni[i] = (f"{ws}if ({cond.strip()}) {lhs} = {texpr.strip()};{ws}else {lhs} = {fexpr.strip()};{tr}", "block")
                yield "ternary_if", replace_items(ni)

        # 7. Early-return if/else inside block: `if (c) return r; rest;` -> `if (!c) { rest; } else return r;`
        if aggressive:
            for i in range(len(items) - 1):
                r, k = items[i]
                if k != "block":
                    continue
                ws, c = _split_leading_ws(r)
                if not c.startswith("if") or "else" in mask_noncode(c):
                    continue
                op = c.find("(")
                cp = find_matching_paren(c, op) if op >= 0 else -1
                if cp < 0:
                    continue
                cond = c[op + 1 : cp]
                then_b = c[cp + 1 :].strip()
                if re.match(r"^return\b[^;]+;$", then_b) and all(kk in ("stmt", "block") for _, kk in items[i + 1 :]):
                    rest_s = "".join(rr for rr, _ in items[i + 1 :])
                    if rest_s.strip() and "return" in mask_noncode(rest_s):
                        ni = items[:i] + [(f"{ws}if ({negate_cond(cond)}) {{{rest_s}{ws}}} else {then_b}", "block")]
                        yield "early_ret", replace_items(ni)

        # 8. Block-level constructs: if/else flip, loops, switch case reorder, recursion
        for i, (r, k) in enumerate(items):
            if k != "block":
                continue
            ws, c = _split_leading_ws(r)

            # 8a. if (cond) { A } else { B }
            if re.match(r"^if\s*\(", c):
                op = c.find("(")
                cp = find_matching_paren(c, op)
                if cp < 0:
                    continue
                cond = c[op + 1 : cp]
                j = cp + 1
                while j < len(c) and c[j].isspace():
                    j += 1
                if j < len(c) and c[j] == "{":
                    bc = find_matching_brace(c, j)
                    if bc < 0:
                        continue
                    then_raw = c[j : bc + 1]
                    then_inner = c[j + 1 : bc]
                    after = c[bc + 1 :]
                    # Recurse inside then body
                    for tag, nt in walk_block(then_inner, 0, depth + 1):
                        ni = list(items)
                        ni[i] = (ws + c[: j + 1] + nt + c[bc:], k)
                        yield tag, replace_items(ni)
                    # Check else
                    me = re.match(r"^(\s*else\s*)", after)
                    if me:
                        erest = after[me.end() :]
                        if erest.startswith("{"):
                            ebc = find_matching_brace(erest, 0)
                            if ebc >= 0:
                                else_raw = erest[: ebc + 1]
                                else_inner = erest[1:ebc]
                                etrail = erest[ebc + 1 :]
                                # Flip if/else polarity!
                                ni = list(items)
                                ni[i] = (f"{ws}if ({negate_cond(cond)}) {else_raw}{me.group(1)}{then_raw}{etrail}", k)
                                yield "if_flip", replace_items(ni)
                                # Recurse inside else body
                                for tag, ne in walk_block(else_inner, 0, depth + 1):
                                    ni = list(items)
                                    ni[i] = (f"{ws}{c[:bc + 1]}{me.group(1)}{{{ne}}}{etrail}", k)
                                    yield tag, replace_items(ni)
                        elif re.match(r"^return\b", erest) and re.match(r"^\{\s*return\b[^;]+;\s*\}$", then_raw):
                            # if (c) { return A; } else return B; -> return c ? A : B;
                            ta = re.match(r"^\{\s*return\s+([^;]+);\s*\}$", then_raw).group(1)
                            tb = re.match(r"^return\s+([^;]+);", erest).group(1)
                            ni = list(items)
                            ni[i] = (f"{ws}return ({cond.strip()}) ? ({ta.strip()}) : ({tb.strip()});", "stmt")
                            yield "ternary_if", replace_items(ni)
                # Condition transforms inside if (...)
                for tag, nc in _cond_transforms(cond, aggressive):
                    ni = list(items)
                    ni[i] = (ws + c[: op + 1] + nc + c[cp:], k)
                    yield tag, replace_items(ni)

            # 8b. while (cond) { body }
            elif re.match(r"^while\s*\(", c):
                op = c.find("(")
                cp = find_matching_paren(c, op)
                if cp < 0:
                    continue
                cond = c[op + 1 : cp]
                j = cp + 1
                while j < len(c) and c[j].isspace():
                    j += 1
                if j < len(c) and c[j] == "{":
                    bc = find_matching_brace(c, j)
                    if bc < 0:
                        continue
                    inner = c[j + 1 : bc]
                    trail = c[bc + 1 :]
                    # while -> for
                    ni = list(items)
                    ni[i] = (f"{ws}for (; {cond.strip()}; ) {{{inner}}}{trail}", k)
                    yield "loop_form", replace_items(ni)
                    # while -> if (...) do { ... } while (...);
                    if len(cond) < 40 and not _has_call_or_ptr(cond):
                        ni = list(items)
                        ni[i] = (f"{ws}if ({cond.strip()}) {{ do {{{inner}}} while ({cond.strip()}); }}{trail}", k)
                        yield "loop_form", replace_items(ni)
                    for tag, nc in _cond_transforms(cond, aggressive):
                        ni = list(items)
                        ni[i] = (ws + c[: op + 1] + nc + c[cp:], k)
                        yield tag, replace_items(ni)
                    for tag, nt in walk_block(inner, 0, depth + 1):
                        ni = list(items)
                        ni[i] = (ws + c[: j + 1] + nt + c[bc:], k)
                        yield tag, replace_items(ni)

            # 8c. for (init; cond; step) { body }
            elif re.match(r"^for\s*\(", c):
                op = c.find("(")
                cp = find_matching_paren(c, op)
                if cp < 0:
                    continue
                hdr = c[op + 1 : cp]
                parts = hdr.split(";")
                j = cp + 1
                while j < len(c) and c[j].isspace():
                    j += 1
                if len(parts) == 3 and j < len(c) and c[j] == "{":
                    init_p, cond_p, step_p = [p.strip() for p in parts]
                    bc = find_matching_brace(c, j)
                    if bc < 0:
                        continue
                    inner = c[j + 1 : bc]
                    trail = c[bc + 1 :]
                    # for -> init; while (cond) { body step; } (if no continue)
                    if not re.search(r"\bcontinue\b", mask_noncode(inner)):
                        pre = f"{init_p}; " if init_p else ""
                        st = f" {step_p};" if step_p else ""
                        cw = cond_p if cond_p else "1"
                        ni = list(items)
                        ni[i] = (f"{ws}{pre}while ({cw}) {{{inner}{st}}}{trail}", k)
                        yield "loop_form", replace_items(ni)
                    # step ++i <-> i++
                    if re.match(r"^(\w+)\+\+$", step_p):
                        v = step_p[:-2]
                        ni = list(items)
                        ni[i] = (f"{ws}for ({init_p}; {cond_p}; ++{v}){c[cp + 1:]}", k)
                        yield "assign_form", replace_items(ni)
                    elif re.match(r"^\+\+(\w+)$", step_p):
                        v = step_p[2:]
                        ni = list(items)
                        ni[i] = (f"{ws}for ({init_p}; {cond_p}; {v}++){c[cp + 1:]}", k)
                        yield "assign_form", replace_items(ni)
                    elif re.match(r"^(\w+)--$", step_p):
                        v = step_p[:-2]
                        ni = list(items)
                        ni[i] = (f"{ws}for ({init_p}; {cond_p}; --{v}){c[cp + 1:]}", k)
                        yield "assign_form", replace_items(ni)
                    elif re.match(r"^--(\w+)$", step_p):
                        v = step_p[2:]
                        ni = list(items)
                        ni[i] = (f"{ws}for ({init_p}; {cond_p}; {v}--){c[cp + 1:]}", k)
                        yield "assign_form", replace_items(ni)
                    if cond_p:
                        for tag, nc in _cond_transforms(cond_p, aggressive):
                            ni = list(items)
                            ni[i] = (f"{ws}for ({init_p}; {nc}; {step_p}){c[cp + 1:]}", k)
                            yield tag, replace_items(ni)
                    for tag, nt in walk_block(inner, 0, depth + 1):
                        ni = list(items)
                        ni[i] = (ws + c[: j + 1] + nt + c[bc:], k)
                        yield tag, replace_items(ni)

            # 8d. do { body } while (cond);
            elif re.match(r"^do\s*\{", c):
                bo = c.find("{")
                bc = find_matching_brace(c, bo)
                if bc >= 0:
                    inner = c[bo + 1 : bc]
                    after = c[bc + 1 :]
                    mw = re.match(r"^(\s*while\s*\()", after)
                    if mw:
                        op = bc + 1 + mw.end() - 1
                        cp = find_matching_paren(c, op)
                        if cp >= 0:
                            cond = c[op + 1 : cp]
                            trail = c[cp + 1 :]
                            if not re.search(r"\bcontinue\b", mask_noncode(inner)):
                                ni = list(items)
                                ni[i] = (f"{ws}while (1) {{{inner} if ({negate_cond(cond)}) break; }}{trail.lstrip()}", k)
                                yield "loop_form", replace_items(ni)
                            for tag, nc in _cond_transforms(cond, aggressive):
                                ni = list(items)
                                ni[i] = (ws + c[: op + 1] + nc + c[cp:], k)
                                yield tag, replace_items(ni)
                    for tag, nt in walk_block(inner, 0, depth + 1):
                        ni = list(items)
                        ni[i] = (ws + c[: bo + 1] + nt + c[bc:], k)
                        yield tag, replace_items(ni)

            # 8e. switch (expr) { case ... } -> reorder/move closed grouped case arms!
            elif re.match(r"^switch\s*\(", c):
                bo = c.find("{")
                bc = find_matching_brace(c, bo) if bo >= 0 else -1
                if bc >= 0:
                    inner = c[bo + 1 : bc]
                    arms = _split_switch_arms(inner)
                    if len(arms) >= 2:
                        head, arm_list, tail = arms
                        n_arms = len(arm_list)
                        # Swap ANY pair of closed arms (essential for large ioctl switches!)
                        for a in range(n_arms):
                            if not arm_list[a][1]:
                                continue
                            for b in range(a + 1, n_arms):
                                if arm_list[b][1]:
                                    na = list(arm_list)
                                    na[a], na[b] = na[b], na[a]
                                    new_inner = head + "".join(x for x, _ in na) + tail
                                    ni = list(items)
                                    ni[i] = (ws + c[: bo + 1] + new_inner + c[bc:], k)
                                    yield "switch_order", replace_items(ni)
                        # Move a closed arm to another slot (preserves relative order of others).
                        if n_arms >= 3:
                            for a in range(n_arms):
                                if not arm_list[a][1]:
                                    continue
                                arm_a = arm_list[a]
                                rest = arm_list[:a] + arm_list[a + 1 :]
                                for b in range(n_arms):
                                    if b == a or abs(b - a) == 1:
                                        continue
                                    # Only insert before a closed arm or at end after a closed arm
                                    if (b < len(rest) and not rest[b][1]) or (b > 0 and not rest[b - 1][1]):
                                        continue
                                    na = rest[:b] + [arm_a] + rest[b:]
                                    new_inner = head + "".join(x for x, _ in na) + tail
                                    ni = list(items)
                                    ni[i] = (ws + c[: bo + 1] + new_inner + c[bc:], k)
                                    yield "switch_move", replace_items(ni)
                        # Recurse into arm bodies (after the last stacked case/default label)
                        for idx_a, (atext, closed) in enumerate(arm_list):
                            last_lbl = list(re.finditer(r"\b(case\b[^:]*:|default\s*:)", mask_noncode(atext)))
                            col = last_lbl[-1].end() if last_lbl else (atext.find(":") + 1)
                            if col > 0:
                                abody = atext[col:]
                                for tag, nab in walk_block(abody, 0, depth + 1):
                                    na = list(arm_list)
                                    na[idx_a] = (atext[:col] + nab, closed)
                                    new_inner = head + "".join(x for x, _ in na) + tail
                                    ni = list(items)
                                    ni[i] = (ws + c[: bo + 1] + new_inner + c[bc:], k)
                                    yield tag, replace_items(ni)

    # Yield structural transforms from top block
    for tag, nb in walk_block(body, 0, 0):
        emit(tag, nb)

    # 8f. Flatten redundant nested `{ ... }` block (no local decl name collision)
    masked_b = mask_noncode(body)
    for m in re.finditer(r"(?m)^([ \t]*)\{", masked_b):
        line_pre = masked_b[masked_b.rfind("\n", 0, m.start()) + 1 : m.start()]
        if line_pre.strip():
            continue
        # Ensure previous non-blank line didn't end with if/else/for/while/do/switch/)
        prev_chunk = masked_b[: m.start()].rstrip()
        if prev_chunk and prev_chunk[-1] in (")", "e", "o"):
            continue
        bo = m.end() - 1
        bc = find_matching_brace(body, bo)
        if bc > bo:
            inner = body[bo + 1 : bc]
            emit("flatten_scope", body[:bo] + inner + body[bc + 1 :])

    # 8g. Ternary polarity flip: `c ? a : b` -> `neg(c) ? b : a`
    for m in re.finditer(r"(?<=[=(\s])([A-Za-z_!]\w*)\s*\?\s*([^:;]+?)\s*:\s*([^;,)]+)", body):
        cond, a, b = m.group(1), m.group(2), m.group(3)
        emit("ternary_flip", body[: m.start()] + f"{negate_cond(cond)} ? {b} : {a}" + body[m.end() :])

    # 8h. Unbraced `if (cond)` condition transforms (&&/|| swap, ==0 <-> !x)
    for m in re.finditer(r"\bif\s*\(", mask_noncode(body)):
        op = m.end() - 1
        cp = find_matching_paren(body, op)
        if cp < 0:
            continue
        cond = body[op + 1 : cp]
        for tag, nc in _cond_transforms(cond, aggressive):
            emit(tag, body[: op + 1] + nc + body[cp:])

    # 8i. `for (i = 0; i < n; i++)` <-> `for (i = 0; i != n; i++)`
    for m in re.finditer(r"\bfor\s*\(([^;]+);([^;]+)<([^;]+);([^)]+)\)", body):
        init_p, lhs, rhs, step_p = m.groups()
        emit("loop_form", body[: m.start()] + f"for ({init_p};{lhs}!={rhs};{step_p})" + body[m.end() :])
    for m in re.finditer(r"\bfor\s*\(([^;]+);([^;]+)!=([^;]+);([^)]+)\)", body):
        init_p, lhs, rhs, step_p = m.groups()
        emit("loop_form", body[: m.start()] + f"for ({init_p};{lhs}<{rhs};{step_p})" + body[m.end() :])

    # 8j. Single-use local temp sink: `T tmp = expr; ... tmp ...` -> inline expr if simple
    top_items = split_top_level_items(body)
    for i, (r, k) in enumerate(top_items):
        if k != "decl":
            continue
        ws, c = _split_leading_ws(r)
        md = re.match(r"^((?:const\s+|unsigned\s+|signed\s+|[\w]+\s+)+\*?)\s*(\w+)\s*=\s*([^;,{}]+);\s*$", c)
        if not md:
            continue
        _, var, expr = md.groups()
        expr = expr.strip()
        if _has_call_or_ptr(expr) or not _is_pure_atom(expr):
            continue
        rest = "".join(rr for rr, _ in top_items[i + 1 :])
        uses = len(re.findall(rf"\b{re.escape(var)}\b", mask_noncode(rest)))
        if uses == 1 and not re.search(rf"\b{re.escape(var)}\s*(?:[+\-*/%&|^]?=(?!=)|\+\+|--)", mask_noncode(rest)):
            new_rest = re.sub(rf"\b{re.escape(var)}\b", f"({expr})", rest, count=1)
            prefix_s = "".join(rr for rr, _ in top_items[:i])
            emit("sink_single_use", prefix_s + new_rest)

    # 8k. Countdown loop idiom: `while (v != 0u?) { body v--; }` <-> `if (v != 0u?) do { body } while (--v != 0);`
    for m in re.finditer(r"\bwhile\s*\(\s*(\w+)\s*!=\s*0u?\s*\)\s*\{", body):
        var = m.group(1)
        bo = m.end() - 1
        bc = find_matching_brace(body, bo)
        if bc < 0:
            continue
        inner = body[bo + 1 : bc]
        if re.search(rf"\b{re.escape(var)}--\s*;", inner) and not re.search(r"\bcontinue\b", mask_noncode(inner)):
            inner_no_dec = re.sub(rf"[ \t]*\b{re.escape(var)}--\s*;\s*\n?", "", inner, count=1)
            emit("loop_form", body[: m.start()] + f"if ({var} != 0u) do {{{inner_no_dec}}} while (--{var} != 0u);" + body[bc + 1 :])
            emit("loop_form", body[: m.start()] + f"for (; {var} != 0u; {var}--) {{{inner_no_dec}}}" + body[bc + 1 :])
            emit("loop_form", body[: m.start()] + f"while ({var}) {{{inner}}}" + body[bc + 1 :])

    # 9. Lightweight global-in-body clean expression transforms
    # 9a. Pointer/array indexing: `p[i]` <-> `*(p + i)` (skip declarations!)
    for m in re.finditer(r"(?<![A-Za-z0-9_\]\)])([A-Za-z_]\w*)\[([A-Za-z0-9_]+)\]", body):
        line_start = body.rfind("\n", 0, m.start()) + 1
        line_pre = body[line_start : m.start()]
        if DECL_START_RE.match(line_pre) or "[" in line_pre[-1:]:
            continue
        arr, idx = m.group(1), m.group(2)
        if arr in C_KEYWORDS:
            continue
        if idx in ("0", "0u"):
            emit("ptr_index", body[: m.start()] + f"(*{arr})" + body[m.end() :])
        else:
            emit("ptr_index", body[: m.start()] + f"*({arr} + {idx})" + body[m.end() :])

    # 9b. Commutative binary swap on simple RHS atoms: `a + b` <-> `b + a`, `a & b` <-> `b & a`, etc.
    for m in re.finditer(r"(?<=[=(\s])([A-Za-z_]\w*|0x[0-9A-Fa-f]+u?|\d+u?)\s*(\+|\&|\||\^|\*)\s*([A-Za-z_]\w*|0x[0-9A-Fa-f]+u?|\d+u?)(?=[);\s,\?])", body):
        a, op, b = m.group(1), m.group(2), m.group(3)
        if a == b or a in C_KEYWORDS or b in C_KEYWORDS:
            continue
        # Guard against pointer declaration `int * x` or unary `&x`
        pre = body[max(0, m.start() - 4) : m.start()]
        if op == "*" and re.search(r"\b(int|char|short|long|void|unsigned|signed|struct)\s*$", body[: m.start()]):
            continue
        if op == "&" and a in ("return", "case"):
            continue
        # Ensure operator isn't part of && or ||
        if op in ("&", "|") and (body[m.end(2) : m.end(2) + 1] == op):
            continue
        emit("comm_swap", body[: m.start()] + f"{b} {op} {a}" + body[m.end() :])

    # 9c. Comparison flip inside whole body: `a < b` <-> `b > a`, `a == b` <-> `b == a`
    cmp_flip_map = {"<": ">", ">": "<", "<=": ">=", ">=": "<=", "==": "==", "!=": "!="}
    for m in re.finditer(r"(?<=[(\s])([A-Za-z_]\w*|0x[0-9A-Fa-f]+u?|\d+u?)\s*(<=|>=|==|!=|<|>)\s*([A-Za-z_]\w*|0x[0-9A-Fa-f]+u?|\d+u?)(?=[)\s&|;?,])", body):
        a, op, b = m.group(1), m.group(2), m.group(3)
        if a == b or a in C_KEYWORDS or b in C_KEYWORDS:
            continue
        emit("cmp_flip", body[: m.start()] + f"{b} {cmp_flip_map[op]} {a}" + body[m.end() :])

    # 9d. Integer literal unsigned suffix toggle (`0` <-> `0u`, `0xFF` <-> `0xFFu`)
    for m in re.finditer(r"(?<![A-Za-z0-9_])(0x[0-9A-Fa-f]+|\d+)(u?)(?![A-Za-z0-9_])", masked_b):
        lit, suf = m.group(1), m.group(2)
        # Skip array declarations / switch cases / string context
        pre = masked_b[max(0, m.start() - 12) : m.start()]
        if re.search(r"\bcase\s*$", pre):
            continue
        if suf == "":
            emit("lit_suffix", body[: m.start()] + f"{lit}u" + body[m.end() :])
        else:
            emit("lit_suffix", body[: m.start()] + lit + body[m.end() :])

    # 9d2. Split/merge `if (a && b) stmt;` <-> `if (a) if (b) stmt;`
    for m in re.finditer(r"\bif\s*\(", masked_b):
        op = m.end() - 1
        cp = find_matching_paren(body, op)
        if cp < 0:
            continue
        cond = body[op + 1 : cp]
        pos, _ = _find_top_level_op(cond, ("&&",))
        if pos > 0:
            lhs, rhs = cond[:pos].strip(), cond[pos + 2 :].strip()
            j = cp + 1
            while j < len(body) and body[j].isspace():
                j += 1
            if j < len(body) and body[j] != "{":
                semi = body.find(";", j)
                if semi > j:
                    stmt = body[j : semi + 1]
                    if "else" not in mask_noncode(body[semi + 1 : semi + 10]):
                        emit("split_and", body[: m.start()] + f"if ({lhs}) if ({rhs}) {stmt}" + body[semi + 1 :])

    # 9d3. Mutually-exclusive `if (x == C1) ... else if (x == C2) ...` swap
    for m in re.finditer(r"\bif\s*\(\s*(\w+)\s*==\s*([^)&|]+)\)\s*([^{;]+;)\s*else\s+if\s*\(\s*\1\s*==\s*([^)&|]+)\)\s*([^{;]+;)", body):
        var, c1, s1, c2, s2 = m.groups()
        if c1.strip() != c2.strip():
            emit("reorder_if", body[: m.start()] + f"if ({var} == {c2.strip()}) {s2} else if ({var} == {c1.strip()}) {s1}" + body[m.end() :])

    # 9d4. Split comma-separated declaration `T a, b;` -> `T a;\n    T b;`
    for m in re.finditer(r"(?m)^([ \t]*)((?:const\s+|unsigned\s+|signed\s+|struct\s+\w+\s+)*(?:char|short|int|long)\s+)([^;{}\(\)]+,[^;{}\(\)]+);", body):
        ws, ty, names = m.groups()
        parts = [x.strip() for x in names.split(",") if x.strip()]
        if 2 <= len(parts) <= 5 and all(re.match(r"^\*?\s*\w+(?:\s*=\s*[^,]+)?$", pt) for pt in parts):
            emit("decl_split_multi", body[: m.start()] + "".join(f"{ws}{ty}{pt};\n" for pt in parts).rstrip("\n") + body[m.end() :])

    # 9d5. Non-adjacent declaration swaps within the top declaration block (huge for pseudo-reg order)
    top_decls = [idx_t for idx_t, (_, kt) in enumerate(top_items) if kt == "decl"]
    if len(top_decls) >= 3:
        # Stop at first non-decl/non-blank
        first_body = len(top_items)
        for idx_t, (_, kt) in enumerate(top_items):
            if kt not in ("decl", "blank"):
                first_body = idx_t
                break
        head_decls = [idx_t for idx_t in top_decls if idx_t < first_body]
        for a_idx in range(len(head_decls)):
            for b_idx in range(a_idx + 2, min(len(head_decls), a_idx + 6)):
                ia, ib = head_decls[a_idx], head_decls[b_idx]
                ra, _ = top_items[ia]
                rb, _ = top_items[ib]
                wsa, ca = _split_leading_ws(ra)
                wsb, cb = _split_leading_ws(rb)
                if _idents(ca) & _idents(cb):
                    continue
                if re.search(r"\b\w+\s*=", ca) or re.search(r"\b\w+\s*=", cb):
                    ma = re.search(r"\b(\w+)\s*(?:=|\[|;)", mask_noncode(ca))
                    mb = re.search(r"\b(\w+)\s*(?:=|\[|;)", mask_noncode(cb))
                    if (ma and ma.group(1) in _idents(cb)) or (mb and mb.group(1) in _idents(ca)):
                        continue
                ni = list(top_items)
                ni[ia] = (wsa + cb, "decl")
                ni[ib] = (wsb + ca, "decl")
                emit("decl_swap", "".join(x for x, _ in ni))

    # 9d6. `if (c) return A; return B;` <-> `if (!c) return B; return A;` <-> `return c ? A : B;`
    for m in re.finditer(r"(?m)^([ \t]*)if\s*\(([^;{}]+)\)\s*return\s+([^;]+);\s*\n\1return\s+([^;]+);", body):
        ws, cond, ra, rb = m.groups()
        emit("if_flip", body[: m.start()] + f"{ws}if ({negate_cond(cond)}) return {rb.strip()};\n{ws}return {ra.strip()};" + body[m.end() :])
        emit("ternary_if", body[: m.start()] + f"{ws}return ({cond.strip()}) ? ({ra.strip()}) : ({rb.strip()});" + body[m.end() :])

    # 9d7. Merge nested `if (a) if (b) stmt;` -> `if (a && b) stmt;`
    for m in re.finditer(r"\bif\s*\(([^;{}]+)\)\s*if\s*\(([^;{}]+)\)\s*([^{;]+;)", body):
        c1, c2, st = m.groups()
        emit("merge_and", body[: m.start()] + f"if (({c1.strip()}) && ({c2.strip()})) {st}" + body[m.end() :])

    # 9d8. Bitmask / zero / all-ones clean idioms
    for m in re.finditer(r"\(\s*([A-Za-z_]\w*\s*&\s*(?:0x[0-9A-Fa-f]+u?|\d+u?))\s*\)\s*!=\s*0u?", body):
        emit("cond_logic", body[: m.start()] + f"({m.group(1)})" + body[m.end() :])
    for m in re.finditer(r"\(\s*([A-Za-z_]\w*\s*&\s*(?:0x[0-9A-Fa-f]+u?|\d+u?))\s*\)\s*==\s*0u?", body):
        emit("cond_logic", body[: m.start()] + f"!({m.group(1)})" + body[m.end() :])
    for m in re.finditer(r"(?<![A-Za-z0-9_])~0u\b", body):
        emit("lit_suffix", body[: m.start()] + "0xFFFFFFFFu" + body[m.end() :])
    for m in re.finditer(r"(?<![A-Za-z0-9_])0xFFFFFFFFu\b", body):
        emit("lit_suffix", body[: m.start()] + "~0u" + body[m.end() :])
    for m in re.finditer(r"\b(\w+)\s*\*\s*(2|4|8)u?\b", masked_b):
        sh = {"2": 1, "4": 2, "8": 3}[m.group(2)]
        emit("shift_mul", body[: m.start()] + f"({m.group(1)} << {sh})" + body[m.end() :])
    for m in re.finditer(r"\b(\w+)\s*<<\s*(1|2|3)u?\b", masked_b):
        ml = {"1": 2, "2": 4, "3": 8}[m.group(2)]
        emit("shift_mul", body[: m.start()] + f"({m.group(1)} * {ml}u)" + body[m.end() :])

    # 9d9. Non-adjacent safe statement swap (up to 3 apart) in top block
    for i in range(len(top_items)):
        r1, k1 = top_items[i]
        if k1 != "stmt" or re.match(r"^\s*(return|break|continue|goto)\b", r1):
            continue
        if _has_call_or_ptr(r1):
            continue
        ml1 = re.match(r"^\s*(\w+)\s*(?:[+\-*/%&|^]|<<|>>)?=(?!=)", r1)
        if not ml1:
            continue
        w1 = ml1.group(1)
        id1 = _idents(r1)
        for j in range(i + 2, min(len(top_items), i + 4)):
            rj, kj = top_items[j]
            if kj != "stmt" or re.match(r"^\s*(return|break|continue|goto)\b", rj):
                break
            if _has_call_or_ptr(rj):
                break
            mlj = re.match(r"^\s*(\w+)\s*(?:[+\-*/%&|^]|<<|>>)?=(?!=)", rj)
            if not mlj:
                break
            wj = mlj.group(1)
            # Check no dependency against intervening items or each other
            mid_ids = set().union(*(_idents(top_items[m_i][0]) for m_i in range(i + 1, j)))
            if w1 in mid_ids or wj in mid_ids or w1 in _idents(rj) or wj in id1:
                continue
            ni = list(top_items)
            ws1, c1 = _split_leading_ws(r1)
            wsj, cj = _split_leading_ws(rj)
            ni[i] = (ws1 + cj, kj)
            ni[j] = (wsj + c1, k1)
            emit("stmt_swap", "".join(x for x, _ in ni))

    # 9e. Clean local integer type / width tweaks (`int` <-> `unsigned int`, `short`/`char` <-> `int`)
    if aggressive:
        for m in re.finditer(r"(?m)^(\s*)(unsigned\s+)?int\s+(\w+)(\s*(?:=[^;]+)?;\s*)$", body):
            ws, uns, var, tail = m.groups()
            new_ty = "int" if uns else "unsigned int"
            emit("local_type", body[: m.start()] + f"{ws}{new_ty} {var}{tail}" + body[m.end() :])
        for m in re.finditer(r"(?m)^(\s*)(unsigned\s+)?(short|char)\s+(\w+)(\s*(?:=[^;]+)?;\s*)$", body):
            ws, uns, base_ty, var, tail = m.groups()
            for new_ty in (("unsigned int", "int") if uns else ("int", "unsigned int")):
                emit("local_type", body[: m.start()] + f"{ws}{new_ty} {var}{tail}" + body[m.end() :])

    # 9f. Clean hoist of repeated simple read-only subexpressions (`arr[i]` or `ptr->f`)
    if aggressive:
        counts = {}
        for m in re.finditer(r"\b([A-Za-z_]\w*(?:\[[A-Za-z0-9_]+\]|->[A-Za-z_]\w*))", body):
            expr = m.group(1)
            if not re.match(r"^[A-Za-z_]\w*$", expr):
                counts[expr] = counts.get(expr, 0) + 1
        for expr, cnt in sorted(counts.items(), key=lambda x: -x[1])[:3]:
            if cnt < 2:
                continue
            # Only hoist when it appears as RHS (never assigned to).
            if re.search(re.escape(expr) + r"\s*(?:[+\-*/%&|^]|<<|>>)?=(?!=)", body):
                continue
            # Insert right before first occurrence line only if safe — skip if too complex.
            # Instead, keep it very clean: hoist `unsigned int base_val = expr;` only at top of
            # function body if it doesn't depend on mutated locals.
            deps = _idents(expr)
            if any(re.search(rf"\b{re.escape(d)}\s*(?:[+\-*/%&|^]?=(?!=)|\+\+|--)", body) for d in deps):
                continue
            base_m = re.match(r"^(\s*)", body)
            lead = base_m.group(1) if base_m else "\n    "
            # Place after last top-level decl
            top_items = split_top_level_items(body)
            last_decl = -1
            for idx_t, (_, kt) in enumerate(top_items):
                if kt == "decl":
                    last_decl = idx_t
                elif kt != "blank":
                    break
            if last_decl >= 0:
                pos_ins = sum(len(x) for x, _ in top_items[: last_decl + 1])
                nb = body[:pos_ins] + f"{lead}unsigned int h_val = {expr};" + body[pos_ins:].replace(expr, "h_val")
                emit("hoist_expr", nb)

    # 10. Variable-level rewrites (copies, counters, temporaries, widths)
    for tag, nb in gen_dataflow(body, params, aggressive):
        emit(tag, nb)

    return out


# ---------------------------------------------------------------------------
# Data-flow rewrites: which variables exist, and how wide they are
# ---------------------------------------------------------------------------

INT_TYPES = ("int", "unsigned int", "unsigned short", "unsigned char", "short")
_TYPE = r"(?:(?:const|volatile|unsigned|signed|struct|register)\s+)*\w+(?:\s*\*+\s*|\s+)"
_LOCAL_RE = re.compile(r"(?m)^([ \t]*)(" + _TYPE + r")(\w+)(\s*=\s*[^;{}]+)?;")


def parse_params(signature):
    """Return [(type, name)] for the plain (non function-pointer, non array) parameters of a definition."""
    op = signature.find("(")
    if op < 0:
        return []
    inner = signature[op + 1 : find_matching_paren(signature, op)]
    out, depth, cur = [], 0, ""
    for ch in inner + ",":
        depth += (ch == "(") - (ch == ")")
        if ch == "," and depth == 0:
            m = re.match(r"^\s*(" + _TYPE + r")(\w+)\s*$", cur)
            if m and m.group(2) not in C_KEYWORDS:
                out.append((m.group(1).strip(), m.group(2)))
            cur = ""
        else:
            cur += ch
    return out


def sub_ident(text, name, new):
    """Replace identifier `name` outside strings, comments and member accesses."""
    masked = mask_noncode(text)
    out, pos = [], 0
    for m in re.finditer(rf"(?<![\w.])(?<!->){re.escape(name)}\b", masked):
        out.append(text[pos : m.start()] + new)
        pos = m.end()
    return "".join(out) + text[pos:]


def _written(text, name):
    n = re.escape(name)
    return bool(re.search(rf"(?<![\w.>*]){n}\s*(?:[+\-*/%&|^]|<<|>>)?=(?!=)|(?<![\w.]){n}\s*(?:\+\+|--)|(?:\+\+|--)\s*{n}\b|&\s*{n}\b(?!\s*[\[.]|->)",
                          mask_noncode(text)))


def _head_end(body):
    """Offset just after the leading declarations of a function body."""
    pos = end = 0
    for raw, kind in split_top_level_items(body):
        pos += len(raw)
        if kind == "decl":
            end = pos
        elif kind != "blank":
            break
    return end


def _fresh(names, used):
    return next((n for n in names if n not in used), None)


def _starts_stmt(masked, pos):
    """True when pos begins a statement of a braced block, so that another one may go in front of it.

    The body of an unbraced `if (x)` / `else` / loop must not be split from its condition.
    """
    return masked[:pos].rstrip()[-1:] in ("", "{", "}", ";")


def _line_ws(body, pos):
    return re.match(r"[ \t]*", body[body.rfind("\n", 0, pos) + 1 :]).group(0)


def _split_args(text):
    """Return [(start, end)] spans of the comma-separated arguments in text."""
    masked, spans, depth, start = mask_noncode(text), [], 0, 0
    for i, ch in enumerate(masked):
        depth += (ch in "([{") - (ch in ")]}")
        if ch == "," and depth == 0:
            spans.append((start, i))
            start = i + 1
    spans.append((start, len(text)))
    return spans


def _expr_type(expr, types):
    """Declared type for a temporary holding expr, or None when it cannot be told from the text."""
    e = expr.strip()
    if re.match(r"^-?(0x[0-9A-Fa-f]+|\d+)[uU]$", e):
        return "unsigned int"
    if re.match(r"^-?(0x[0-9A-Fa-f]+|\d+)$", e):
        return "int"
    if e.startswith('"') and e.endswith('"'):
        return "const char *"
    m = re.match(r"^&\s*(\w+)$", e)
    if m and m.group(1) in types and "*" not in types[m.group(1)]:
        return types[m.group(1)] + " *"
    if re.match(r"^\w+$", e):
        return types.get(e)
    m = re.match(r"^\(\s*((?:const\s+|volatile\s+|unsigned\s+|signed\s+|struct\s+)*\w+\s*\**)\s*\)\s*[\w(]", e)
    if m and _find_top_level_op(e, ("+", "-", "*", "/", "&", "|", "<", ">", "==", "!="))[0] < 0:
        return m.group(1).strip()
    return None


def gen_dataflow(body, params, aggressive=False):
    """Yield (tag, new_body) rewrites that add, remove, split or resize variables."""
    masked = mask_noncode(body)
    used = set(re.findall(r"\b[A-Za-z_]\w*\b", masked)) | {n for _, n in params}
    types = {n: t for t, n in params}
    locals_ = []
    for m in _LOCAL_RE.finditer(body):
        ty, name = m.group(2).strip(), m.group(3)
        if ty.split()[0] in ("return", "goto", "else", "case") or name in C_KEYWORDS:
            continue
        locals_.append((m, ty, name))
        types[name] = ty
    head = _head_end(body)
    lead = "\n    "

    # a. A parameter that is modified <-> a local copy of it
    for ty, p in params:
        if "const" == ty or not re.search(rf"\b{re.escape(p)}\b", masked):
            continue
        if _written(body[head:], p) or aggressive:
            v = _fresh(("cur", "ptr", "pos", "left") if "*" not in ty else ("ptr", "cur", "out"), used)
            if v:
                sep = "" if ty.endswith("*") else " "
                rest = sub_ident(body[head:], p, v)
                if rest != body[head:]:
                    yield "param_copy", body[:head] + f"{lead}{ty}{sep}{v} = {p};" + rest
                    yield "param_copy", f"{lead}{ty}{sep}{v} = {p};" + body[:head] + rest
    for m, ty, v in locals_:
        mi = re.match(r"^\s*=\s*(\w+)$", m.group(4) or "")
        if mi and m.end() <= head and types.get(mi.group(1)) == ty and mi.group(1) in {n for _, n in params}:
            p, rest = mi.group(1), body[m.end() :]
            if not re.search(rf"\b{re.escape(p)}\b", mask_noncode(rest)):
                yield "param_direct", body[: m.start()].rstrip(" \t").rstrip("\n") + sub_ident(rest, v, p)

    # b. Loop index that is read after the loop -> index plus a separate count of finished rounds
    for m in re.finditer(r"\bfor\s*\(", masked):
        cp = find_matching_paren(body, m.end() - 1)
        bo = cp + 1
        while 0 < bo < len(body) and body[bo].isspace():
            bo += 1
        if cp < 0 or bo >= len(body) or body[bo] != "{":
            continue
        bc = find_matching_brace(body, bo)
        ms = re.search(r";\s*(?:(\w+)\s*\+\+|\+\+\s*(\w+))\s*$", masked[m.end() : cp])
        if bc < 0 or not ms:
            continue
        i = ms.group(1) or ms.group(2)
        after = body[bc + 1 :]
        v = _fresh(("done", "n_done", "count"), used)
        if not v or i not in types or not re.search(rf"\b{i}\b", mask_noncode(after)) or _written(after, i):
            continue
        ws = _line_ws(body, m.start())
        spots = [len(body[:bc].rstrip())]                                 # end of each round
        for mb in re.finditer(r"\n([ \t]*)break\s*;", masked[bo:bc]):     # or on the way out of an inner loop
            if len(mb.group(1)) > len(ws) + 8:
                spots.append(bo + mb.start())
        for at in spots:
            ind = ws + "    " if at == spots[0] else _line_ws(body, at + 1)
            nb = body[:at] + f"\n{ind}{v}++;" + body[at:bc + 1] + sub_ident(after, i, v)
            # Same value as the index only at the end of a round that cannot be cut short by `continue`.
            exact = at == spots[0] and not re.search(r"\bcontinue\b", masked[bo:bc])
            yield "split_counter" if exact else "split_counter_inner", nb[:head] + f"{lead}unsigned int {v} = 0u;" + nb[head:]

    # c. `t = 0; do { ...; t++; } while (t < N);` <-> `for (t = 0; t < N; t++) { ... }`
    for m in re.finditer(r"(?:\b(\w+)\s*=\s*(0u?)\s*;)(\s*)do\s*\{", masked):
        v, zero, gap = m.group(1), m.group(2), m.group(3)
        bo = m.end() - 1
        bc = find_matching_brace(body, bo)
        mw = re.match(r"\s*while\s*\(([^;{}]*)\)\s*;", body[bc + 1 :]) if bc > 0 else None
        mi = re.search(rf"\n[ \t]*(?:{v}\s*\+\+|\+\+\s*{v}|{v}\s*\+=\s*1u?)\s*;\s*$", masked[bo + 1 : bc]) if mw else None
        mt = re.match(rf"\s*{v}\s*(?:<|!=)\s*[1-9]\w*\s*$", mw.group(1)) if mi else None
        if not mt or not _starts_stmt(masked, body.rfind("\n", 0, m.start(1)) + 1) or re.search(r"\bcontinue\b", masked[bo:bc]):
            continue
        loop = f"for ({v} = {zero}; {mw.group(1).strip()}; {v}++) {{" + body[bo + 1 : bo + 1 + mi.start()] + gap + "}"
        before = body[: m.start(1)]
        decl = re.search(r"(?:unsigned\s+)?(?:int|short|char)\s+$", before)
        keep = before + f"{v};{gap}" if decl else before
        yield "do_to_for", keep + loop + body[bc + 1 + mw.end() :]

    # d. `x = f(); if (x) { x = 1; ...` <-> `x = f() != 0; if (x) { ...`
    for m in re.finditer(r"\b(\w+)\s*=\s*([^;{}=]+);(\s*)if\s*\(\s*\1\s*\)\s*\{(\s*)\1\s*=\s*1u?\s*;", body):
        v, call, gap, _ = m.groups()
        yield "flag_norm", body[: m.start()] + f"{v} = {call.strip()} != 0;{gap}if ({v}) {{" + body[m.end() :]

    # e. Name the value an `if` tests: `if (f(x)) ...` <-> `r = f(x); if (r) ...`
    for m in re.finditer(r"(?m)^([ \t]*)if\s*\(", masked):
        cp = find_matching_paren(body, m.end() - 1)
        cond = body[m.end() : cp].strip() if cp > 0 else ""
        mc = re.match(r"^(!?)(\w+\s*\((?:[^()]|\([^()]*\))*\))(\s*(?:==|!=|<=|>=|<|>)\s*\w+)?$", cond)
        v = _fresh(("rc", "ok", "res", "ret"), used)
        if mc and v and _starts_stmt(masked, m.start()):
            yield "name_result", (body[:head] + f"{lead}int {v};" + body[head : m.start()] +
                                  f"{m.group(1)}{v} = {mc.group(2)};\n{m.group(1)}if ({mc.group(1)}{v}{mc.group(3) or ''}" + body[cp:])
    for m in re.finditer(r"(?m)^([ \t]*)(\w+)\s*=\s*(\w+\s*\((?:[^();]|\([^();]*\))*\));\s*\n\s*if\s*\((!?)\2(\s*(?:==|!=|<=|>=|<|>)\s*\w+)?\)", body):
        v = m.group(2)
        if _starts_stmt(masked, m.start()) and len(re.findall(rf"\b{v}\b", masked)) == 3:    # declaration, assignment, test
            nb = body[: m.start()] + f"{m.group(1)}if ({m.group(4)}{m.group(3)}{m.group(5) or ''})" + body[m.end() :]
            yield "inline_result", re.sub(rf"(?m)^[ \t]*(?:unsigned\s+)?(?:int|char|short)\s+{v}\s*;[ \t]*\n", "", nb, count=1)

    # f. Name one argument of a call, either right before the call or ahead of the enclosing `if`
    for m in re.finditer(r"(?m)^([ \t]*)(if\s*\(\s*!?|return\s+|(?:\w+\s*=\s*)?)(\w+)\s*\(", masked):
        if m.group(3) in C_KEYWORDS:
            continue
        cp = find_matching_paren(body, m.end() - 1)
        if cp < 0:
            continue
        for s, e in _split_args(body[m.end() : cp]):
            arg = body[m.end() + s : m.end() + e].strip()
            ty = _expr_type(arg, types) if arg else None
            v = _fresh(("arg", "val", "tmp", "msg", "n") if ty and "*" not in ty else ("p", "ptr", "msg", "buf"), used)
            if not ty or not v:
                continue
            sep = "" if ty.endswith("*") else " "
            if re.search(r"\w\s*\(", mask_noncode(arg)):
                continue
            call = body[m.start() : m.end() + s] + (" " if s else "") + v + body[m.end() + e :]
            if _starts_stmt(masked, m.start()):
                yield "name_arg", body[:head] + f"{lead}{ty}{sep}{v};" + body[head : m.start()] + f"{m.group(1)}{v} = {arg};\n" + call
            if re.match(r"^(0x[0-9A-Fa-f]+|\d+|&\s*\w+|\".*\")[uU]?$", arg, re.S):
                yield "name_arg", body[:head] + f"{lead}{ty}{sep}{v} = {arg};" + body[head : m.start()] + call

    # g. Fixed register address <-> base pointer plus index
    for m in re.finditer(r"\*\s*\(\s*volatile\s+unsigned\s+int\s*\*\s*\)\s*0x([0-9A-Fa-f]{8})(u?)", body):
        addr = int(m.group(1), 16)
        v = _fresh(("reg", "regs", "io"), used)
        if addr & 0xFFF and not addr & 3 and v:
            init = f"(volatile unsigned int *)0x{addr & ~0xFFF:08X}u"
            use = body[head : m.start()] + f"{v}[{(addr & 0xFFF) // 4}]" + body[m.end() :]
            yield "reg_base", body[:head] + f"{lead}volatile unsigned int *{v} = {init};" + use
            ls = body.rfind("\n", 0, m.start()) + 1
            if ls > head and not body[ls : m.start()].strip() and _starts_stmt(masked, ls):
                yield "reg_base", (body[:head] + f"{lead}volatile unsigned int *{v};" + body[head:ls] +
                                   f"{_line_ws(body, m.start())}{v} = {init};\n{_line_ws(body, m.start())}{v}[{(addr & 0xFFF) // 4}]" + body[m.end() :])

    if not aggressive:
        return

    # h. Narrower or wider integer locals
    for m, ty, v in locals_:
        if ty in INT_TYPES:
            for nt in INT_TYPES:
                if nt != ty:
                    yield "local_type", body[: m.start(2)] + f"{nt} " + body[m.start(3) :]

    # i. Drop an integer cast, or move the truncation into the variable's own type
    for m in re.finditer(r"\(\s*(?:unsigned\s+)?(?:int|short|char)\s*\)\s*(?=[\w(])", masked):
        if not re.search(r"\b(?:sizeof|\w+)\s*$", masked[: m.start()]) or re.search(r"\breturn\s*$", masked[: m.start()]):
            yield "drop_cast", body[: m.start()] + body[m.end() :]
    for m, ty, v in locals_:
        for small in ("unsigned short", "unsigned char"):
            cast = re.compile(rf"\(\s*{small}\s*\)\s*{v}\b")
            if ty != small and cast.search(body):
                nb = body[: m.start(2)] + f"{small} " + body[m.start(3) :]
                yield "narrow_local", cast.sub(v, nb)

    # j. Branch hints
    if "__builtin_expect" not in masked:
        for m in re.finditer(r"\b(?:if|return)\b\s*(\()?", masked):
            if masked[m.start() : m.start() + 2] == "if" and m.group(1):
                cp = find_matching_paren(body, m.end() - 1)
                cond, tail = body[m.end() : cp], body[cp:]
                start = m.end()
            else:
                mt = re.match(r"return\s+\(?(!?\w+(?:\s*(?:==|!=|<|>)\s*\w+)?)\)?\s*\?", body[m.start() :])
                if not mt:
                    continue
                start = m.start() + mt.start(1)
                cond, tail = mt.group(1), body[m.start() + mt.end(1) :]
            if cond.strip():
                for hint in "01":
                    yield "branch_hint", body[:start] + f"__builtin_expect({cond.strip()}, {hint})" + tail


def _cond_transforms(cond, aggressive=False):
    out = []
    c = cond.strip()
    # a == 0 <-> !a ; a != 0 <-> a
    m0 = re.match(r"^([A-Za-z_]\w*)\s*==\s*0u?$", c)
    if m0:
        out.append(("cond_logic", f"!{m0.group(1)}"))
    m1 = re.match(r"^([A-Za-z_]\w*)\s*!=\s*0u?$", c)
    if m1:
        out.append(("cond_logic", m1.group(1)))
    m2 = re.match(r"^!([A-Za-z_]\w*)$", c)
    if m2:
        out.append(("cond_logic", f"{m2.group(1)} == 0"))
    # Top-level && / || reorder (pure operands only, unless aggressive)
    for op in ("&&", "||"):
        pos, found = _find_top_level_op(c, (op,))
        if pos > 0:
            lhs = c[:pos].strip()
            rhs = c[pos + 2 :].strip()
            if _is_pure_atom(lhs) and _is_pure_atom(rhs):
                out.append(("cond_logic", f"{rhs} {op} {lhs}"))
            elif aggressive and not re.search(r"\b[A-Za-z_]\w*\s*\(", c):
                out.append(("cond_reorder_mem", f"{rhs} {op} {lhs}"))
    return out


def _split_switch_arms(inner):
    """Split switch body into (head, [(arm_text, is_closed)], tail).

    Bundles consecutive stacked fallthrough labels (e.g. `case 1003u:\\n case 1009u:`)
    into a SINGLE arm so fallthrough labels are NEVER detached from their body!
    """
    masked = mask_noncode(inner)
    positions = []
    for m in re.finditer(r"\b(case\b[^:]*:|default\s*:)", masked):
        d = masked[: m.start()].count("{") - masked[: m.start()].count("}")
        if d == 0:
            positions.append((m.start(), m.end()))
    if not positions:
        return inner, [], ""
    # Group consecutive labels whose intervening text is empty/whitespace/comments only.
    groups = []
    for s, e in positions:
        if groups:
            prev_s, prev_e = groups[-1]
            if not masked[prev_e:s].strip():
                groups[-1] = (prev_s, e)
                continue
        groups.append((s, e))
    head = inner[: groups[0][0]]
    arms = []
    for k, (gs, ge) in enumerate(groups):
        q = groups[k + 1][0] if k + 1 < len(groups) else len(inner)
        txt = inner[gs:q]
        mt = mask_noncode(txt).strip()
        closed = bool(re.search(r"\b(break|return|goto|continue)\s*[^;]*;\s*$", mt))
        # Also mark unclosed if empty body (pure fallthrough to next group).
        if not mask_noncode(inner[ge:q]).strip():
            closed = False
        arms.append((txt, closed))
    return head, arms, ""


# ---------------------------------------------------------------------------
# Diagnostics (never edits repo files)
# ---------------------------------------------------------------------------

def _arity_hints(mine, theirs):
    """Detect mismatched constant arg setup (e.g. missing mov r0, #imm) right before BL."""
    hints = []
    sm = difflib.SequenceMatcher(None, mine, theirs, autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag in ("insert", "delete"):
            if tag == "insert" and j2 < len(theirs) and isinstance(theirs[j2], tuple) and theirs[j2][0] == "BL":
                for w in theirs[j1:j2]:
                    if isinstance(w, int) and (w & 0x0FF0F000) in (0x03A00000, 0x03A01000, 0x03A02000, 0x03A03000):
                        rd = (w >> 12) & 0xF
                        hints.append(f"ROM sets r{rd}=#{w & 0xFFF} before BL {theirs[j2][1]} (GCC omits — check callee arity!)")
            elif tag == "delete" and i2 < len(mine) and isinstance(mine[i2], tuple) and mine[i2][0] == "BL":
                for w in mine[i1:i2]:
                    if isinstance(w, int) and (w & 0x0FF0F000) in (0x03A00000, 0x03A01000, 0x03A02000, 0x03A03000):
                        rd = (w >> 12) & 0xF
                        hints.append(f"GCC sets r{rd}=#{w & 0xFFF} before BL {mine[i2][1]} (ROM omits — check callee arity!)")
    return hints


def run_diag(gcc, base_flags, full_tu, func_name, addr, rom, out_dir, base_cost, base_info):
    print(f"  [diag] base cost={base_cost} ratio={base_info['ratio']*100:.1f}% "
          f"(exact={base_info['exact']} reg={base_info['reg']} op={base_info['op']} "
          f"diff={base_info['diff']} dlen={base_info['dlen']:+d})")
    if base_info.get("mine") and base_info.get("theirs"):
        for h in _arity_hints(base_info["mine"], base_info["theirs"]):
            print(f"  [hint] {h}")
        if base_info["dlen"] == 0 and base_info["diff"] == 0 and base_info["op"] == 0 and base_info["reg"] > 0:
            print(f"  [hint] pure register-allocation swap ({base_info['reg']} insns)")
    hits = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=min(8, os.cpu_count() or 4)) as ex:
        futs = {}
        for i, fl in enumerate(DIAG_FLAGS):
            if fl in base_flags:
                continue
            futs[ex.submit(compile_and_score, gcc, base_flags + [fl], full_tu, func_name, addr, rom, out_dir, 9000 + i)] = fl
        for fut in concurrent.futures.as_completed(futs):
            fl = futs[fut]
            res = fut.result()
            if res is None:
                continue
            cost, info = res
            if cost < base_cost or info["ratio"] > base_info["ratio"] + 0.005:
                hits.append((cost, -info["ratio"], fl, info))
    hits.sort()
    if not hits:
        print("  [diag] no single pass ablation improved score")
    else:
        for cost, _, fl, info in hits[:6]:
            mark = "MATCH!" if cost == 0 else ""
            print(f"  [diag] {fl:<32s} cost={cost:<5d} ratio={info['ratio']*100:5.1f}% "
                  f"(reg={info['reg']} op={info['op']} diff={info['diff']} dlen={info['dlen']:+d}) {mark}")


# ---------------------------------------------------------------------------
# Main search loop
# ---------------------------------------------------------------------------

POOL_MAX = 4000


def pick_beam(states, width, rng):
    """Split (cost, body, tags, code) states into (beam, rest).

    Most rewrites compile to code that was already seen, so at most two states per distinct
    output get a slot; otherwise the beam fills up with copies of the baseline. Three quarters
    of the slots go to the best costs, the rest to random others.
    """
    states.sort(key=lambda s: (s[0], len(s[2])))
    first, more, count = [], [], {}
    for s in states:
        count[s[3]] = count.get(s[3], 0) + 1
        (first if count[s[3]] <= 2 else more).append(s)
    top = first[: max(4, width * 3 // 4)]
    rest = first[len(top) :] + more
    n = min(len(rest), width - len(top))
    picked = set(rng.sample(range(len(rest)), n))
    return top + [rest[i] for i in sorted(picked)], [s for i, s in enumerate(rest) if i not in picked]


def run_one(func_name, rom, gcc, args, out_dir):
    t0 = time.monotonic()
    src_path, src_text = find_source_file(func_name)
    if src_path is None:
        print(f"=== {func_name}: not found in src/ ===")
        return None
    addr = match_c.FUNC_ADDRS.get(func_name)
    if addr is None or addr not in rom.funcs:
        print(f"=== {func_name}: not in decomp/names.tsv or funcs.txt ===")
        return None
    span = find_func_span(src_text, func_name)
    def_start, brace_open, brace_close = span
    base_body = src_text[brace_open + 1 : brace_close]
    full_prefix = src_text[: brace_open + 1]
    full_suffix = src_text[brace_close:]
    fast_prefix, _, fast_suffix = make_fast_tu(src_text, func_name, def_start, brace_open, brace_close)
    flags = build.file_cflags(src_path) + ["-I", str(src_path.parent), "-I", str(ROOT / "src"), "-I", str(ROOT / "src/nucleus")]

    # Verify baseline on FULL TU first (ground truth).
    base_res = compile_and_score(gcc, flags, src_text, func_name, addr, rom, out_dir, 0, debug=True)
    if base_res is None:
        print(f"=== {func_name}: baseline compile failed in {src_path.relative_to(ROOT)} ===")
        return None
    base_cost, base_info = base_res
    if base_cost == 0:
        print(f"=== {func_name} ({src_path.relative_to(ROOT)}): ALREADY 100.0% MATCH ===")
        return {"func": func_name, "matched": True, "already": True}

    # Check if fast TU produces identical baseline score; else fall back to full TU.
    fast_res = compile_and_score(gcc, flags, fast_prefix + base_body + fast_suffix, func_name, addr, rom, out_dir, 1)
    if fast_res is not None and fast_res[0] == base_cost and fast_res[1]["ratio"] == base_info["ratio"]:
        use_prefix, use_suffix, mode = fast_prefix, fast_suffix, "fast"
    else:
        use_prefix, use_suffix, mode = full_prefix, full_suffix, "full"

    print(f"=== {func_name} @ 0x{addr:08X} ({src_path.relative_to(ROOT)}, {mode}, flags={' '.join(flags[:3])}) ===")
    print(f"  base: cost={base_cost} ratio={base_info['ratio']*100:.1f}% "
          f"(exact={base_info['exact']} reg={base_info['reg']} op={base_info['op']} "
          f"diff={base_info['diff']} dlen={base_info['dlen']:+d})")

    def body_hash(b):
        return hashlib.blake2b(re.sub(r"\s+", " ", b).encode(), digest_size=12).digest()

    seen = {body_hash(base_body)}
    best_cost = base_cost
    best_info = base_info
    best_body = base_body
    best_tags = []
    # Beam holds (cost, body, tags_tuple)
    params = parse_params(src_text[def_start:brace_open])
    beam = [(base_cost, base_body, (), base_info["code"])]
    pool = []          # evaluated states waiting for a beam slot
    codes = {base_info["code"]}
    eval_count = 0
    cache_hits = 0
    seq = 10
    rng = random.Random(args.seed)
    deadline = t0 + args.time

    def eval_batch(cands, ex):
        nonlocal eval_count, cache_hits, seq
        filtered = []
        for tags, nb in cands:
            h = body_hash(nb)
            if h in seen:
                cache_hits += 1
                continue
            seen.add(h)
            seq += 1
            filtered.append((seq, tags, nb))
        if not filtered:
            return []
        futs = {
            ex.submit(compile_and_score, gcc, flags, use_prefix + nb + use_suffix, func_name, addr, rom, out_dir, s): (tags, nb)
            for s, tags, nb in filtered
        }
        results = []
        for fut in concurrent.futures.as_completed(futs):
            tags, nb = futs[fut]
            res = fut.result()
            eval_count += 1
            if res is None:
                continue
            cost, info = res
            results.append((cost, info, tags, nb))
        return results

    def verify_full(cand_body):
        return compile_and_score(gcc, flags, full_prefix + cand_body + full_suffix, func_name, addr, rom, out_dir, 99999)

    found_match = False
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as ex:
        # Phase 1: Exhaustive 1-step scan from baseline.
        one_steps = gen_transforms(base_body, args.aggressive, params)
        cands = [((tag,), nb) for tag, nb in one_steps]
        if args.verbose:
            print(f"  phase 1: {len(cands)} clean 1-step candidates")
        res_list = eval_batch(cands, ex)
        res_list.sort(key=lambda x: (x[0], -x[1]["ratio"]))
        for cost, info, tags, nb in res_list:
            if cost == 0:
                vf = verify_full(nb)
                if vf and vf[0] == 0:
                    best_cost, best_info, best_body, best_tags = 0, vf[1], nb, list(tags)
                    if args.save_dir:
                        args.save_dir.mkdir(parents=True, exist_ok=True)
                        (args.save_dir / f"{func_name}.c").write_text(best_body)
                    found_match = True
                    break
            elif cost < best_cost:
                vf = verify_full(nb)
                if vf and vf[0] < best_cost:
                    best_cost, best_info, best_body, best_tags = vf[0], vf[1], nb, list(tags)
                    if args.save_dir:
                        args.save_dir.mkdir(parents=True, exist_ok=True)
                        (args.save_dir / f"{func_name}.c").write_text(best_body)
                    if vf[0] == 0:
                        found_match = True
                        break
        # Seed the beam with the best states that differ in compiled code (wide window to cross plateaus).
        window = max(400, base_cost // 2)
        for cost, info, tags, nb in res_list:
            codes.add(info["code"])
            if cost <= base_cost + window:
                pool.append((cost, nb, tags, info["code"]))
        beam, pool = pick_beam(beam + pool, args.beam, rng)

        # Phase 2: Deep parallel beam / simulated-annealing search with multi-step chains.
        # Stops cleanly on exact match (cost == 0) OR when the reachable neighborhood is exhausted.
        gen_cache = {}
        dead_bodies = set()
        rounds = 0
        max_chain = args.depth
        exhausted = False
        while not found_match and time.monotonic() < deadline:
            rounds += 1
            batch = []
            active_idxs = [i for i, (_, pb, ptags, _) in enumerate(beam) if pb not in dead_bodies and len(ptags) < max_chain]
            if not active_idxs:
                # Every beam state is used up: go on with the waiting ones instead of giving up.
                pool = [s for s in pool if s[1] not in dead_bodies and len(s[2]) < max_chain]
                if not pool:
                    exhausted = True
                    break
                beam, pool = pick_beam(pool, args.beam, rng)
                continue
            target_batch = args.jobs * 4
            attempts = 0
            while len(batch) < target_batch and active_idxs and attempts < target_batch * 8:
                attempts += 1
                # 75% bias toward top of beam, 25% uniform across beam to escape local minima.
                if rng.random() < 0.25:
                    idx_p = rng.choice(active_idxs)
                else:
                    pick = min(len(active_idxs) - 1, int(rng.expovariate(0.28)))
                    idx_p = active_idxs[pick]
                pcost, pbody, ptags, _ = beam[idx_p]
                if pbody not in gen_cache:
                    gen_cache[pbody] = gen_transforms(pbody, args.aggressive, params)
                moves = gen_cache[pbody]
                avail = [(t, nb) for t, nb in moves if body_hash(nb) not in seen]
                gen_cache[pbody] = avail
                if not avail:
                    dead_bodies.add(pbody)
                    active_idxs.remove(idx_p)
                    continue
                tag, nb = rng.choice(avail)
                batch.append((ptags + (tag,), nb))
            if not batch:
                continue
            res_list = eval_batch(batch, ex)
            if not res_list:
                continue
            window = max(400, best_cost // 2)
            for cost, info, tags, nb in res_list:
                if cost < best_cost:
                    vf = verify_full(nb)
                    if vf and vf[0] < best_cost:
                        best_cost, best_info, best_body, best_tags = vf[0], vf[1], nb, list(tags)
                        if args.save_dir:
                            args.save_dir.mkdir(parents=True, exist_ok=True)
                            (args.save_dir / f"{func_name}.c").write_text(best_body)
                        if args.verbose or vf[0] == 0:
                            print(f"    [live {time.monotonic()-t0:4.1f}s #{eval_count}] cost={best_cost} "
                                  f"ratio={best_info['ratio']*100:.1f}% ({' -> '.join(best_tags)})"
                                  f"{'  *** MATCH ***' if vf[0] == 0 else ''}", flush=True)
                        if vf[0] == 0:
                            found_match = True
                            break
                codes.add(info["code"])
                if cost <= best_cost + window:
                    beam.append((cost, nb, tags, info["code"]))
            beam, spare = pick_beam(beam, args.beam, rng)
            pool += [s for s in spare if s[1] not in dead_bodies]
            if len(pool) > POOL_MAX:
                pool.sort(key=lambda s: (s[0], len(s[2])))
                del pool[POOL_MAX // 2 :]
            # Evict dead_bodies cache entries from gen_cache if huge.
            if len(gen_cache) > 500:
                live = {s[1] for s in beam}
                gen_cache = {k: v for k, v in gen_cache.items() if k in live}

    dt = time.monotonic() - t0
    rate = eval_count / max(dt, 1e-3)
    print(f"  done in {dt:.2f}s ({eval_count} compiles, {rate:.0f}/s, {cache_hits} dedup, "
          f"{len(codes)} distinct outputs{', every reachable state tried' if exhausted else ''})")
    if best_cost < base_cost:
        check_flag = " [CHECK]" if any(t in CHECK_TAGS for t in best_tags) else " [clean]"
        tag_str = " -> ".join(best_tags)
        print(f"  BEST: cost {base_cost} -> {best_cost} | ratio {base_info['ratio']*100:.1f}% -> {best_info['ratio']*100:.1f}% "
              f"(exact={best_info['exact']} reg={best_info['reg']} op={best_info['op']} diff={best_info['diff']} dlen={best_info['dlen']:+d}) "
              f"{'MATCH 100.0%!' if best_cost == 0 else ''}{check_flag}")
        print(f"  transforms: {tag_str}")
        diff = list(difflib.unified_diff(
            base_body.splitlines(), best_body.splitlines(),
            fromfile=f"{func_name}:before", tofile=f"{func_name}:after", lineterm="", n=2
        ))
        for line in diff[:40]:
            print("    " + line)
        if len(diff) > 40:
            print(f"    ... ({len(diff) - 40} more diff lines)")
    else:
        print("  no improvement found")
    if args.diag and best_cost > 0:
        run_diag(gcc, flags, full_prefix + best_body + full_suffix, func_name, addr, rom, out_dir, best_cost, best_info)
    return {
        "func": func_name,
        "matched": best_cost == 0,
        "base_cost": base_cost,
        "best_cost": best_cost,
        "base_ratio": base_info["ratio"],
        "best_ratio": best_info["ratio"],
        "tags": best_tags,
        "evals": eval_count,
        "secs": dt,
        "body": best_body if best_cost < base_cost else None,
        "src": str(src_path.relative_to(ROOT)),
    }


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("funcs", nargs="+", help="Function name(s) from decomp/names.tsv")
    ap.add_argument("-t", "--time", type=float, default=12.0, help="Seconds per function (default: 12)")
    ap.add_argument("-j", "--jobs", type=int, default=min(10, os.cpu_count() or 4), help="Parallel GCC jobs")
    ap.add_argument("--beam", type=int, default=40, help="Beam width (default: 40)")
    ap.add_argument("--depth", type=int, default=12, help="Max transform chain depth (default: 12)")
    ap.add_argument("--seed", type=int, default=1, help="RNG seed")
    ap.add_argument("--aggressive", action="store_true", help="Also allow [CHECK] transforms (local types, loose swaps, hoist)")
    ap.add_argument("--diag", action="store_true", help="Run diagnostic compiler-pass ablations if not matched")
    ap.add_argument("--save-dir", type=Path, help="Optional directory to write winning function bodies")
    ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("--rom", type=Path, default=Path(os.environ.get("ROM", DEFAULT_ROM)))
    args = ap.parse_args()

    gcc_dir = build.find_gcc441()
    if not gcc_dir:
        sys.exit("arm_permuter: GCC 4.4.1 not found (set GCC441_BIN)")
    gcc = gcc_dir / "arm-none-eabi-gcc"
    rom = match_c.Rom(args.rom.read_bytes())

    results = []
    with tempfile.TemporaryDirectory(dir=RAM_TMP) as tmp:
        out_dir = Path(tmp)
        for fn in args.funcs:
            r = run_one(fn, rom, gcc, args, out_dir)
            if r:
                results.append(r)
                if args.save_dir and r.get("body") is not None:
                    args.save_dir.mkdir(parents=True, exist_ok=True)
                    (args.save_dir / f"{fn}.c").write_text(r["body"])

    if len(results) > 1:
        print("\n=== SUMMARY ===")
        matched = [r for r in results if r.get("matched") and not r.get("already")]
        already = [r for r in results if r.get("already")]
        improved = [r for r in results if not r.get("matched") and r.get("best_cost", 0) < r.get("base_cost", 0)]
        print(f"  matched: {len(matched)}/{len(results)} (+{len(already)} already) | improved: {len(improved)}/{len(results)}")
        for r in matched:
            print(f"  MATCH    {r['func']:<28s} {r['base_ratio']*100:5.1f}% -> 100.0%  [{', '.join(r['tags'])}]")
        for r in improved:
            print(f"  IMPROVE  {r['func']:<28s} {r['base_ratio']*100:5.1f}% -> {r['best_ratio']*100:5.1f}% "
                  f"(cost {r['base_cost']} -> {r['best_cost']})  [{', '.join(r['tags'])}]")


if __name__ == "__main__":
    main()
