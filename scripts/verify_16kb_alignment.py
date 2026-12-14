#!/usr/bin/env python3
"""HKETA_16KB_VERIFY — 純 Python 檢查 release APK 嘅 16 KB 合規，零 SDK/NDK 依賴。

兩層獨立檢查（官方要求兩者都過）：
  1) ZIP entry 對齊：所有未壓縮 lib/**/*.so 嘅資料起始偏移要 % 16384 == 0
     等價於官方 `zipalign -c -P 16 -v 4 APK`（但唔使 build-tools）。
  2) ELF LOAD segment 對齊：64-bit .so 每個 PT_LOAD 嘅 p_align >= 0x4000，
     等價於官方 `readelf -l ... | grep LOAD` 睇 Align >= 2**14。

用法：
  python3 scripts/verify_16kb_alignment.py hketa-release.apk
  rc=0 全綠；rc=1 有違規（逐行印出邊個檔、邊個 segment）。

如實邊界：呢個係靜態對齊檢查，唔代替 16 KB emulator／真機功能回歸，
亦唔檢查第三方預編 .so 嘅程式碼有否硬編 4096 / PAGE_SIZE 假設。
"""
import struct
import sys
import zipfile

PAGE = 16384
ELF_MAGIC = b"\x7fELF"


def elf_load_aligns(data: bytes):
    """回傳 [(index, p_align)]；唔係 ELF 或唔係 64-bit LE 就回傳 None。"""
    if len(data) < 64 or data[:4] != ELF_MAGIC:
        return None
    if data[4] != 2 or data[5] != 1:          # ELFCLASS64 / ELFDATA2LSB
        return None
    e_phoff = struct.unpack_from("<Q", data, 32)[0]
    e_phentsize = struct.unpack_from("<H", data, 54)[0]
    e_phnum = struct.unpack_from("<H", data, 56)[0]
    if e_phentsize < 56 or e_phoff + e_phentsize * e_phnum > len(data):
        return None
    out = []
    for i in range(e_phnum):
        off = e_phoff + i * e_phentsize
        p_type = struct.unpack_from("<I", data, off)[0]
        if p_type != 1:                        # PT_LOAD
            continue
        p_align = struct.unpack_from("<Q", data, off + 48)[0]
        out.append((i, p_align))
    return out


def zip_data_offset(zf: zipfile.ZipFile, info: zipfile.ZipInfo) -> int:
    """ZIP local header 後真正資料起始偏移（含 filename / extra length）。"""
    # zipfile 冇直接 expose data offset，由 local header 自己拆。
    fp = zf.fp
    here = fp.tell()
    fp.seek(info.header_offset)
    head = fp.read(30)
    fp.seek(here)
    if len(head) < 30 or head[:4] != b"PK\x03\x04":
        return -1
    name_len = struct.unpack_from("<H", head, 26)[0]
    extra_len = struct.unpack_from("<H", head, 28)[0]
    return info.header_offset + 30 + name_len + extra_len


def main(path: str) -> int:
    problems = []
    n_so = 0
    n_uncompressed = 0
    n_elf = 0
    with zipfile.ZipFile(path) as zf:
        for info in zf.infolist():
            n = info.filename
            if not (n.startswith("lib/") and n.endswith(".so")):
                continue
            n_so += 1
            compressed = info.compress_type != zipfile.ZIP_STORED
            if not compressed:
                n_uncompressed += 1
                off = zip_data_offset(zf, info)
                if off < 0 or off % PAGE != 0:
                    problems.append(
                        f"ZIP_NOT_16K: {n} data_offset={off} (需 % 16384 == 0)"
                    )
            data = zf.read(info)
            segs = elf_load_aligns(data)
            if segs is None:
                continue
            n_elf += 1
            for idx, align in segs:
                if align < PAGE:
                    problems.append(
                        f"ELF_NOT_16K: {n} PT_LOAD#{idx} p_align=0x{align:x} (需 >= 0x4000)"
                    )
    print(
        f"HKETA_16KB_VERIFY: {n_so} 個 .so / {n_uncompressed} 個未壓縮 / "
        f"{n_elf} 個 64-bit ELF 已檢查"
    )
    if n_so == 0:
        problems.append("NO_NATIVE_LIB: APK 搵唔到任何 lib/**/*.so")
    if problems:
        for p in problems:
            print("::error::" + p)
        print(f"HKETA_16KB_VERIFY FAILED: {len(problems)} 項違規")
        return 1
    print("HKETA_16KB_VERIFY OK: ZIP entry + ELF LOAD 兩層都 16 KB 對齊")
    return 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("用法: python3 scripts/verify_16kb_alignment.py <apk>")
        sys.exit(2)
    sys.exit(main(sys.argv[1]))
