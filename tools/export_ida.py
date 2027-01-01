"""IDAPython export script for NspireDecomp (IDA Pro 9.x).

Run manually in IDA GUI:
  File -> Script file... -> tools/export_ida.py

Does not modify IDA config or your IDB. Exports JSON metadata (and optional
Hex-Rays pseudocode if available) to <repo>/ida_export/.

Headless use reads these environment variables (defaults are the boot ROM):
  EXPORT_OUT    output directory (default <repo>/ida_export)
  EXPORT_CODE   START-END hex addresses of the code to search for call targets
  EXPORT_FUNCS  TSV of "addr<TAB>size<TAB>name": create and name exactly these functions first
"""

import json
import os

import ida_auto
import ida_bytes
import ida_funcs
import ida_ida
import ida_idp
import ida_kernwin
import ida_name
import ida_pro
import ida_segregs
import ida_segment
import idautils

try:
    import ida_hexrays
    HAS_HEXRAYS = ida_hexrays.init_hexrays_plugin()
except Exception:
    ida_hexrays = None
    HAS_HEXRAYS = False


def get_output_dir():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    repo_root = os.path.dirname(script_dir)
    out_dir = os.environ.get("EXPORT_OUT") or os.path.join(repo_root, "ida_export")
    os.makedirs(out_dir, exist_ok=True)
    return out_dir


def export_segments(out_dir):
    segs = []
    for seg_ea in idautils.Segments():
        seg = ida_segment.getseg(seg_ea)
        if not seg:
            continue
        segs.append({
            "name": ida_segment.get_segm_name(seg),
            "start": f"0x{seg.start_ea:08x}",
            "end": f"0x{seg.end_ea:08x}",
            "size": seg.end_ea - seg.start_ea,
            "perm": seg.perm,
            "bitness": seg.bitness,
        })
    with open(os.path.join(out_dir, "segments.json"), "w", encoding="utf-8") as f:
        json.dump(segs, f, indent=2)
    return segs


def export_functions(out_dir):
    funcs = []
    for ea in idautils.Functions():
        func = ida_funcs.get_func(ea)
        if not func:
            continue
        name = ida_funcs.get_func_name(ea) or f"sub_{ea:08x}"
        callers = sorted({f"0x{ref:08x}" for ref in idautils.CodeRefsTo(ea, 0)})
        callees = sorted({
            f"0x{ref:08x}"
            for head in idautils.FuncItems(ea)
            for ref in idautils.CodeRefsFrom(head, 0)
            if not (func.start_ea <= ref < func.end_ea)
        })
        cmt = ida_funcs.get_func_cmt(func, False) or ""
        rcmt = ida_funcs.get_func_cmt(func, True) or ""
        funcs.append({
            "name": name,
            "start": f"0x{func.start_ea:08x}",
            "end": f"0x{func.end_ea:08x}",
            "size": func.end_ea - func.start_ea,
            "flags": func.flags,
            "comment": cmt,
            "repeatable_comment": rcmt,
            "callers": callers,
            "callees": callees,
        })
    with open(os.path.join(out_dir, "functions.json"), "w", encoding="utf-8") as f:
        json.dump(funcs, f, indent=2)
    return funcs


def export_names(out_dir):
    names = []
    for ea, name in idautils.Names():
        cmt = ida_bytes.get_cmt(ea, False) or ""
        rcmt = ida_bytes.get_cmt(ea, True) or ""
        is_func = ida_funcs.get_func(ea) is not None and ida_funcs.get_func(ea).start_ea == ea
        names.append({
            "ea": f"0x{ea:08x}",
            "name": name,
            "is_func": is_func,
            "comment": cmt,
            "repeatable_comment": rcmt,
        })
    with open(os.path.join(out_dir, "names.json"), "w", encoding="utf-8") as f:
        json.dump(names, f, indent=2)
    return names


def export_strings(out_dir):
    strs = []
    sc = idautils.Strings()
    for s in sc:
        if s is None:
            continue
        xrefs = sorted({f"0x{ref:08x}" for ref in idautils.DataRefsTo(s.ea)})
        strs.append({
            "ea": f"0x{s.ea:08x}",
            "length": s.length,
            "strtype": s.strtype,
            "value": str(s),
            "xrefs": xrefs,
        })
    with open(os.path.join(out_dir, "strings.json"), "w", encoding="utf-8") as f:
        json.dump(strs, f, indent=2)
    return strs


