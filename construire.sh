#!/bin/bash
# Fabrique MARVEL ALLIES sous Linux : bash construire.sh   (Debian/Ubuntu : sudo apt install g++-mingw-w64-x86-64 zip)
set -euo pipefail; cd "$(dirname "$0")"; X=x86_64-w64-mingw32; mkdir -p sortie
echo "== ultrawide pour MUA3 Native"; (cd mua3-ultrawide; $X-windres uw.rc -O coff -o ../sortie/uw_rc.o; $X-g++ -std=c++17 -O2 -w -Ivk/inc -shared -static -s uw.cpp renvois.S ../sortie/uw_rc.o v.def -o ../sortie/mua3uw.dll -luser32 -lgdi32 -lgdiplus -luuid -ldxguid -lole32 -Wl,--enable-stdcall-fixup)
echo "== MARVEL ALLIES"; $X-gcc -O2 -w -c src/miniz.c -o sortie/miniz.o; $X-gcc -O2 -w -c src/son_ma.c -o sortie/son_ma.o; (cd src; $X-windres hook.rc -O coff -o ../sortie/hook_rc.o)
(cd src; $X-g++ -std=c++17 -O2 -w -shared -static -s -include nom.h hook.cpp ../sortie/son_ma.o ../sortie/hook_rc.o ../sortie/miniz.o v.def -o ../sortie/version.dll -lshell32 -lole32 -luuid -luser32 -lgdi32 -ladvapi32 -lbcrypt -Wl,--enable-stdcall-fixup)
echo "== appli"; (cd installateur; sed -i 's/\r$//; s/$/\r/' patch.ps1; $X-windres inst.rc -O coff -o ../sortie/inst_rc.o; $X-g++ -std=c++17 -O2 -w -municode -mwindows -static -s installeur.cpp ../sortie/inst_rc.o ../sortie/miniz.o -o ../sortie/appli.exe -lgdiplus -lwinhttp -lbcrypt -lole32 -luuid -lshell32 -ladvapi32 -lcomctl32 -luser32 -lgdi32)
echo "== zip"; V=$(sed -n 's/^#define EDITION "\(.*\)"/\1/p' src/style.inc); D=$(mktemp -d); mkdir -p "$D/licences"; cp sortie/appli.exe "$D/MARVEL ALLIES.exe"; cp recomplauncher.json "$D/"; cp installateur/LISEZMOI.txt "$D/"; cp installateur/lic/* "$D/licences/"
Z=$PWD/sortie/MARVEL-ALLIES-v$V-Windows-x64.zip; (cd "$D"; zip -q -r -9 "$D.zip" .); mv -f "$D.zip" "$Z"; ls -la "$Z"
