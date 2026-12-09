#!/usr/bin/env python3
# uji parser C: buat main.pak, ISO9660, dan ZIP sintetis berisi berkas-berkas
# wajib engine, lalu bandingkan hasil biner C dengan pembaca Python lama.
import hashlib, json, os, struct, subprocess, sys, tempfile, zipfile

WORK = tempfile.mkdtemp(prefix="pvztest-")
# Lokasi biner launcher: relatif terhadap berkas ini, BUKAN path absolut
# mesin pengembang. Versi pertama memakai /home/user/pvz-native-linux/... dan
# membuat test gagal di runner CI dengan FileNotFoundError (bug 0.9.1).
# Bisa ditimpa lewat PVZ_BIN kalau binernya ada di tempat lain.
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.environ.get("PVZ_BIN", os.path.join(ROOT, "src", "pvz-native"))

REQUIRED = [
    "properties/resources.xml",
    "properties/LawnStrings.txt",
    "reanim/LoadBar_sprout.reanim",
    "compiled/reanim/LoadBar_sprout.reanim.compiled",
]

def make_pak(path, extra=b"", xor=False):
    """Bangun main.pak format PopCap: tabel + data."""
    files = []
    for name in REQUIRED:
        files.append((name, b"<x>" + name.encode()))
    files.append(("properties/partner_logo.jpg", b"\xff\xd8JPEGDATA"))
    table = struct.pack("<II", 0xBAC04AC0, 0)
    for name, data in files:
        nb = name.encode()
        table += bytes([0x00, len(nb)]) + nb + struct.pack("<i", len(data)) + b"\x00" * 8
    table += bytes([0x80])
    blob = table + b"".join(d for _, d in files) + extra
    if xor:
        blob = bytes(b ^ 0xF7 for b in blob)
    with open(path, "wb") as fh:
        fh.write(blob)
    return len(REQUIRED), files

