#!/bin/sh
# usage: mt.sh "MOUSEevents" "FETYPE" outname [TAIL]
H="/mnt/h/msx/msx용프로그램들/X86FC2"
V="/root/usb/Storage Device/VMFolder/NEXTOR2/Mypro"
mkdir -p "$V/X86FC2"
cp $H/bin/X86FC2.FNT "$V/X86FC2/"; if [ -n "$DBG" ]; then cp /root/TST.COM "$V/X86FC2/X86FC2.COM"; cp /root/TST.OVL "$V/X86FC2/X86FC2.OVL"; else cp $H/bin/X86FC2.COM $H/bin/X86FC2.OVL "$V/X86FC2/"; fi
cd /root/re878/msxemu
rm -f /root/mt_*.ppm
MICE=1 MOUSE="$1" FEV9968=1 FEVHD=NEXTOR2 FEVHD_F=4 ROOT=/root/usb MACHINE="MSXturboR - Panasonic FS-A1GT" FETYPE="$2" FETYPE_F=1800 START=120 W=1280 H=800 KEYS=wait GAP=1 TAIL=${4:-1400} SHOT=/root/mt timeout 900 ./build/fehost > /root/mt.log 2>&1
ls /root/mt_*.ppm | tail -2
ffmpeg -v error -y -i /root/mt_99.ppm -vf "crop=1100:800:100:0" /mnt/h/msx/msx용프로그램들/X86FC2/tools/$3.png
