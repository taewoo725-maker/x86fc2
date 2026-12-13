#!/bin/bash
# 연결 선택창 시험: pick.sh <결과이름> <첫 글(Enter 뒤)> [둘째 글] [INI 파일]
#  X86FC2 폴더에 A.QQ1(연결 없는 확장자)만 두고 실행: 아래 1번 → Enter(연결할까요?) 뒤의 글은 인자로.
H="/mnt/h/msx/msx용프로그램들/X86FC2"
V="/root/usb/Storage Device/VMFolder/NEXTOR2/Mypro/X86FC2"
rm -rf "$V"; mkdir -p "$V/SUB"
cp "$H/bin/X86FC2.COM" "$H/bin/X86FC2.OVL" "$H/bin/X86FC2.FNT" "$V/"
echo hi > "$V/A.QQ1"
echo hi > "$V/B.SC5"
cp "$H/tools/m2/HELLO.COM" "$V/SUB/VIEW1.COM"
[ -n "$4" ] && cp "$4" "$V/X86FC2.INI"
cd /root/re878/msxemu
rm -f /root/mt_*.ppm
FEV9968=1 FEVHD=NEXTOR2 FEVHD_F=4 ROOT=/root/usb MACHINE="MSXturboR - Panasonic FS-A1GT" \
FETYPE="c:|cd mypro|cd x86fc2|x86fc2|$2" FETYPE_F=1800 FETYPE2="$3" FETYPE22_F=4200 \
START=120 W=1280 H=800 KEYS=wait GAP=1 TAIL=${TAIL:-6000} SHOT=/root/mt timeout 1200 ./build/fehost > /root/mt.log 2>&1
ffmpeg -v error -y -i /root/mt_99.ppm -vf "crop=1100:800:100:0" $H/tools/$1.png
cat "$V/X86FC2.INI" 2>/dev/null