def export_pseudocode(out_dir, funcs):
    if not HAS_HEXRAYS:
        return 0, 0
    pseudo_path = os.path.join(out_dir, "pseudocode.c")
    ok = 0
    fail = 0
    with open(pseudo_path, "w", encoding="utf-8") as out:
        out.write("// Exported by NspireDecomp tools/export_ida.py\n")
        out.write("// Reference only - verify types/volatile/loops against asm!\n\n")
        for info in funcs:
            ea = int(info["start"], 16)
            try:
                cfunc = ida_hexrays.decompile(ea)
                if cfunc is None:
                    fail += 1
                    continue
                out.write(f"// ===== {info['name']} @ {info['start']} - {info['end']} ({info['size']} bytes) =====\n")
                out.write(str(cfunc))
                out.write("\n\n")
                ok += 1
            except Exception as e:
                fail += 1
                out.write(f"// ===== {info['name']} @ {info['start']} DECOMPILE FAILED: {e} =====\n\n")
    return ok, fail


def ensure_btrom_layout(base=0):
    # Ensure 32-bit ARM mode (not AArch64) and map SRAM so data xrefs resolve nicely.
    ida_ida.inf_set_64bit(False)
    ida_ida.inf_set_32bit(True)
    ida_ida.inf_set_app_bitness(32)
    base_seg = ida_segment.getseg(base)
    if base_seg:
        ida_segment.set_segm_addressing(base_seg, 1)  # 32-bit
        ida_segregs.set_default_sreg_value(base_seg, ida_idp.str2reg("T"), 0)  # ARM mode (not Thumb)
    if not ida_segment.get_segm_by_name("SRAM"):
        seg = ida_segment.segment_t()
        seg.start_ea = 0xa4020000
        seg.end_ea = 0xa4040000
        seg.bitness = 1  # 32-bit
        seg.perm = ida_segment.SEGPERM_READ | ida_segment.SEGPERM_WRITE
        ida_segment.add_segm_ex(seg, "SRAM", "BSS", ida_segment.ADDSEG_NOSREG)


def seed_functions(lo, hi, base):
    """Make functions of the vector targets and of every bl target in lo..hi."""
    ida_bytes.create_dword(base + 0x20, 0x20, True)
    for off in range(0x00, 0x20, 4):
        ida_auto.auto_make_code(base + off)
    for off in range(0x20, 0x40, 4):
        tgt = ida_bytes.get_dword(base + off)
        if base < tgt < hi:
            ida_auto.auto_make_code(tgt)
            ida_funcs.add_func(tgt)
    for ea in range(lo, hi, 4):
        w = ida_bytes.get_dword(ea)
        if (w & 0x0f000000) == 0x0b000000 and w >> 28 != 15:
            imm = w & 0xffffff
            if imm & 0x800000:
                imm -= 0x1000000
            tgt = ea + 8 + imm * 4
            if lo <= tgt < hi:
                ida_auto.auto_make_code(tgt)
                ida_funcs.add_func(tgt)


def apply_function_list(path):
    """Create and name the functions of a list made by tools/find_funcs.py."""
    bad = 0
    with open(path, encoding="utf-8") as f:
        rows = [l.rstrip("\n").split("\t") for l in f if l.strip() and not l.startswith(("#", "addr"))]
    for addr, size, name in rows:
        ea = int(addr, 16)
        func = ida_funcs.get_func(ea)
        if func and func.start_ea != ea:
            ida_funcs.set_func_end(func.start_ea, ea)
        ida_auto.auto_make_code(ea)
        ida_auto.auto_wait()
        if not ida_funcs.add_func(ea) and not ida_funcs.get_func(ea):
            bad += 1
        if name:
            ida_name.set_name(ea, name, ida_name.SN_FORCE | ida_name.SN_NOWARN)
    print(f"[export_ida] function list: {len(rows)} entries, {bad} not created")


def main():
    headless = not ida_kernwin.is_idaq()
    if headless:
        lo, hi = (int(x, 16) for x in os.environ.get("EXPORT_CODE", "1000-1fc70").split("-"))
        base = ida_ida.inf_get_min_ea()
        ensure_btrom_layout(base)
        if os.environ.get("EXPORT_FUNCS"):
            apply_function_list(os.environ["EXPORT_FUNCS"])
        else:
            seed_functions(lo, hi, base)
        ida_auto.auto_wait()
        # Second pass after auto-analysis settles.
        ida_auto.auto_wait()

    out_dir = get_output_dir()
    print(f"[export_ida] Writing to {out_dir}")
    segs = export_segments(out_dir)
    funcs = export_functions(out_dir)
    names = export_names(out_dir)
    strs = export_strings(out_dir)
    msg = (
        f"Exported {len(segs)} segments, {len(funcs)} functions, "
        f"{len(names)} names, {len(strs)} strings to {out_dir}"
    )
    if HAS_HEXRAYS:
        if headless:
            do_decomp = 1
        else:
            do_decomp = ida_kernwin.ask_yn(1, "Hex-Rays detected. Also export pseudocode.c?")
        if do_decomp == 1:
            ok, fail = export_pseudocode(out_dir, funcs)
            msg += f"\nPseudocode: {ok} ok, {fail} failed"
    print(f"[export_ida] {msg}")
    if headless:
        ida_pro.qexit(0)
    else:
        ida_kernwin.info(msg)


if __name__ == "__main__":
    main()
