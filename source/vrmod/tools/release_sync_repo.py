"""The repository's copy of the source against the working source, for a release. Dry run unless --write.
    python -I vrmod/tools/release_sync_repo.py <previous version, e.g. 0_9_27> <this version, e.g. 0_9_28> [--write]
The file list: the previous release's list (vrmod/output/release-lists/evr_files_<previous>.txt) plus what the source's folders
hold now. A file the copy keeps with CRLF that an edit turned to LF is written back with CRLF. The published copies of a few
tools hold placeholders for this PC's paths and Steam id: never copied over. (2026-12-03: the scratchpad copy of this, the
sync_repo_0_9_xx.py scripts, was lost to a cleanup of the temporary folder - kept here since.)"""
import os, shutil, sys
here = os.path.dirname(os.path.abspath(__file__))
root = os.path.dirname(here)
dst = os.path.join(root, 'release', 'github', 'ENSHROUDED-VR-MOD', 'source', 'vrmod')
lists = os.path.join(root, 'output', 'release-lists')
previous, current = sys.argv[1], sys.argv[2]
old = [l.strip() for l in open(os.path.join(lists, 'evr_files_%s.txt' % previous), encoding='utf-8') if l.strip()]
oldset = set(old)
dirs = ['config', 'driver', 'hooks', 'include', 'layer', 'loader', 'package', 'runtime', 'settings', 'shaders', 'tests', 'tools']
new = set(f for f in old if '/' not in f)
for d in dirs:
    for dp, dn, fn in os.walk(os.path.join(root, d)):
        rel = os.path.relpath(dp, root).replace(os.sep, '/')
        if rel.startswith('tools/python') or '__pycache__' in rel:
            continue
        for f in fn:
            if f.endswith('.pyc'):
                continue
            new.add(rel + '/' + f)
added = sorted(new - oldset); removed = sorted(oldset - new)
print('added', len(added))
for a in added: print('  +', a)
print('removed', len(removed))
for a in removed: print('  -', a)
write = '--write' in sys.argv
changed = []
CRLF, LF = b'\r\n', b'\n'
private = {'tools/handoff_helpers/ab_run.sh', 'tools/handoff_helpers/run_mock_trial_to_frame.py', 'tools/handoff_helpers/run_with_sound.ps1',
           'tools/restore_character_backup.ps1', 'tools/restore_scenery_backup.ps1', 'tools/run_route_check.ps1'}
for f in sorted(new):
    if f in private: continue
    a = os.path.join(root, f); b = os.path.join(dst, f)
    if not os.path.isfile(a): continue
    data = open(a, 'rb').read()
    if os.path.isfile(b):
        old_data = open(b, 'rb').read()
        if CRLF in old_data and CRLF not in data and LF in data: data = data.replace(LF, CRLF)
        if data == old_data: continue
    changed.append(f)
    if write:
        os.makedirs(os.path.dirname(b), exist_ok=True); open(b, 'wb').write(data); shutil.copystat(a, b)
print('differ', len(changed))
for c in changed[:400]: print('  ~', c)
if write:
    open(os.path.join(lists, 'evr_files_%s.txt' % current), 'w', encoding='utf-8').write('\n'.join(sorted(new)) + '\n')
    print('written')
