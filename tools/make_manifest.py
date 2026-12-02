#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""重新生成 MANIFEST.md（本仓库文件清单 + 大小 + SHA-256 前 16 位）。

用法（仓库根目录，先 `git add -A` 再运行）:
    python tools/make_manifest.py

对已跟踪、且工作区与索引一致的文件，直接读取 Git 索引中的 blob 内容
（即仓库的规范 LF 字节），避免 Windows `core.autocrlf` 检出造成
MANIFEST 尺寸/哈希随机器变化。未跟踪文件回退到工作区字节并给出警告。
"""

import datetime
import hashlib
import os
import subprocess
import sys


def sha256_bytes(data: bytes) -> str:
    h = hashlib.sha256()
    h.update(data)
    return h.hexdigest()


def canonical_bytes(root: str, rel: str, full: str) -> bytes:
    """Prefer the staged index blob for tracked files (canonical repo bytes)."""
    try:
        tracked = subprocess.run(
            ['git', 'ls-files', '--error-unmatch', '--', rel],
            cwd=root, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        if tracked.returncode == 0:
            dirty = subprocess.run(
                ['git', 'diff', '--quiet', '--', rel], cwd=root,
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            if dirty.returncode != 0:
                print('warning: %s has unstaged changes; hashing worktree bytes' % rel,
                      file=sys.stderr)
            else:
                blob = subprocess.run(
                    ['git', 'cat-file', 'blob', ':' + rel], cwd=root,
                    stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=False)
                if blob.returncode == 0:
                    return blob.stdout
    except Exception as exc:  # pragma: no cover - 只用于非 Git 环境回退
        print('warning: git blob lookup failed for %s: %s' % (rel, exc), file=sys.stderr)
    with open(full, 'rb') as f:
        return f.read()


def main() -> None:
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    lines = [
        '# 文件清单（MANIFEST）',
        '',
        '生成时间：%s' % datetime.datetime.now().strftime('%Y-%m-%d %H:%M:%S'),
        '',
        '| 路径 | 大小(字节) | SHA-256(前16) |',
        '|---|---:|---|',
    ]
    count = 0
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = sorted(d for d in dirnames if d not in ('.git', '__pycache__'))
        for fn in sorted(filenames):
            full = os.path.join(dirpath, fn)
            rel = os.path.relpath(full, root).replace('\\', '/')
            if rel == 'MANIFEST.md':
                continue
            data = canonical_bytes(root, rel, full)
            lines.append('| `%s` | %d | `%s` |' % (rel, len(data), sha256_bytes(data)[:16]))
            count += 1
    with open(os.path.join(root, 'MANIFEST.md'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')
    print('MANIFEST.md written: %d files' % count)


if __name__ == '__main__':
    main()
