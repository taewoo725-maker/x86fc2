#!/bin/bash
# 압축 시험: at.sh <압축파일 이름> <결과이름> [추출 항목 번호(0부터)]
#  시험용 폴더(USB 의 X86FC2 폴더)에 압축 파일들을 두고, 해당 파일을 열어 Enter 로 풀고 그림 + 풀린 파일 비교
H="/mnt/h/msx/msx용프로그램들/X86FC2"
V="/root/usb/Storage Device/VMFolder/NEXTOR2/Mypro/X86FC2"
T=/root/at_files
mkdir -p "$V"
cp $H/bin/X86FC2.FNT $H/bin/X86FC2.COM $H/bin/X86FC2.OVL "$V/"
rm -f "$V"/GPL-2 "$V"/*.TXT "$V"/*.ZIP "$V"/*.LZH "$V"/*.ARJ
cp $T/*.ZIP $T/*.LZH $T/*.ARJ "$V/" 2>/dev/null
ARC="$1"
# 순서: ../, 압축 파일들(이름순)
IDX=$(ls "$V" | grep -v "^X86FC2" | sort | grep -n "^$ARC$" | cut -d: -f1)
D=""; for i in $(seq 1 $IDX); do D="$D"$'\x1f'; done
cd /root/re878/msxemu
rm -f /root/mt_*.ppm
MICE=1 MOUSE="${MM-3000,0,0,0,0}" FEV9968=1 FEVHD=NEXTOR2 FEVHD_F=4 ROOT=/root/usb MACHINE="MSXturboR - Panasonic FS-A1GT" \
FETYPE="c:|cd mypro|cd x86fc2|x86fc2|$D"$'\r' FETYPE_F=1800 FETYPE2=$'\r\r' FETYPE22_F=${3:-4200} \
START=120 W=1280 H=800 KEYS=wait GAP=1 TAIL=${4:-6500} SHOT=/root/mt timeout 1200 ./build/fehost > /root/mt.log 2>&1
ffmpeg -v error -y -i /root/mt_99.ppm -vf "crop=1100:800:100:0" $H/tools/$2.png
for f in BIG.TXT GPL-2; do [ -f "$V/$f" ] && { ls -l "$V/$f"; cmp "$V/$f" $T/ref_$f && echo "SAME $f"; }; done
