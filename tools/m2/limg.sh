#!/bin/sh
# 긴 이름 하드 이미지 시험 (진짜 FAT16 + 긴 이름): sh limg.sh <번호> "<FETYPE>" [TAIL] [FETYPE2]
#  이미지 /root/x2t/root/lfn.img (실행 뒤 mdir/mtype 으로 확인), 그림 lf<번호>.png
H=/mnt/h/msx/msx용프로그램들/X86FC2
ND="/mnt/h/msx/####USB X86MSX/nextordos/NEXTORDOS2"
W=/root/x2t
sh $H/tools/build.sh >/dev/null && sh $H/tools/m2/tbuild.sh >/dev/null
# 기계 ROOT (prep.sh 일부)
rm -rf $W/root; mkdir -p $W/root
cp -r $HOME/t/m_a1gt/Machines $W/root/
printf '[State]\nMachine=MSXturboR - Panasonic FS-A1GT\nLanguage=ko\nResume=0\nResume2=0\n' > $W/root/x86msx.ini
R="/mnt/h/msx/X86MSX_USB_백업_20261204/Machines/Shared Roms/X86-VHD-Nextor.rom"; [ -f "$R" ] || R="/mnt/h/msx/NEWmsx/X86MSX_USB/Machines/Shared Roms/X86-VHD-Nextor.rom"
cp "$R" "$W/root/Machines/Shared Roms/"
IMG=$W/root/lfn.img
rm -f $IMG; truncate -s ${IMGSZ:-32M} $IMG
printf 'label: dos\nstart=2048, type=6, bootable\n' | sfdisk $IMG >/dev/null
P="$IMG@@1048576"
mformat -i "$P" -H 2048 -v LFN ::
cp $W/TST.COM $W/X86FC2.COM; cp $W/TST.OVL $W/X86FC2.OVL; cp $H/bin/X86FC2.FNT $W/X86FC2.FNT
mcopy -i "$P" "$ND/NEXTOR.SYS" "$ND/COMMAND2.COM" $W/X86FC2.COM $W/X86FC2.OVL $W/X86FC2.FNT ::
T=$(mktemp -d); cd "$T"
echo hi > "A long root file name.txt"; echo k > "한글 이름 파일.txt"; echo y > SHORT.TXT; echo z > "가나다라마바사.txt"
mkdir "Source Long Folder"; echo a > "Source Long Folder/inner long file name.txt"; echo b > "Source Long Folder/짧은.txt"
mkdir DST; mkdir "Dest Long Folder"; if [ -n "$EMPTYD" ]; then mkdir "Empty Long Dir"; fi
if [ -n "$COLL" ]; then echo c > "Dest Long Folder/A long root xxxx.txt"; fi
python3 - <<'PY'
u = ''.join('%d번째 줄: 안녕하세요 Hello 한글 테스트 가나다라마바사 UTF-8\n' % i for i in range(1, 80))
open('UTF8.TXT', 'wb').write(u.encode('utf-8'))
e = ''.join('%d번째 줄: 안녕하세요 Hello EUC 한글 파일 가나다\n' % i for i in range(1, 80))
open('EUC.TXT', 'wb').write(e.encode('euc-kr'))
PY
mcopy -i "$P" -s ./* ::
cd /; rm -rf "$T"
cd $W
if [ -n "$IMGIN" ]; then cp $IMGIN $IMG; fi
rm -rf $W/out; mkdir -p $W/out; cd /root/re878/msxemu
FETYPE="$2" FETYPE_F=${FT:-400} FETYPE2="$4" FETYPE2_F=${FT2:-1000} FEV9968=1 ROOT=$W/root MACHINE="MSXturboR - Panasonic FS-A1GT" FEVHD=- FEVHD_F=2 FEHD=0:/lfn.img FEHD_F=4 START=800 GAP=30 TAIL=${3:-200} SHOT=$W/out/s timeout 300 ./build/fehost > $W/out/log.txt 2>&1
python3 - <<'PY'
import glob
from PIL import Image
for f in glob.glob('/root/x2t/out/s_*.ppm'):
    Image.open(f).save(f[:-4]+'.png')
PY
cp $W/out/s_99.png $H/tools/m2/lf$1.png 2>/dev/null
mdir -i "$P" -/ -a ::  2>&1 | head -${MDIR:-60}
cp $IMG $W/last.img
dd if=$IMG of=$W/part.img bs=1M skip=1 2>/dev/null
echo "--- fsck"; fsck.fat -n $W/part.img 2>&1 | head -12
