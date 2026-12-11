#!/bin/bash
# usage: atab.sh <bindir> <tag> <archive file...>   (files from /root/re878/msxemu/tests/data/arc or /root/arcx)
BIN="$1"; TAG="$2"; shift 2
H="/mnt/h/msx/msx용프로그램들/X86FC2"
W=/root/x2t
V="$W/root/Storage Device/VMFolder/NEXTOR2"
OUT=/root/arcres_$TAG; rm -rf $OUT; mkdir -p $OUT
for f in "$@"; do
  src=/root/re878/msxemu/tests/data/arc/$f; [ -f "$src" ] || src=/root/arcx/$f
  ext="${f##*.}"
  REL=1 BIN=$BIN sh $H/tools/m2/prep.sh >/dev/null 2>&1
  cp $BIN/X86FC2.COM $BIN/X86FC2.OVL $BIN/X86FC2.FNT "$V/"
  cp $BIN/X86FC2.COM $BIN/X86FC2.OVL $BIN/X86FC2.FNT "$V/MYPRO/X86FC2/"
  cp "$src" "$V/TESTDIR/0.$ext"
  rm -f "$V/TESTDIR/BIG.COM"
  cd /root/re878/msxemu
  rm -f /root/mt_*.ppm
  FEV9968=1 FEVHD=NEXTOR2 FEVHD_F=4 ROOT=$W/root MACHINE="MSXturboR - Panasonic FS-A1GT" \
   FETYPE="c:|cd testdir|\\x86fc2|"$'\x1f\x1f'"${ENT:-$'\r\r\r'}" FETYPE_F=400 \
   START=120 W=1280 H=800 KEYS=wait GAP=1 TAIL=${TL:-12000} SHOT=/root/mt timeout 1200 ./build/fehost > /root/mt.log 2>&1
  cp /root/mt_99.ppm $OUT/$f.ppm 2>/dev/null
  ( cd "$V/TESTDIR" && for x in *; do case "$x" in A.TXT|B.TXT|HELLO.COM|T.BAT|SUB1|0.$ext) ;; *) echo "$f $x $(md5sum < "$x" | cut -c1-32) $(stat -c %s "$x")";; esac; done ) | tee -a $OUT/res.txt
  echo "$f done"
done
