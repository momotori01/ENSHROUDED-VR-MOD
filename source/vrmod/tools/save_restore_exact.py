"""save_compare.py <save backup folder> [--fix]: the Steam remote folder against the backup's remote copy, file by file.
--fix: the differing and missing files are written back from the backup; extra files are moved to <game>/DeleteMe/save-extra-<time>/
(never deleted). Steam must not be writing the save (the game closed)."""
import os, sys, hashlib, json, shutil, time
backup = sys.argv[1]
src = json.load(open(os.path.join(backup, 'backup.json'), encoding='utf-8-sig'))['source']
def files(root):
    out = {}
    for d, _, fs in os.walk(root):
        for f in fs:
            p = os.path.join(d, f)
            out[os.path.relpath(p, root).replace(os.sep, '/')] = hashlib.sha256(open(p, 'rb').read()).hexdigest()
    return out
a = files(os.path.join(backup, 'remote')); c = files(src)
diff = [k for k in a if k in c and c[k] != a[k]]; missing = [k for k in a if k not in c]; extra = [k for k in c if k not in a]
print('backup files', len(a), 'same', len(a) - len(diff) - len(missing), 'differ', diff, 'missing', missing, 'extra', extra)
if '--fix' in sys.argv:
    for k in diff + missing:
        dst = os.path.join(src, k); os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copy2(os.path.join(backup, 'remote', k), dst); print('restored', k)
    if extra:
        game = os.path.abspath(os.path.join(os.path.dirname(__file__)))
        aside = os.path.join(sys.argv[sys.argv.index('--fix') + 1] if len(sys.argv) > sys.argv.index('--fix') + 1 else '.', 'save-extra-' + time.strftime('%Y%m%d-%H%M%S'))
        os.makedirs(aside, exist_ok=True)
        for k in extra:
            d = os.path.join(aside, k); os.makedirs(os.path.dirname(d), exist_ok=True); shutil.move(os.path.join(src, k), d); print('moved aside', k, '->', d)
    b = files(src); print('after: identical' if b == a else 'after: still differs')
