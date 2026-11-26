#!/usr/bin/env python3
"""Offline IL2CPP v29 dumper for Survivor.io (libil2cpp.so + global-metadata.dat)."""

import struct
from pathlib import Path

BASE_DIR = Path("/home/hoaff/.gemini/antigravity/scratch/survivor-re")
RAW_META = BASE_DIR / "extracted/global-metadata.dat"
DEC_META = BASE_DIR / "extracted/global-metadata.dec.dat"
LIB_PATH = BASE_DIR / "extracted/libil2cpp.so"
OUT_DUMP = BASE_DIR / "dump_assembly_csharp.txt"

RELA_START = 0x358D8
RELA_END = 0x27D84E0
CODEGEN_MODULE_VADDR = 0xE213968  # Assembly-CSharp.dll Il2CppCodeGenModule
METHOD_COUNT = 185560


def main():
    raw = RAW_META.read_bytes()
    dec = DEC_META.read_bytes()
    elf = LIB_PATH.read_bytes()

    # 1. Scan .rela.dyn for methodPointers base and all method RVAs
    mptrs_vaddr = None
    rela_map = {}
    mv = memoryview(elf)[RELA_START:RELA_END]
    mv = mv[: (len(mv) // 24) * 24]
    for r_offset, r_info, r_addend in struct.iter_unpack("<QQQ", mv):
        if r_offset == CODEGEN_MODULE_VADDR + 16:
            mptrs_vaddr = r_addend
        rela_map[r_offset] = r_addend

    if mptrs_vaddr is None:
        raise RuntimeError("Could not find methodPointers vaddr in .rela.dyn")

    print(f"Assembly-CSharp methodPointers vaddr: 0x{mptrs_vaddr:x}")
    method_rvas = [
        rela_map.get(mptrs_vaddr + i * 8, 0) for i in range(METHOD_COUNT)
    ]

    # 2. Parse metadata tables
    hdr = struct.unpack("<64I", dec[:256])
    string_off = hdr[6]
    methods_off = hdr[12]
    typedefs_off = hdr[40]
    images_off = hdr[42]

    def get_str(idx):
        if idx >= len(dec) - string_off:
            return ""
        end = dec.find(b"\x00", string_off + idx)
        return dec[string_off + idx : end].decode("utf-8", errors="replace")

    # Image 0 = Assembly-CSharp.dll
    im = struct.unpack("<10I", raw[images_off : images_off + 40])
    img_name = get_str(im[0])
    type_start, type_count = im[2], im[3]
    print(f"Dumping {img_name}: {type_count} types (from {type_start})")

    lines = [f"// {img_name} ({type_count} types, {METHOD_COUNT} method pointers)"]
    for ti in range(type_start, type_start + type_count):
        off = typedefs_off + ti * 88
        t = struct.unpack("<22I", raw[off : off + 88])
        h = struct.unpack("<12H", raw[off + 64 : off + 88])
        cname = get_str(t[0])
        ns = get_str(t[1])
        m_start = t[9]
        m_cnt = h[0]

        if m_start == 0xFFFFFFFF or m_cnt == 0 or m_start + m_cnt > 350592:
            continue

        lines.append(f"\nclass {ns + '.' if ns else ''}{cname}")
        for mi in range(m_start, m_start + m_cnt):
            moff = methods_off + mi * 36
            m = struct.unpack("<9I", raw[moff : moff + 36])
            mname = get_str(m[0])
            token = m[6]
            param_cnt = (m[8] >> 16) & 0xFFFF
            idx = (token & 0x00FFFFFF) - 1
            rva = method_rvas[idx] if 0 <= idx < METHOD_COUNT else 0
            lines.append(f"  [0x{rva:08x}] {mname}(params={param_cnt}) // token=0x{token:08x}")

    OUT_DUMP.write_text("\n".join(lines), encoding="utf-8")
    print(f"Wrote {len(lines)} lines to {OUT_DUMP}")


if __name__ == "__main__":
    main()
