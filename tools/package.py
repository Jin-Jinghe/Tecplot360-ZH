"""Create a release archive from a fixed list of project files. Python 3.9+."""
from hashlib import sha256
from pathlib import Path
import struct
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
BASE = "Tecplot360-ZH/"
TEXT = (
    "先读我.txt", "AGENT.md", "LICENSE", "SECURITY.md", "Install.ps1",
    "src/portable.cpp", "files/Chinese.mcr", "files/English.mcr",
    "files/QuickPanel.mcr", "files/zh.tsv", "files/我的翻译.txt",
)
PLUGINS = ("language.dll", "TecKeyList.dll")


def check_files():
    files = {name: (ROOT/name).read_bytes() for name in TEXT}
    rows = files["files/zh.tsv"].decode("utf-8-sig").splitlines()
    words = set()
    for i, row in enumerate(rows, 1):
        parts = row.split("\t")
        if len(parts) != 2 or not all(x.strip() for x in parts) or parts[0] in words:
            raise ValueError(f"Invalid or duplicate translation, line {i}")
        words.add(parts[0])
    for name in PLUGINS:
        data = (ROOT/"build"/name).read_bytes()
        if data[:2] != b"MZ":
            raise ValueError(name)
        offset = struct.unpack_from("<I", data, 60)[0]
        if data[offset:offset+6] != b"PE\0\0\x64\x86" or b"InitTecAddOn113\0" not in data:
            raise ValueError(f"{name}: expected x64 Tecplot add-on")
        if b"RSDS" in data:
            raise ValueError(f"{name}: inspect debug metadata before distribution")
        files["files/" + name] = data
    print(f"{len(words)} translation entries")
    return files


def package():
    files = check_files()
    manifest = "".join(f"{sha256(raw).hexdigest().upper()}  {name}\r\n"
                       for name, raw in files.items())
    files["SHA256SUMS.txt"] = manifest.encode("utf-8")
    dest = ROOT/"dist"/"Tecplot360-ZH-Agent.zip"
    dest.parent.mkdir(exist_ok=True)
    with ZipFile(dest, "w", compression=ZIP_DEFLATED) as z:
        for name, raw in files.items():
            info = ZipInfo(BASE + name)
            info.create_system = 0
            info.external_attr = 0x20
            z.writestr(info, raw, compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(dest) as z:
        if z.testzip() is not None or z.namelist() != [BASE+n for n in files]:
            raise ValueError("Archive integrity error")
        for name, raw in files.items():
            if z.read(BASE+name) != raw:
                raise ValueError(name)
    digest = sha256(dest.read_bytes()).hexdigest()
    (dest.parent/"SHA256SUMS.txt").write_bytes(f"{digest}  {dest.name}\n".encode("ascii"))
    print(digest, dest.name)


if __name__ == "__main__":
    package()
