#!/usr/bin/env bash
set -e
if make midnight-map-ps3.pkg; then
  ls *.pkg >/dev/null 2>&1 || find build -maxdepth 2 -name '*.pkg' -exec cp -f {} . \;
  exit 0
fi
echo "--- ppu_rules hints ---"
grep -n -E 'pkg|sfo|self|SFOXML' /ps3dev/ppu_rules /ps3dev/base_rules || true
ls /ps3dev/bin
cp -f ICON0.PNG build/pkg/ICON0.PNG
[ -f PIC1.PNG ] && cp -f PIC1.PNG build/pkg/PIC1.PNG
sprxlinker midnight-map-ps3.elf || true
make_self_npdrm midnight-map-ps3.elf build/pkg/USRDIR/EBOOT.BIN UP0001-MMAP00001_00-0000000000000001
SFO_XML=$(find /ps3dev -maxdepth 4 -name 'sfo.xml' | head -n 1)
sfo.py --title "The Midnight Map" --appid "MMAP00001" -f "$SFO_XML" build/pkg/PARAM.SFO
pkg.py --contentid UP0001-MMAP00001_00-0000000000000001 build/pkg midnight-map-ps3.pkg
