#!/bin/bash
# 편집기 시험: et.sh "편집기 안에서 누를 키($'..' 문자열, 38자 이내)" 결과이름
# A.TXT(영문 2줄 + 한글 1줄)를 만들고 F3 로 열어 키를 넣은 뒤 그림을 tools/<결과이름>.png 로 저장
H="/mnt/h/msx/msx용프로그램들/X86FC2"
V="/root/usb/Storage Device/VMFolder/NEXTOR2/Mypro"
mkdir -p "$V/X86FC2"
cp $H/bin/X86FC2.FNT $H/bin/X86FC2.COM $H/bin/X86FC2.OVL "$V/X86FC2/"
printf 'hello world\nfoo bar hello\n\xed\x95\x9c\xea\xb8\x80 \xed\x85\x8c\xec\x8a\xa4\xed\x8a\xb8 \xed\x95\x9c\xea\xb8\x80\n' > "$V/X86FC2/A.TXT"
cd /root/re878/msxemu
rm -f /root/mt_*.ppm
MICE=1 MOUSE="${MM-3000,-9,20,0,0;3001,-9,20,0,0;3002,-9,20,0,0;3003,-9,20,0,0;3004,-9,20,0,0;3005,0,0,0,0;3010,0,0,0,1;3014,0,0,0,0}" \
FEV9968=1 FEVHD=NEXTOR2 FEVHD_F=4 ROOT=/root/usb MACHINE="MSXturboR - Panasonic FS-A1GT" \
FETYPE=$'c:|cd mypro|cd x86fc2|x86fc2|\x1f' FETYPE_F=1800 FETYPE2="$1" FETYPE22_F=${3:-4200} \
START=120 W=1280 H=800 KEYS=wait GAP=1 TAIL=${4:-4900} SHOT=/root/mt timeout 900 ./build/fehost > /root/mt.log 2>&1
ffmpeg -v error -y -i /root/mt_99.ppm -vf "crop=1100:800:100:0" $H/tools/$2.png
