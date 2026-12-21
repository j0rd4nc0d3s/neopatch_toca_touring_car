#!/usr/bin/env python3
"""Check every patch of src/patches_1_1a.c against a real tourcars.exe (run locally, never in CI: the exe
is not part of the repo).

  python3 -I scripts/verify-patches.py <tourcars.exe>            check hash and expected bytes
  python3 -I scripts/verify-patches.py <tourcars.exe> --dump VA N print N bytes at virtual address VA

Exit code 0 when the hash is the 1.1a one and every patch's expected bytes are in place, else 1.
Standard library only.
"""
import argparse
import hashlib
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TABLE = os.path.join(HERE, '..', 'src', 'patches_1_1a.c')


def sections(exe):
    pe = struct.unpack_from('<I', exe, 0x3c)[0]
    nsec = struct.unpack_from('<H', exe, pe + 6)[0]
    optsize = struct.unpack_from('<H', exe, pe + 20)[0]
    base = struct.unpack_from('<I', exe, pe + 24 + 28)[0]
    out = []
    for i in range(nsec):
        o = pe + 24 + optsize + 40 * i
        vsize, va, rawsize, raw = struct.unpack_from('<IIII', exe, o + 8)
        out.append((base + va, max(vsize, rawsize), raw, rawsize))
    return out


def read_va(exe, secs, va, n):
    for sva, size, raw, rawsize in secs:
        if sva <= va and va + n <= sva + size:
            off = raw + (va - sva)
            if va - sva + n > rawsize:
                raise ValueError('VA 0x%x is not backed by file data' % va)
            return exe[off:off + n]
    raise ValueError('VA 0x%x is outside every section' % va)


def parse_table(src):
    arrays = {}
    for m in re.finditer(r'static const uint8_t (\w+)\[\d*\]\s*=\s*\{([^}]*)\};', src):
        arrays[m.group(1)] = bytes(int(x, 0) for x in m.group(2).replace('\n', ' ').split(',') if x.strip())
    m = re.search(r'\{"([0-9a-f]{64})"', src)
    if not m:
        raise ValueError('no build hash found in the table')
    sha = m.group(1)
    patches = []
    for m in re.finditer(r'\{"([\w-]+)",\s*"\w+",\s*(0x[0-9a-fA-F]+),\s*(\d+),\s*(\w+),', src):
        name, va, n, expect = m.groups()
        patches.append((name, int(va, 16), int(n), arrays[expect]))
    return sha, patches


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe')
    parser.add_argument('--dump', nargs=2, type=lambda s: int(s, 0), metavar=('VA', 'N'))
    args = parser.parse_args(argv[1:])
    if args.dump and (not 0 <= args.dump[0] <= 0xffffffff or args.dump[1] <= 0):
        parser.error('expected a 32-bit VA and a positive byte count')
    try:
        with open(args.exe, 'rb') as f:
            exe = f.read()
        secs = sections(exe)
        if args.dump:
            print(read_va(exe, secs, *args.dump).hex(' '))
            return 0
    except (OSError, ValueError, struct.error) as error:
        parser.error(str(error))
    sha, patches = parse_table(open(TABLE, encoding='utf-8').read())
    # Check every Xidi dispatch as well as the four WinMM call sites.
    with open(os.path.join(HERE, '..', 'src', 'xidi_ffb.c'), encoding='utf-8') as f:
        probes = re.findall(r'P\((0x[0-9a-f]+),"([^"]+)",(\d+),(\d+),(\w+)\)', f.read())
    if len(probes) != 6:
        parser.error('unexpected Xidi hook count')
    for addr, data, skip, tail, fn in probes:
        code = bytes.fromhex(data.replace('\\x', ''))
        if int(skip) + int(tail) != 5 or len(code) != 6:
            parser.error('invalid Xidi dispatch ' + addr)
        patches.append(('Xidi-' + fn, int(addr, 16), len(code), code))
    for va in (0x4933e0, 0x4924d3, 0x492709, 0x492fda):
        slot = 0x6364d0 if va == 0x4933e0 else 0x6364d4
        patches.append(('Xidi-winmm', va, 6, b'\xff\x15' + struct.pack('<I', slot)))
    ok = True
    got = hashlib.sha256(exe).hexdigest()
    if got != sha:
        print('HASH DIFF: exe %s, table %s' % (got, sha))
        ok = False
    for name, va, n, expect in patches:
        have = read_va(exe, secs, va, n)
        same = have == expect and len(expect) == n
        ok = ok and same
        print('%-24s 0x%06x %s%s' % (name, va, 'OK' if same else 'DIFF',
                                       '' if same else ' (exe %s, table %s)' % (have.hex(' '), expect.hex(' '))))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main(sys.argv))
