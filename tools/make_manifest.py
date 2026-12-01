#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""重新生成 MANIFEST.md（本仓库文件清单 + 大小 + SHA-256 前 16 位）。

用法（仓库根目录）:
    python tools/make_manifest.py
"""

import datetime
import hashlib
import os


def sha256(path: str) -> str:
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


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
            lines.append('| `%s` | %d | `%s` |' % (rel, os.path.getsize(full), sha256(full)[:16]))
            count += 1
    with open(os.path.join(root, 'MANIFEST.md'), 'w', encoding='utf-8') as f:
        f.write('\n'.join(lines) + '\n')
    print('MANIFEST.md written: %d files' % count)


if __name__ == '__main__':
    main()
