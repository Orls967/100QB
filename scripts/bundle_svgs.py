#!/usr/bin/env python3
"""Bundel SVG massal per sesi menjadi ``svgs_all.tar.gz`` (deterministik; hanya stdlib).

  bundle [SESI...]  buat arsip (tanpa argumen = semua kumpulan; kumpulan tanpa SVG sumber di disk dilewati)
  verify [SESI...]  bandingkan isi arsip dengan berkas di disk (bit-demi-bit)
  extract  KUMPULAN TUJUAN   tulis ulang SVG dari arsip ke folder TUJUAN
Kumpulan = nama sesi, mis. 011d, 010a. Sumber kebenaran tetap generator tiap sesi.
"""
from __future__ import annotations

import gzip
import io
import sys
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SETS = {
    "022c": ("outputs/day022c/svgs", "*.svg"),
    "022b": ("outputs/day022b/svgs", "*.svg"),
    "021p": ("outputs/day021p/svgs", "*.svg"),
    "021c": ("outputs/day021c/svgs", "*.svg"),
    "021b": ("outputs/day021b/svgs", "*.svg"),
    "021a": ("outputs/day021a/svgs", "*.svg"),
    "020c": ("outputs/day020c/svgs", "*.svg"),
    "020b": ("outputs/day020b/svgs", "*.svg"),
    "020a": ("outputs/day020a/svgs", "*.svg"),
    "019d": ("outputs/day019d/svgs", "*.svg"),
    "019c": ("outputs/day019c/svgs", "*.svg"),
    "019b": ("outputs/day019b/svgs", "*.svg"),
    "019a": ("outputs/day019a/svgs", "*.svg"),
    "018l": ("outputs/day018l/svgs", "*.svg"),
    "018k": ("outputs/day018k/svgs", "*.svg"),
    "018j": ("outputs/day018j/svgs", "*.svg"),
    "018i": ("outputs/day018i/svgs", "*.svg"),
    "018f6": ("outputs/day018f/svgs", "p6_*.svg"),
    "018f5": ("outputs/day018f/svgs", "p5_*.svg"),
    "018f4": ("outputs/day018f/svgs", "p4_*.svg"),
    "018f3": ("outputs/day018f/svgs", "p3_*.svg"),
    "018f2": ("outputs/day018f/svgs", "p2_*.svg"),
    "018f1": ("outputs/day018f/svgs", "p1_*.svg"),
    "018e": ("outputs/day018e/svgs", "*.svg"),
    "018d": ("outputs/day018d/svgs", "*.svg"),
    "018c": ("outputs/day018c/svgs", "*.svg"),
    "018b": ("outputs/day018b/svgs", "*.svg"),
    "018a": ("outputs/day018a/svgs", "*.svg"),
    "017c": ("outputs/day017c/svgs", "*.svg"),
    "017d": ("outputs/day017d/svgs", "*.svg"),
    "017e": ("outputs/day017e/svgs", "*.svg"),
    "017b": ("outputs/day017b/svgs", "*.svg"),
    "017a": ("outputs/day017a/svgs", "*.svg"),
    "016f": ("outputs/day016f/svgs", "*.svg"),
    "016e": ("outputs/day016e/svgs", "*.svg"),
    "016d": ("outputs/day016d/svgs", "*.svg"),
    "016c": ("outputs/day016c/svgs", "*.svg"),
    "016b": ("outputs/day016b/svgs", "*.svg"),
    "016a": ("outputs/day016a/svgs", "*.svg"),
    "015f": ("outputs/day015f/svgs", "*.svg"),
    "015e": ("outputs/day015e/svgs", "*.svg"),
    "015d": ("outputs/day015d/svgs", "*.svg"),
    "015c": ("outputs/day015c/svgs", "*.svg"),
    "015b": ("outputs/day015b/svgs", "*.svg"),
    "015a": ("outputs/day015a/svgs", "*.svg"),
    "014c": ("outputs/day014c/svgs", "*.svg"),
    "014b": ("outputs/day014b/svgs", "*.svg"),
    "014a": ("outputs/day014a/svgs", "*.svg"),
    "013d": ("outputs/day013d/svgs", "*.svg"),
    "013c": ("outputs/day013c/svgs", "*.svg"),
    "013b": ("outputs/day013b/svgs", "*.svg"),
    "013a": ("outputs/day013a/svgs", "*.svg"),
    "012a": ("outputs/day012a/svgs", "*.svg"),
    "011f": ("outputs/day011f/svgs", "*.svg"),
    "011e": ("outputs/day011e/svgs", "*.svg"),
    "011d": ("outputs/day011d/svgs", "*.svg"),
    "011c": ("outputs/day011c/figures", "*.svg"),
    "011b": ("outputs/day011b/figures", "*.svg"),
    "011a": ("outputs/day011a/figures", "*.svg"),
    "010j": ("outputs/day010j/figures", "*.svg"),
    "010i": ("outputs/day010i/figures", "*.svg"),
}
for _s in ["010a", "010b", "010c", "010d", "010e", "010f", "010g", "010h"]:
    SETS[_s] = ("outputs/figures", f"day{_s}_*.svg")
