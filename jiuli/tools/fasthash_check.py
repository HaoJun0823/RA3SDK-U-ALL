#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""按 dnSpy/dncil 导出的 EALA.Hash.FastHashInternal.FastHashFn IL 复刻算法。

来源：BAB-Research-Evidence/dnspy/il/ealahash.il (token 0x06000001)
用途：验证导出的 IL 可复算，试探 TypeID（0x942FFF2D 等）是否由类型名 FastHash 得来。
用法：python fasthash_check.py [name ...]
"""
from __future__ import annotations

import sys

M = 0xFFFFFFFF


def fasthash(data: bytes, seed: int = 0) -> int:
    h = seed & M
    length = len(data)
    if length <= 0:
        return 0
    rem = length & 3
    words = length >> 2
    pos = 0

    def u16(p):
        return data[p] | (data[p + 1] << 8)

    while words > 0:
        h = (h + u16(pos)) & M
        h = h ^ (((u16(pos + 2) ^ ((h << 5) & M)) << 11) & M)
        pos += 4
        h = (h + (h >> 11)) & M
        words -= 1

    if rem == 1:
        h = (h + data[pos]) & M
        h = (h ^ ((h << 10) & M)) & M
        h = (h + (h >> 1)) & M
    elif rem == 2:
        h = (h + u16(pos)) & M
        h = (h ^ ((h << 11) & M)) & M
        h = (h + (h >> 17)) & M
    elif rem == 3:
        h = (h + u16(pos)) & M
        # IL_0063..006F keeps the original h on the stack for the outer xor.
        tail = int.from_bytes(data[pos+2:pos+3], 'little', signed=True)
        h = (h ^ (((tail << 2) ^ h) << 16)) & M
        h = (h + (h >> 11)) & M

    h = (h ^ ((h << 3) & M)) & M
    h = (h + (h >> 5)) & M
    h = (h ^ ((h << 2) & M)) & M
    h = (h + (h >> 15)) & M
    h = (h ^ ((h << 10) & M)) & M
    return h


KNOWN = {
    "GameObject": 0x942FFF2D,
    "ArmorTemplate": 0x3A6C5E8E,
    "WeaponTemplate": 0x94D4D96E,
}


def main():
    names = sys.argv[1:] or list(KNOWN) + [
        "SageBinaryData::GameObject", "SageBinaryData::ArmorTemplate",
        "SageBinaryData::WeaponTemplate", "GameObject*", "gameobject",
    ]
    for name in names:
        value = fasthash(name.encode("ascii", "replace"))
        target = KNOWN.get(name)
        mark = "  <== KNOWN TYPEID" if target is not None and value == target else ""
        hint = " (known TypeID 0x%08X)" % target if target is not None else ""
        print("%-32s FastHash=0x%08X%s%s" % (name, value, hint, mark))


if __name__ == "__main__":
    main()
