#!/usr/bin/env python3
"""Verify artifact dependency boundaries and compatibility.json consistency."""

import hashlib
import json
from pathlib import Path
import subprocess
import sys

build = Path(sys.argv[1]).resolve()


def needed(path):
    out = subprocess.check_output(['readelf', '-d', str(path)], text=True)
    libs = []
    for line in out.splitlines():
        if '(NEEDED)' in line and '[' in line and ']' in line:
            libs.append(line.split('[', 1)[1].split(']', 1)[0])
    return libs


cli = build / 'plasma-winpointer-ctl'
gui = build / 'plasma-winpointer'
plugin = build / 'stage/qt6/plugins/kwin/plugins/plasma_winpointer_kwin.so'
compat = build / 'generated/compatibility.json'

cli_libs = needed(cli)
for forbidden in ('libQt6Gui', 'libQt6Widgets', 'libQt6Qml', 'libQt6Quick', 'libkwin'):
    assert not any(lib.startswith(forbidden) for lib in cli_libs), (cli_libs, forbidden)

gui_libs = needed(gui)
assert not any(lib.startswith('libkwin') for lib in gui_libs), gui_libs

syms = subprocess.check_output(['nm', '-D', '--defined-only', str(plugin)], text=True)
for forbidden in ('TestReports', 'TestHotplug', 'TestEnvironment', 'appendForTest'):
    assert forbidden not in syms, f'Production plugin leaked test symbol: {forbidden}'

record = json.loads(compat.read_text(encoding='utf-8'))
with plugin.open('rb') as stream:
    actual_sha = hashlib.file_digest(stream, 'sha256').hexdigest()
assert record['module_sha256'] == actual_sha, (record['module_sha256'], actual_sha)
assert record['schema'] == 1
assert record['kwin_iid'] == 'org.kde.kwin.PluginFactoryInterface' + record['kwin_version']

unit = build / 'generated/plasma-winpointer-session.service'
unit_text = unit.read_text(encoding='utf-8')
for line in unit_text.splitlines():
    if line.strip().startswith('After='):
        assert 'graphical-session.target' not in line, (
            'After=graphical-session.target causes an ordering cycle with WantedBy=plasma-workspace.target'
        )
print('artifact boundaries, compatibility.json, and systemd unit ordering verified')