def make_iso(path, pak_bytes):
    """ISO9660 level 1 minimal: /INSTALLERS/MAIN.PAK + /PROPERTIES/kelas.txt"""
    SECTOR = 2048
    def both32(v):
        return struct.pack("<I", v) + struct.pack(">I", v)
    def both16(v):
        return struct.pack("<H", v) + struct.pack(">H", v)

    # Tata letak: 16..19 = PVD/term, 20 = root dir, 21 = installers, 22 = props, 23+ = data
    root_lba, inst_lba, props_lba, data_lba = 20, 21, 22, 23
    def rec(name, lba, size, is_dir):
        raw = name.encode()
        length = 33 + len(raw)
        if length % 2:
            length += 1
        out = bytes([length, 0]) + both32(lba) + both32(size)
        out += bytes([2026 - 1900, 11, 14, 12, 0, 0, 0])   # 7-byte recording date
        out += bytes([0x02 if is_dir else 0x00, 0, 0])     # flags, unit, gap
        out += both16(1) + bytes([len(raw)]) + raw
        return out + b"\x00" * (length - len(out))

    def direntry(name, lba, size, is_dir, current, parent):
        blob = b""
        for nm, lb, sz, dr in [("\x00", current, SECTOR, True), ("\x01", parent, SECTOR, True)]:
            blob += rec(nm, lb, sz, dr)
        blob += rec(name, lba, size, is_dir)
        return blob

    root_dir = direntry("INSTALLERS", inst_lba, SECTOR, True, root_lba, root_lba)
    root_dir += direntry("PROPERTIES", props_lba, SECTOR, True, root_lba, root_lba)
    inst_dir = direntry("MAIN.PAK", data_lba, len(pak_bytes), False, inst_lba, root_lba)
    props_dir = direntry("KELAS.TXT", data_lba + 1, 12, False, props_lba, root_lba)

    pvd = bytearray(SECTOR)
    pvd[0] = 1
    pvd[1:6] = b"CD001"
    pvd[6] = 1
    pvd[80:84] = struct.pack("<I", (data_lba + 2) * SECTOR // 2048)
    pvd[156:190] = rec("\x00", root_lba, SECTOR, True)

    term = bytearray(SECTOR)
    term[0] = 255
    term[1:6] = b"CD001"

    out = bytearray()
    out += b"\x00" * (16 * SECTOR)
    out += bytes(pvd)          # sektor 16
    out += bytes(term)         # sektor 17
    out += b"\x00" * SECTOR    # sektor 18
    out += b"\x00" * SECTOR    # sektor 19, root directory mulai di 20
    for d in (root_dir, inst_dir, props_dir):
        out += d + b"\x00" * (SECTOR - len(d))
    out += pak_bytes + b"\x00" * (SECTOR - len(pak_bytes) % SECTOR if len(pak_bytes) % SECTOR else 0)
    out += b"kelas 5\n" + b"\x00" * (SECTOR - 8)
    with open(path, "wb") as fh:
        fh.write(bytes(out))

def run(*args):
    proc = subprocess.run([BIN] + list(args), capture_output=True, text=True,
                          env={**os.environ, "PVZ_NATIVE_NO_PREFLIGHT": "1"})
    return proc.returncode, proc.stdout + proc.stderr

def main():
    fails = []
    def check(name, cond, detail=""):
        print(("  OK   " if cond else "  GAGAL") + f" {name}" + (f" — {detail}" if not cond and detail else ""))
        if not cond:
            fails.append(name)

    print("== main.pak ==")
    pak_plain = os.path.join(WORK, "plain.pak")
    pak_xor = os.path.join(WORK, "xor.pak")
    make_pak(pak_plain)
    make_pak(pak_xor, xor=True)

    src = os.path.join(WORK, "src")
    os.makedirs(src)
    subprocess.run(["cp", pak_plain, os.path.join(src, "main.pak")], check=True)
    os.makedirs(os.path.join(src, "properties"))
    for n in REQUIRED:
        if n.startswith("properties/"):
            os.makedirs(os.path.dirname(os.path.join(src, n)), exist_ok=True)
            with open(os.path.join(src, n), "w") as fh:
                fh.write("x")
    rc, out = run("--inspect", src)
    check("scan folder", rc == 0 and "OK, bisa dipasang" in out, out.strip()[:200])

    print("== XOR-encoded pak ==")
    src2 = os.path.join(WORK, "src2")
    os.makedirs(src2)
    subprocess.run(["cp", pak_xor, os.path.join(src2, "main.pak")], check=True)
    os.makedirs(os.path.join(src2, "properties"))
    open(os.path.join(src2, "properties", "x.txt"), "w").write("x")
    rc, out = run("--inspect", src2)
    check("terima pak XOR", rc == 0, out.strip()[:200])

    print("== ZIP ==")
    zpath = os.path.join(WORK, "aset.zip")
    with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED) as zf:
        zf.writestr("PlantsVsZombies/main.pak", open(pak_plain, "rb").read())
        zf.writestr("PlantsVsZombies/properties/index.xml", "<x/>")
        zf.writestr("PlantsVsZombies/properties/LawnStrings.txt", "halo")
    rc, out = run("--inspect", zpath)
    check("scan ZIP", rc == 0 and "zip" in out, out.strip()[:300])

    print("== ISO9660 ==")
    ipath = os.path.join(WORK, "disc.iso")
    make_iso(ipath, open(pak_plain, "rb").read())
    rc, out = run("--inspect", ipath)
    check("scan ISO", rc == 0 and "iso" in out, out.strip()[:300])

    print("== tolak pak tidak lengkap ==")
    bad = os.path.join(WORK, "bad")
    os.makedirs(bad)
    open(os.path.join(bad, "main.pak"), "wb").write(
        struct.pack("<II", 0xBAC04AC0, 0) + bytes([0x80]))
    os.makedirs(os.path.join(bad, "properties"))
    rc, out = run("--inspect", bad)
    check("tolak pak tanpa berkas wajib", rc != 0, out.strip()[:200])

    print("== regemu round-trip ==")
    env = {**os.environ, "HOME": WORK, "PVZ_NATIVE_NO_PREFLIGHT": "1"}
    env.pop("XDG_DATA_HOME", None); env.pop("XDG_CONFIG_HOME", None)
    p = subprocess.run([BIN, "--display", "fullscreen"], capture_output=True, text=True, env=env)
    check("tulis fullscreen", p.returncode == 0, p.stdout.strip())
    p = subprocess.run([BIN, "--display", "show"], capture_output=True, text=True, env=env)
    check("baca balik fullscreen", p.stdout.strip() == "fullscreen", p.stdout.strip())
    p = subprocess.run([BIN, "--display", "windowed"], capture_output=True, text=True, env=env)
    p = subprocess.run([BIN, "--display", "show"], capture_output=True, text=True, env=env)
    check("kembali ke windowed", p.stdout.strip() == "windowed", p.stdout.strip())

    print()
    if fails:
        print(f"GAGAL {len(fails)}: {', '.join(fails)}")
        return 1
    print("Semua uji parser lulus.")
    return 0

if __name__ == "__main__":
    sys.exit(main())
