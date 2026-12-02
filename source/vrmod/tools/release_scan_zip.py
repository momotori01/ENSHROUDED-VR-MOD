"""release_scan_zip.py <release.zip> <term>...: each term (as UTF-8 and UTF-16LE, any case) looked for in every file of the zip;
prints the files and terms found. The terms (names, ids, paths of this PC) are given on the command line, never written here.
(2026-12-03: the scratchpad copy was lost to a cleanup of the temporary folder.)"""
import zipfile, sys
z = zipfile.ZipFile(sys.argv[1])
terms = [t for t in sys.argv[2:] if t]
hits = 0
for info in z.infolist():
    data = z.read(info).lower()
    for t in terms:
        for form in (t.lower().encode(), t.lower().encode('utf-16-le')):
            if form in data:
                hits += 1; print(info.filename, repr(t[:12]), data.count(form))
print('files', len(z.infolist()), 'hits', hits)
