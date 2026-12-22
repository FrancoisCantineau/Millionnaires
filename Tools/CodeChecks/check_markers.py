#!/usr/bin/env python3
"""Merge conflict markers left in a text file (a forgotten one breaks the build or a config section)."""
import os, re, sys
root = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..'))
EXTENSIONS = ('.h', '.cpp', '.cs', '.ini', '.md', '.py', '.json', '.uplugin', '.uproject')
MARKER = re.compile(r'^(<{7} |>{7} |={7}$)')
found = 0
for folder in ('Config', 'Content/Python', 'Docs', 'Plugins', 'Source', 'Tools', '.'):
    for base, dirs, files in os.walk(os.path.join(root, folder)):
        dirs[:] = [] if folder == '.' else [d for d in dirs if d not in ('Binaries', 'Intermediate', 'ThirdParty')]
        for name in files:
            if name.endswith(EXTENSIONS):
                path = os.path.join(base, name)
                with open(path, encoding='utf-8', errors='replace') as f:
                    for number, line in enumerate(f, 1):
                        if MARKER.match(line.rstrip('\r\n')):
                            found += 1
                            print(f'{os.path.relpath(path, root)}:{number}: conflict marker')
print(f'{found} conflict marker(s)')
sys.exit(1 if found else 0)
