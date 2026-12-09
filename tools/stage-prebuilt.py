#!/usr/bin/env python3
# Stage a tool's built files for the Store's repo-tree layout (Branch mode):
# copies every file its component.json names into <tool>/prebuilt/ under its
# installed name (never under build/, which .gitignore files leave out), its
# units under their own paths, and writes a component.json there without
# "build" (the head unit never builds a tool; it installs the committed files).
#   tools/stage-prebuilt.py native/cluster-render-vs2 native/waze-hud-19w26
import json, os, shutil, stat, sys

for tool in sys.argv[1:]:
    comp = json.load(open(os.path.join(tool, 'component.json')))
    out = os.path.join(tool, 'prebuilt')
    shutil.rmtree(out, ignore_errors=True)
    comp.pop('build', None)
    for entry in comp.get('files', []) + comp.get('units', []):
        src = os.path.join(tool, entry['from'])
        if 'path' in entry:   # a file: staged under its installed name
            entry['from'] = entry['path']
        if not os.path.isfile(src):
            sys.exit('%s: missing %s (build it first: make -C %s target)' % (tool, src, tool))
        dst = os.path.join(out, entry['from'])
        os.makedirs(os.path.dirname(dst) or '.', exist_ok=True)
        shutil.copyfile(src, dst)
        mode = int(entry.get('mode', '0644'), 8)
        os.chmod(dst, mode)
    with open(os.path.join(out, 'component.json'), 'w') as f:
        json.dump(comp, f, indent=2)
        f.write('\n')
    import subprocess
    hidden = subprocess.run(['git', 'check-ignore', '--no-index'] +
                            [os.path.join(out, e['from']) for e in comp.get('files', []) + comp.get('units', [])],
                            stdout=subprocess.PIPE, universal_newlines=True).stdout.split()
    if hidden:
        sys.exit('%s: git ignores %s; the Store would miss them' % (tool, ' '.join(hidden)))
    print('%s: %d files staged in %s' % (comp['id'], len(comp.get('files', [])) + len(comp.get('units', [])), out))
