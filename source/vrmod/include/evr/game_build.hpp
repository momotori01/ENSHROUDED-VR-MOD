// The build of enshrouded.exe the mod's fixed addresses belong to (2026-10-16: the 1.0 update moved every address;
// until then the three numbers were written into ten files). The loader, the layer and the hooks compare the loaded
// image's PE header with these and stand aside when it is another build ("Off: this version of the game is not the one
// the mod was made for"). A new build: tools/match_functions.py maps the hooks' addresses, then these change.
#pragma once
#include <cstdint>
namespace evr::gameBuild {
// Enshrouded, Steam build 27234833 (2026-12-10 01:27, 5 files); SHA-256 of enshrouded.exe
// 598f0973a2bc5752f0e9ce1f70a5fccbe1387f9b9a0a19100b8aa80dabdf21d6 (a copy in vrmod/output/exe-backups/598f0973-20261210-build27234833/;
// the addresses carried from build 27093864 by tools/shift_rematch.py, vrmod/output/hook-rematch-20261210).
constexpr uint32_t timeDateStamp=1796740897u;   // IMAGE_FILE_HEADER.TimeDateStamp
constexpr uint32_t sizeOfImage=44548096u;       // IMAGE_OPTIONAL_HEADER64.SizeOfImage (0x2a7c000)
constexpr const char* sha256Prefix="598f0973a2bc";
// Build 27093864 (2026-12-03 21:19, Hotfix #7 "1.0.2.3", SHA-256 12360f808cd3...): TimeDateStamp 1796228141,
// SizeOfImage 44544000. Its executable is kept in vrmod/output/exe-backups/12360f80-20261203-build27093864/.
// Build 27063612 (2026-12-02 07:54, Patch #2 "1.0.2.0" and Hotfix 1.0.2.2, SHA-256 20f1d447dffb...): TimeDateStamp 1796136902,
// SizeOfImage 44548096. Its executable is kept in vrmod/output/exe-backups/20f1d447-20261202-build27063612/.
// Build 26430625 (2026-11-05 00:19, SHA-256 5d9ef2f140b8...): TimeDateStamp 1793791052, SizeOfImage 44298240. Its executable is
// kept in vrmod/output/exe-backups/5d9ef2f1-20261105-build26430625/.
// Build 26320373 (2026-11-02 19:44, SHA-256 0403981fd2e8...): TimeDateStamp 1793351710, SizeOfImage 44302336. Its executable
// is kept in vrmod/output/exe-backups/0403981f-20261102-build26320373/.
// Build 26082781 (2026-10-21 19:21, SHA-256 d64966e23b1a...): TimeDateStamp 1792507660, SizeOfImage 44163072. Its executable
// is kept in vrmod/output/exe-backups/d64966e2-20261021-build26082781/.
// Build 25988036 (2026-10-16 23:56, a hotfix after 1.0.0.1, SHA-256 82e5020a8736...): TimeDateStamp 1792148057, SizeOfImage
// 44146688. Its executable is kept in vrmod/output/exe-backups/82e5020a-20261017-build25988036/.
// Hotfix 1.0.0.1 (Steam build 25966634, 2026-10-16 09:33, SHA-256 4d6d43ea4a91...): TimeDateStamp 1792083981, SizeOfImage
// 44142592. Its executable is kept in vrmod/output/exe-backups/4d6d43ea-20261016-hotfix-1.0.0.1/.
// 1.0 (Steam build 25936191, 2026-10-16 morning, SHA-256 b331a6d037c5...): TimeDateStamp 1791978644, SizeOfImage 44142592.
// Its executable was replaced by Steam before a copy was kept; its function features are in
// vrmod/output/hook-rematch-20261016-hotfix/cache-b331a6d0.pkl.
// The build before it (June 30 2026, Steam build 23966345, SHA-256 af2f5a1227911d8a...): TimeDateStamp 1782724296,
// SizeOfImage 47869952. Its executable is kept in vrmod/output/exe-backups/af2f5a12-20260630/.
}
