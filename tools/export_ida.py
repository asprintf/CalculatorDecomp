"""IDAPython export script for NspireDecomp (IDA Pro 9.x).

Run manually in IDA GUI:
  File -> Script file... -> tools/export_ida.py

Does not modify IDA config or your IDB. Exports JSON metadata (and optional
Hex-Rays pseudocode if available) to <repo>/ida_export/.
"""

import json
import os

import ida_auto
import ida_bytes
import ida_funcs
import ida_ida
import ida_idp
import ida_kernwin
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
    out_dir = os.path.join(repo_root, "ida_export")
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


def ensure_btrom_layout():
    # Ensure 32-bit ARM mode (not AArch64) and map SRAM so data xrefs resolve nicely.
    ida_ida.inf_set_64bit(False)
    ida_ida.inf_set_32bit(True)
    ida_ida.inf_set_app_bitness(32)
    base_seg = ida_segment.getseg(0x0)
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


def main():
    headless = not ida_kernwin.is_idaq()
    if headless:
        ensure_btrom_layout()
        # Convert ARM vector table & seed known entry functions (0x20..0x3f + 0x1000..0x1fc70).
        import struct
        ida_bytes.create_dword(0x20, 0x20, True)
        for off in range(0x00, 0x20, 4):
            ida_auto.auto_make_code(off)
        for off in range(0x20, 0x40, 4):
            raw = ida_bytes.get_bytes(off, 4)
            if raw and len(raw) == 4:
                tgt = struct.unpack("<I", raw)[0]
                if 0 < tgt < 0x40000:
                    ida_auto.auto_make_code(tgt)
                    ida_funcs.add_func(tgt)
        # Seed every bl target inside 0x1000..0x1fc70 so IDA finds all C/libgcc functions cleanly.
        for off in range(0x1000, 0x1fc70, 4):
            raw = ida_bytes.get_bytes(off, 4)
            if not raw or len(raw) != 4:
                continue
            w = struct.unpack("<I", raw)[0]
            if (w & 0x0f000000) == 0x0b000000:
                imm = w & 0xffffff
                if imm & 0x800000:
                    imm -= 0x1000000
                tgt = off + 8 + imm * 4
                if 0x1000 <= tgt < 0x1fc70:
                    ida_auto.auto_make_code(tgt)
                    ida_funcs.add_func(tgt)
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