for _n in range(1, 41):
    SETS[f"018g{_n:02d}"] = ("outputs/day018g/svgs", f"p{_n:02d}_*.svg")


def files(s: str):
    d, pat = SETS[s]
    return sorted((ROOT / d).glob(pat))


def archive(s: str) -> Path:
    return ROOT / "outputs" / f"day{s}" / "svgs_all.tar.gz"


def bundle(s: str) -> dict:
    fs = files(s)
    if not fs:  # sumber tidak ada di disk: jangan menimpa arsip yang sudah ada
        return {"set": s, "status": "SKIP (tidak ada SVG sumber di disk, arsip tidak diubah)"}
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w", format=tarfile.PAX_FORMAT) as tf:
        for f in fs:
            data = f.read_bytes()
            ti = tarfile.TarInfo(name=f.name)
            ti.size, ti.mtime, ti.uid, ti.gid, ti.uname, ti.gname, ti.mode = len(data), 0, 0, 0, "", "", 0o644
            tf.addfile(ti, io.BytesIO(data))
    out = archive(s)
    if out.exists():  # jangan menimpa arsip yang lebih lengkap dengan sumber yang tak lengkap
        with tarfile.open(out, "r:gz") as old:
            n_old = sum(1 for _ in old)
        if len(fs) < n_old:
            return {"set": s, "status": f"SKIP (disk {len(fs)} berkas < arsip {n_old}; arsip tidak diubah)"}
    with open(out, "wb") as ro:
        with gzip.GzipFile(filename="", mode="wb", fileobj=ro, compresslevel=9, mtime=0) as gz:
            gz.write(buf.getvalue())
    raw = sum(f.stat().st_size for f in fs)
    return {"set": s, "files": len(fs), "raw_mb": round(raw / 1e6, 2), "tar_gz_mb": round(out.stat().st_size / 1e6, 2)}


def verify(s: str) -> dict:
    fs = {f.name: f for f in files(s)}
    if not fs:
        return {"set": s, "status": "SKIP", "reason": "tidak ada SVG sumber di disk"}
    bad = missing = 0
    with tarfile.open(archive(s), "r:gz") as tf:
        names = set()
        for m in tf:
            names.add(m.name)
            src = fs.get(m.name)
            if src is None:
                missing += 1
            elif tf.extractfile(m).read() != src.read_bytes():
                bad += 1
    extra = len(set(fs) - names)
    return {"set": s, "status": "OK" if not (bad or missing or extra) else "GAGAL", "files": len(fs),
            "mismatch": bad, "missing_on_disk": missing, "missing_in_archive": extra}


def extract(s: str, dest: Path) -> int:
    dest.mkdir(parents=True, exist_ok=True)
    n = 0
    with tarfile.open(archive(s), "r:gz") as tf:
        for m in tf:
            (dest / m.name).write_bytes(tf.extractfile(m).read())
            n += 1
    return n


def main(argv) -> int:
    cmd = argv[1] if len(argv) > 1 else "bundle"
    sel = list(argv[2:]) if cmd in ("bundle", "verify") and len(argv) > 2 else list(SETS)
    unknown = [x for x in sel if x not in SETS]
    if unknown:
        print("kumpulan tidak dikenal:", unknown)
        return 2
    if cmd == "bundle":
        for s in sel:
            print(bundle(s), flush=True)
        return 0
    if cmd == "verify":
        bad = 0
        for s in sel:
            r = verify(s)
            print(r, flush=True)
            bad += r["status"] != "OK"
        return 1 if bad else 0
    if cmd == "extract" and len(argv) == 4:
        print(extract(argv[2], Path(argv[3])), "berkas ditulis")
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
