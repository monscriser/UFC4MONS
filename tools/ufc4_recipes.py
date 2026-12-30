"""Joins pipeline recipes (gpu/shadps4/video_core/renderer_vulkan/vk_recipes.h) into the package's file.

    python tools/ufc4_recipes.py launcher/ufc4mons/recipes.bin session1.bin [session2.bin ...]

The first file is the result; it is one of the sources when it exists. Identical recipes are
kept once. No shader code may be in there. `python tools/ufc4_recipes.py --same LOG RESULT` drops the
recipes a run with BB_RECIPES=RESULT BB_RECIPES_LOG=1 found to give a pipeline another one gives.
"""
import re
import struct
import sys
from pathlib import Path

MAGIC = 0x31504352


def recipes(path):
    data = Path(path).read_bytes()
    words = struct.unpack(f'<{len(data) // 4}I', data[:len(data) // 4 * 4])
    if not words or words[0] != MAGIC:
        raise ValueError(f'{path}: not a recipe file')
    at = 1
    while at < len(words):
        size = words[at]
        body = words[at + 1:at + 1 + size]
        if len(body) < size:
            break  # the session ended while it was written
        yield body
        at += 1 + size


def programs(body):
    """Hashes of the recipe's programs, and where its registers start."""
    at, out = 2, []
    for _ in range(body[1]):
        out.append(body[at] | body[at + 1] << 32)
        at += 6
        at += 1 + body[at]
        fetch, at = body[at], at + 1
        if fetch:
            count, at = body[at + 3], at + 4
            at += count * 7  # an attribute (3 words) and its V# (4)
    return tuple(out), at


def drop_same(log, target):
    first, same = {}, set()
    for index, key in re.findall(r'\[recipe\] (\d+) ([0-9a-f]{16})', Path(log).read_text(encoding='utf-8', errors='replace')):
        a, b = sorted((int(index), first.setdefault(key, int(index))))
        first[key] = a
        if a != b:
            same.add(b)
    kept = [body for i, body in enumerate(recipes(target)) if i not in same]
    write(target, kept)
    print(f'{len(same)} gave the pipeline of another one')


def write(target, kept):
    data = struct.pack('<I', MAGIC) + b''.join(struct.pack(f'<{len(b) + 1}I', len(b), *b) for b in kept)
    if b'OrbShdr' in data:
        raise SystemExit('shader code in a recipe')
    Path(target).write_bytes(data)
    shaders = {h for b in kept for h in programs(b)[0]}
    print(f'{target}: {len(kept)} recipes, {len(shaders)} programs, {len(data)} bytes')
    return shaders


def main(target, *sources):
    if target == '--same':
        return drop_same(*sources)
    target = Path(target)
    kept, seen = [], set()
    cached = set()
    for source in ([target] if target.is_file() else []) + list(sources):
        new = 0
        for body in recipes(source):
            if body[0] == 2:  # the programs in that computer's shader cache
                cached.update(low | high << 32 for low, high in zip(body[2::2], body[3::2]))
            elif body not in seen:
                seen.add(body)
                kept.append(body)
                new += 1
        print(f'{source}: {new} new')
    shaders = write(target, kept)
    if cached:
        print(f'{len(cached - shaders)} of the {len(cached)} programs in the shader cache there have no recipe yet')


if __name__ == '__main__':
    main(*sys.argv[1:])
