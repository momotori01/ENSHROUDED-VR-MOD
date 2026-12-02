"""Scrub this PC's names from the staged repository copy: python -I vrmod/tools/release_scrub_repo.py <repo folder>
- the development PowerShell's path (it holds the Windows user's name) -> 'pwsh'
- the Steam user id in the save folder path -> <steam-user-id>
Then lists any remaining hit of the user name / the id (the GitHub account name with its digits is public by intent).
The names looked for come from this PC (the user profile folder's name and the Steam userdata folder), never written here."""
import sys, os, re, glob
root = sys.argv[1]
user = os.path.basename(os.environ.get('USERPROFILE', ''))
ids = [os.path.basename(p) for p in glob.glob(r'C:\Program Files (x86)\Steam\userdata\*') if os.path.basename(p).isdigit() and len(os.path.basename(p)) >= 5]
pw = re.compile(r"C:[\\/]+Users[\\/]+" + re.escape(user) + r"[\\/]+\.cache[\\/]+codex-runtimes[\\/]+codex-primary-runtime[\\/]+dependencies[\\/]+native[\\/]+powershell[\\/]+pwsh\.exe", re.I)
changed = 0
for d, _, files in os.walk(root):
    if '.git' in d.split(os.sep): continue
    for f in files:
        p = os.path.join(d, f)
        try: t = open(p, encoding='utf-8').read()
        except Exception: continue
        n = pw.sub('pwsh', t)
        for i in ids:
            n = n.replace('userdata/%s/' % i, 'userdata/<steam-user-id>/').replace('userdata\\%s\\' % i, 'userdata\\<steam-user-id>\\')
        if n != t:
            open(p, 'w', encoding='utf-8', newline='').write(n); changed += 1; print('scrubbed', os.path.relpath(p, root))
left = []
pattern = re.compile(r'(?i)' + re.escape(user) + r'(?!01)' + ''.join('|' + re.escape(i) for i in ids)) if user else None
for d, _, files in os.walk(root):
    if '.git' in d.split(os.sep) or not pattern: continue
    for f in files:
        p = os.path.join(d, f)
        try: t = open(p, encoding='utf-8', errors='replace').read()
        except Exception: continue
        for m in pattern.finditer(t):
            left.append((os.path.relpath(p, root), t[max(0, m.start() - 30):m.end() + 20].replace('\n', ' ')))
print('changed', changed, 'remaining', len(left))
for x in left[:20]: print('  ', x)
