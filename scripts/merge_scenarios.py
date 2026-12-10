#!/usr/bin/env python3
"""Gabung puluhan ribu CSV skenario per sesi menjadi satu berkas ``scenarios_all.csv.gz``.

Perintah:
  merge [SESI...]   gabung sesi yang dipilih (tanpa argumen = semua sesi yang dikenal) (hanya stdlib; gzip deterministik, mtime=0)
  verify   rekonstruksi tiap berkas dari arsip dan bandingkan bit-demi-bit dengan sumber
  extract  SESI TUJUAN   tulis ulang berkas skenario asli dari arsip ke folder TUJUAN

Kolom pertama arsip adalah ``_file`` (nama berkas tanpa ``.csv``), sisanya identik dengan CSV asli.
Sumber kebenaran tetap generator tiap sesi (``make run`` / ``rake run``); arsip ini hanya salinan padat.
"""
from __future__ import annotations

import glob
import gzip
import io
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SESSIONS = ["010b", "010c", "010d", "010e", "010f", "010g", "010h",
            "010i", "010j", "011a", "011b", "011c", "011d", "011e", "011f", "012a", "013a", "013b", "013c", "013d", "014a", "014b", "014c", "015a", "015b", "015c", "015d", "015e", "015f", "016a", "016b", "016c", "016d", "016e", "016f", "017a", "017b", "017c", "017d", "017e", "018a", "018b", "018c", "018d", "018e", "018f", "018g", "018i", "018j", "018k", "018l", "019a", "019b", "019c", "019d", "020a", "020b", "020c", "021a", "021b", "021c", "021p", "022b", "022c"]


def source_dir(session: str):
    cand = [ROOT / "outputs" / f"day{session}" / "scenarios"]
    cand += [Path(p) for p in glob.glob(str(ROOT / "projects" / "*" / f"day{session}_*" / "out" / "scenarios"))]
    for c in cand:
        if c.is_dir() and any(c.glob("sc_*.csv")):
            return c
    return None


def archive_path(session: str) -> Path:
    return ROOT / "outputs" / f"day{session}" / "scenarios_all.csv.gz"


def read_files(src: Path):
    for f in sorted(src.glob("sc_*.csv")):
        raw = f.read_bytes()
        if b"\r" in raw:
            raise SystemExit(f"CRLF tidak didukung: {f}")
        text = raw.decode("utf-8")
        lines = text.split("\n")
        trailing = bool(lines) and lines[-1] == ""
        if trailing:
            lines.pop()
        yield f, raw, lines, trailing


def merge_session(session: str) -> dict:
    src = source_dir(session)
    if src is None:
        return {"session": session, "status": "tidak ada sumber"}
    out = archive_path(session)
    header = None
    buf = io.StringIO()
    n_files = n_rows = 0
    for f, raw, lines, trailing in read_files(src):
        if not trailing:
            raise SystemExit(f"tanpa newline akhir: {f}")
        if header is None:
            header = lines[0]
            buf.write("_file," + header + "\n")
        elif lines[0] != header:
            raise SystemExit(f"header berbeda: {f}")
        stem = f.name[:-4]
        for r in lines[1:]:
            buf.write(stem + "," + r + "\n")
            n_rows += 1
        n_files += 1
    data = buf.getvalue().encode("utf-8")
    out.parent.mkdir(parents=True, exist_ok=True)
    with open(out, "wb") as raw_out:
        with gzip.GzipFile(filename="", mode="wb", fileobj=raw_out, compresslevel=9, mtime=0) as gz:
            gz.write(data)
    return {"session": session, "status": "ok", "source": str(src.relative_to(ROOT)), "files": n_files,
            "rows": n_rows, "raw_mb": round(len(data) / 1e6, 2), "gz_mb": round(out.stat().st_size / 1e6, 3)}


def rebuild(session: str):
    arc = archive_path(session)
    with gzip.open(arc, "rb") as fh:
        text = fh.read().decode("utf-8")
    lines = text.split("\n")
    lines.pop()
    head = lines[0].split(",", 1)[1]
    files = {}
    for ln in lines[1:]:
        stem, row = ln.split(",", 1)
        files.setdefault(stem, []).append(row)
    return {stem + ".csv": (head + "\n" + "\n".join(rows) + "\n").encode("utf-8") for stem, rows in files.items()}


