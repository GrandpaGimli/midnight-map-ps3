#!/usr/bin/env bash
set -e
rm -rf dist && mkdir -p dist build/pkg/USRDIR/story
cp -f ICON0.PNG build/pkg/ICON0.PNG
[ -f PIC1.PNG ] && cp -f PIC1.PNG build/pkg/PIC1.PNG
cp -f story/*.txt build/pkg/USRDIR/story/ 2>/dev/null || true
sprxlinker midnight-map-ps3.elf || true
make_self_npdrm midnight-map-ps3.elf build/pkg/USRDIR/EBOOT.BIN UP0001-MMAP00001_00-0000000000000001
sfo.py --title "The Midnight Map" --appid "MMAP00001" -f /ps3dev/bin/sfo.xml build/pkg/PARAM.SFO
pkg.py --contentid UP0001-MMAP00001_00-0000000000000001 build/pkg/ midnight-map-ps3.pkg
cp -f midnight-map-ps3.pkg dist/midnight-map-ps3-debug.pkg
cp -f midnight-map-ps3.pkg dist/midnight-map-ps3.pkg
package_finalize dist/midnight-map-ps3.pkg || true
cp -f build/pkg/USRDIR/EBOOT.BIN dist/EBOOT.BIN
cp -f midnight-map-ps3.elf dist/midnight-map-ps3.elf
ls -lh build/pkg/ build/pkg/USRDIR/ dist/
