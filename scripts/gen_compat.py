#!/usr/bin/env python3
"""Build-time ELF Build ID and Debian KWin compatibility manifest generator."""

import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys


def sha256_file(path):
    with open(path, 'rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def elf_build_id(path):
    data = Path(path).read_bytes()
    if len(data) < 64 or data[:6] != b'\x7fELF\x02\x01':
        raise ValueError(f'Not a supported x86-64 ELF: {path}')
    offset = struct.unpack_from('<Q', data, 32)[0]
    size, count = struct.unpack_from('<HH', data, 54)
    if size != 56 or offset + size * count > len(data):
        raise ValueError(f'Invalid ELF program headers: {path}')
    for index in range(count):
        kind, _, start, _, _, length, _, _ = struct.unpack_from('<IIQQQQQQ', data, offset + index * size)
        if kind != 4 or start + length > len(data):
            continue
        end = start + length
        while start + 12 <= end:
            names, desc, note = struct.unpack_from('<III', data, start)
            start += 12
            name_size, desc_size = (names + 3) & ~3, (desc + 3) & ~3
            if start + name_size + desc_size > end:
                break
            if note == 3 and data[start : start + names] == b'GNU\0':
                return data[start + name_size : start + name_size + desc].hex()
            start += name_size + desc_size
    raise ValueError(f'ELF missing GNU Build ID: {path}')


def kwin_pkg_version():
    pkgs = ('kwin-wayland', 'libkwin6', 'kwin-dev')
    result = subprocess.run(
        ['dpkg-query', '-W', '-f=${Package}\t${Status}\t${Version}\n', *pkgs],
        text=True,
        capture_output=True,
        check=True,
    )
    versions = {}
    for line in result.stdout.strip().splitlines():
        pkg, status, ver = line.split('\t')
        if status != 'install ok installed' or not ver:
            raise ValueError(f'Package {pkg} is not properly installed ({status})')
        versions[pkg] = ver
    if len(versions) != len(pkgs) or len(set(versions.values())) != 1:
        raise ValueError(f'kwin-wayland / libkwin6 / kwin-dev versions mismatch: {versions}')
    return next(iter(versions.values()))


def write_compat(out_path, kwin_ver, kwin_pkg_ver, kwin_lib, kwin_exec, module_so):
    kwin_lib = str(Path(kwin_lib).resolve(strict=True))
    kwin_exec = str(Path(kwin_exec).resolve(strict=True))
    module_so = str(Path(module_so).resolve(strict=True))
    record = {
        'schema': 1,
        'kwin_version': kwin_ver,
        'kwin_package_version': kwin_pkg_ver,
        'kwin_iid': 'org.kde.kwin.PluginFactoryInterface' + kwin_ver,
        'kwin_library': kwin_lib,
        'kwin_executable': kwin_exec,
        'kwin_sha256': sha256_file(kwin_lib),
        'executable_sha256': sha256_file(kwin_exec),
        'kwin_build_id': elf_build_id(kwin_lib),
        'executable_build_id': elf_build_id(kwin_exec),
        'module_sha256': sha256_file(module_so),
        'module_build_id': elf_build_id(module_so),
    }
    out = Path(out_path)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(record, indent=2, ensure_ascii=False) + '\n', encoding='utf-8')


def main(args):
    if not args:
        raise ValueError('Usage: gen_compat.py elf-id|kwin-pkg-version|compat-json ...')
    cmd, *rest = args
    if cmd == 'elf-id':
        print(elf_build_id(rest[0]))
    elif cmd == 'kwin-pkg-version':
        print(kwin_pkg_version())
    elif cmd == 'compat-json':
        write_compat(*rest)
    else:
        raise ValueError(f'Unknown command: {cmd}')
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except Exception as exc:
        print(f'gen_compat.py: {exc}', file=sys.stderr)
        sys.exit(1)
