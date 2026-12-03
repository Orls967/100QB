#!/usr/bin/env python3
"""Rollback changes made after .git/qb_baseline.json without touching pre-existing dirty/untracked files."""

from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT_DEFAULT = Path(__file__).resolve().parents[1]
PROTECTED_TOP = {".venv", "reference.md", ".git"}


def _git(root: Path, *args: str) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        ["git", *args],
        cwd=root,
        capture_output=True,
        text=True,
        check=False,
    )


def _current_porcelain(root: Path) -> tuple[list[str], list[str]]:
    """Return (dirty_tracked, untracked) relative posix paths."""
    res = _git(root, "status", "--porcelain", "-uall")
    if res.returncode != 0:
        raise RuntimeError(f"git status failed: {res.stderr.strip()}")
    dirty_tracked: list[str] = []
    untracked: list[str] = []
    for line in res.stdout.splitlines():
        if not line:
            continue
        code = line[:2]
        path = line[3:]
        if " -> " in path:
            path = path.split(" -> ", 1)[1]
        if path.startswith('"') and path.endswith('"'):
            path = path[1:-1]
        if code == "??":
            untracked.append(path)
        else:
            dirty_tracked.append(path)
    return dirty_tracked, untracked


def _is_protected(rel_path: str) -> bool:
    top = rel_path.split("/", 1)[0]
    return top in PROTECTED_TOP or rel_path == "reference.md"


def run_rollback(root: Path = ROOT_DEFAULT) -> int:
    baseline_path = root / ".git" / "qb_baseline.json"
    if not baseline_path.exists():
        print("[ROLLBACK] Baseline .git/qb_baseline.json tidak ditemukan.", file=sys.stderr)
        return 1

    baseline = json.loads(baseline_path.read_text(encoding="utf-8"))
    base_head = baseline["head_commit"]
    base_dirty = set(baseline.get("dirty_tracked", []))
    base_untracked = set(baseline.get("untracked", []))

    cur_head_res = _git(root, "rev-parse", "HEAD")
    cur_head = cur_head_res.stdout.strip()
    restored_head = False
    restored_tracked: list[str] = []
    removed_untracked: list[str] = []

    if cur_head and cur_head != base_head:
        res = _git(root, "reset", "--mixed", base_head)
        if res.returncode != 0:
            print(f"[ROLLBACK] git reset --mixed gagal: {res.stderr.strip()}", file=sys.stderr)
            return 1
        restored_head = True

    cur_dirty, cur_untracked = _current_porcelain(root)

    # Unstage any newly staged files that were not dirty at baseline?
    # Note: if HEAD didn't change, `git reset --mixed` wasn't run yet, so unstage non-baseline tracked changes.
    for rel in cur_dirty:
        if rel in base_dirty or _is_protected(rel):
            continue
        # Ensure it's not staged as newly added
        _git(root, "reset", "HEAD", "--", rel)
        # Check if it's tracked at base_head
        ls = _git(root, "ls-files", "--error-unmatch", "--", rel)
        if ls.returncode == 0:
            co = _git(root, "checkout", base_head, "--", rel)
            if co.returncode == 0:
                restored_tracked.append(rel)
        else:
            # Was newly staged untracked file; will be handled after unstaging
            pass

    # Re-scan untracked after unstaging
    _, cur_untracked = _current_porcelain(root)
    for rel in sorted(cur_untracked, reverse=True):
        if rel in base_untracked or _is_protected(rel):
            continue
        target = root / rel
        if target.is_symlink() or target.is_file():
            target.unlink(missing_ok=True)
            removed_untracked.append(rel)
        elif target.is_dir():
            shutil.rmtree(target, ignore_errors=True)
            removed_untracked.append(rel)

    # Prune empty directories created after baseline
    for rel in removed_untracked:
        parent = (root / rel).parent
        while parent != root and parent.exists():
            try:
                if not any(parent.iterdir()):
                    parent.rmdir()
                    parent = parent.parent
                else:
                    break
            except OSError:
                break

    baseline_path.unlink(missing_ok=True)
    print(
        f"[ROLLBACK] Selesai: head_reset={restored_head}, "
        f"tracked_restored={len(restored_tracked)}, untracked_removed={len(removed_untracked)}"
    )
    return 0


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description="Rollback perubahan sesi setelah baseline praflight.")
    p.add_argument("--root", type=Path, default=ROOT_DEFAULT, help="root direktori repo")
    args = p.parse_args(argv)
    return run_rollback(args.root.resolve())


if __name__ == "__main__":
    raise SystemExit(main())