def verify_session(session: str) -> dict:
    if session in ("011e", "011f", "012a", "013a", "013b", "013c", "013d", "014a", "014b", "014c", "015a", "015b", "015c", "015d", "015e", "015f", "016a", "016b", "016c", "016d", "016e", "016f", "017a", "017b", "017c", "017d", "017e", "018a", "018b", "018c", "018d", "018e", "018f", "018g", "018i", "018j", "018k", "018l", "019a", "019b", "019c", "019d", "020a", "020b", "020c", "021a", "021b", "021c", "021p", "022b", "022c"):
        expected_rows = {"011e": 64800, "011f": 81000, "012a": 101250, "013a": 135000, "013b": 168750, "013c": 225000, "013d": 281250, "014a": 135000, "014b": 64800, "014c": 64800, "015a": 64800, "015b": 64800, "015c": 64800, "015d": 97200, "015e": 97200, "015f": 97200, "016a": 97200, "016b": 97200, "016c": 97200, "016d": 9720, "016e": 97200, "016f": 97200, "017a": 97200, "017b": 97200, "017c": 97200, "017d": 97200, "017e": 97200, "018a": 97200, "018b": 97200, "018c": 97200, "018d": 97200, "018e": 97200, "018f": 97200, "018g": 97200, "018i": 97200, "018j": 97200, "018k": 97200, "018l": 97200, "019a": 97200, "019b": 97200, "019c": 97200, "019d": 97200, "020a": 97200, "020b": 97200, "020c": 97200, "021a": 97200, "021b": 97200, "021c": 97200, "021p": 97200, "022b": 97200, "022c": 97200}[session]
        arc = archive_path(session)
        raw_csv = ROOT / "outputs" / f"day{session}" / "scenarios_all.csv"
        if not arc.is_file():
            return {"session": session, "status": "tidak ada sumber"}
        with gzip.open(arc, "rb") as fh:
            arc_bytes = fh.read()
        if raw_csv.is_file() and arc_bytes != raw_csv.read_bytes():
            return {"session": session, "status": "GAGAL", "reason": "gzip mismatch vs scenarios_all.csv"}
        lines = arc_bytes.decode("utf-8").splitlines()
        head = lines[0].split(",", 1)[1]
        samples_dir = ROOT / "outputs" / f"day{session}" / "samples"
        mism = 0
        for i in range(60):
            sp = samples_dir / f"sc_{i:05d}.csv"
            if sp.is_file():
                expected = (head + "\n" + lines[1 + i].split(",", 1)[1] + "\n").encode("utf-8")
                if sp.read_bytes() != expected:
                    mism += 1
        return {"session": session, "status": "OK" if mism == 0 and len(lines) == expected_rows + 1 else "GAGAL",
                "rows": len(lines) - 1, "sample_mismatch": mism}
    src = source_dir(session)
    if src is None:
        return {"session": session, "status": "tidak ada sumber"}
    rebuilt = rebuild(session)
    mism = missing = n = 0
    for f, raw, _l, _t in read_files(src):
        n += 1
        got = rebuilt.pop(f.name, None)
        if got is None:
            missing += 1
        elif got != raw:
            mism += 1
    extra = len(rebuilt)
    ok = (mism == 0 and missing == 0 and extra == 0)
    return {"session": session, "status": "OK" if ok else "GAGAL", "files": n, "mismatch": mism,
            "missing_in_archive": missing, "extra_in_archive": extra}


def extract(session: str, dest: Path) -> int:
    dest.mkdir(parents=True, exist_ok=True)
    rebuilt = rebuild(session)
    for name, raw in rebuilt.items():
        (dest / name).write_bytes(raw)
    return len(rebuilt)


def main(argv) -> int:
    cmd = argv[1] if len(argv) > 1 else "merge"
    sel = list(argv[2:]) if cmd in ("merge", "verify") and len(argv) > 2 else list(SESSIONS)
    unknown = [x for x in sel if x not in SESSIONS]
    if unknown:
        print("sesi tidak dikenal:", unknown)
        return 2
    if cmd == "merge":
        for s in sel:
            print(merge_session(s), flush=True)
        return 0
    if cmd == "verify":
        bad = 0
        for s in sel:
            r = verify_session(s)
            print(r, flush=True)
            bad += r.get("status") == "GAGAL"
        return 1 if bad else 0
    if cmd == "extract" and len(argv) == 4:
        print(extract(argv[2], Path(argv[3])), "berkas ditulis")
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
