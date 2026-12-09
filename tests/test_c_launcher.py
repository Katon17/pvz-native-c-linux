#!/usr/bin/env python3
# uji end-to-end launcher C: pasang dari ZIP, VERIFY, jalankan dengan engine
# tiruan yang mencatat argumen, lalu uji deteksi kegagalan OpenGL.
import hashlib, os, shutil, stat, struct, subprocess, sys, tempfile, zipfile

# Lokasi biner launcher: relatif terhadap berkas ini, BUKAN path absolut
# mesin pengembang. Versi pertama memakai /home/user/pvz-native-linux/... dan
# membuat test gagal di runner CI dengan FileNotFoundError (bug 0.9.1).
# Bisa ditimpa lewat PVZ_BIN kalau binernya ada di tempat lain.
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.environ.get("PVZ_BIN", os.path.join(ROOT, "src", "pvz-native"))
WORK = tempfile.mkdtemp(prefix="pvze2e-")

REQUIRED = [
    "properties/resources.xml",
    "properties/LawnStrings.txt",
    "reanim/LoadBar_sprout.reanim",
    "compiled/reanim/LoadBar_sprout.reanim.compiled",
]

def make_pak(path):
    files = [(n, b"<x>" + n.encode()) for n in REQUIRED]
    files.append(("properties/partner_logo.jpg", b"\xff\xd8JPEG"))
    table = struct.pack("<II", 0xBAC04AC0, 0)
    for name, data in files:
        nb = name.encode()
        table += bytes([0x00, len(nb)]) + nb + struct.pack("<i", len(data)) + b"\x00" * 8
    table += bytes([0x80])
    with open(path, "wb") as fh:
        fh.write(table + b"".join(d for _, d in files))
    return files

def main():
    fails = []
    def check(name, cond, detail=""):
        print(("  OK   " if cond else "  GAGAL") + f" {name}" + (f" — {detail}" if not cond else ""))
        if not cond:
            fails.append(name)

    home = os.path.join(WORK, "home")
    os.makedirs(home)
    env = {**os.environ, "HOME": home, "PVZ_NATIVE_NO_PREFLIGHT": "1"}
    env.pop("XDG_DATA_HOME", None); env.pop("XDG_CONFIG_HOME", None)

    pak = os.path.join(WORK, "main.pak")
    files = make_pak(pak)

    print("== pasang dari ZIP ==")
    zpath = os.path.join(WORK, "pvz.zip")
    with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED) as zf:
        zf.write(pak, "PVZ/main.pak")
        for name, data in files:
            if name.startswith("properties/"):
                zf.writestr("PVZ/" + name, data)
    p = subprocess.run([BIN, "--setup", "--yes", zpath], capture_output=True, text=True, env=env)
    assets = os.path.join(home, ".local/share/pvz-native/assets")
    check("setup --yes selesai", p.returncode == 0, (p.stdout + p.stderr).strip()[:300])
    check("main.pak terpasang", os.path.isfile(os.path.join(assets, "main.pak")))
    check("properties/ terpasang", os.path.isdir(os.path.join(assets, "properties")))
    check("properties/resources.xml ada",
          os.path.isfile(os.path.join(assets, "properties/resources.xml")))
    check("state.conf tercatat",
          os.path.isfile(os.path.join(home, ".config/pvz-native/state.conf")))

    print("== verify ==")
    p = subprocess.run([BIN, "--verify"], capture_output=True, text=True, env=env)
    check("verify lulus", p.returncode == 0 and "OK" in p.stdout, p.stdout.strip()[:300])

    print("== jalan dengan engine tiruan ==")
    fake = os.path.join(WORK, "fake-engine")
    argfile = os.path.join(WORK, "args.txt")
    with open(fake, "w") as fh:
        fh.write("#!/bin/sh\nprintf '%s\\n' \"$@\" > " + argfile + "\nexit 0\n")
    os.chmod(fake, 0o755)
    env2 = {**env, "PVZ_ENGINE": fake}
    p = subprocess.run([BIN], capture_output=True, text=True, env=env2)
    args = open(argfile).read().split("\n") if os.path.isfile(argfile) else []
    check("engine dipanggil", os.path.isfile(argfile), (p.stdout + p.stderr)[:300])
    check("terima -resdir", "-resdir" in args, str(args))
    check("terima -savedir", "-savedir" in args, str(args))
    resdir = args[args.index("-resdir") + 1] if "-resdir" in args else ""
    check("resdir menunjuk folder aset", resdir.rstrip("/") == assets, resdir)
    check("keluar sukses", p.returncode == 0, f"rc={p.returncode} {(p.stdout+p.stderr)[:300]}")

    print("== engine gagal OpenGL ==")
    bad = os.path.join(WORK, "bad-engine")
    with open(bad, "w") as fh:
        fh.write("#!/bin/sh\necho 'Failed to create any OpenGL context' >&2\nexit 0\n")
    os.chmod(bad, 0o755)
    env3 = {**env, "PVZ_ENGINE": bad, "PVZ_NATIVE_NO_GUI": "1"}
    p = subprocess.run([BIN], capture_output=True, text=True, env=env3,
                       input="\n", timeout=60)
    out = p.stdout + p.stderr
    check("kegagalan OpenGL terdeteksi", "OpenGL" in out and p.returncode != 0, out[:400])
    logs = os.path.join(home, ".local/share/pvz-native/logs")
    check("log run tersimpan", os.path.isdir(logs) and os.listdir(logs), "")

    print("== tidak ada aset ==")
    home2 = os.path.join(WORK, "home2")
    os.makedirs(home2)
    env4 = {**os.environ, "HOME": home2, "PVZ_NATIVE_NO_GUI": "1"}
    env4.pop("XDG_DATA_HOME", None); env4.pop("XDG_CONFIG_HOME", None)
    p = subprocess.run([BIN], capture_output=True, text=True, env=env4, input="0\n", timeout=60)
    check("wizard muncul lalu batal", p.returncode != 0, (p.stdout + p.stderr)[:300])

    print()
    if fails:
        print(f"GAGAL {len(fails)}: {', '.join(fails)}")
        return 1
    print("Semua uji end-to-end lulus.")
    return 0

if __name__ == "__main__":
    sys.exit(main())
