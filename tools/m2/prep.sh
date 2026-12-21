#!/bin/sh
# 시험용 ROOT 만들기 (WSL root 로 실행): sh prep.sh   (NEXTOR/COMMAND2 = USB 복사본 폴더, 기종 ROM = $HOME/t/m_a1gt)
W=/root/x2t
SRC="/mnt/h/msx/msx용프로그램들/X86FC2"
ND="/mnt/h/msx/####USB X86MSX/nextordos/NEXTORDOS2"
rm -rf $W/root; mkdir -p $W/root
cp -r $HOME/t/m_a1gt/Machines $W/root/
printf '[State]\nMachine=MSXturboR - Panasonic FS-A1GT\nLanguage=ko\nResume=0\nResume2=0\n' > $W/root/x86msx.ini
R="/mnt/h/msx/X86MSX_USB_백업_20261204/Machines/Shared Roms/X86-VHD-Nextor.rom"; [ -f "$R" ] || R="/mnt/h/msx/NEWmsx/X86MSX_USB/Machines/Shared Roms/X86-VHD-Nextor.rom"
cp "$R" "$W/root/Machines/Shared Roms/"
V="$W/root/Storage Device/VMFolder/NEXTOR2"
mkdir -p "$V/MYPRO/X86FC2" "$V/TESTDIR/SUB1" "$V/OTHER"
cp "$ND/COMMAND2.COM" "$ND/MSXDOS2.SYS" "$ND/NEXTOR.SYS" "$V/"
cp "${BIN:-$SRC/bin}/X86FC2.FNT" "$V/MYPRO/X86FC2/"
if [ -f $W/TST.COM ] && [ -z "$REL" ]; then cp $W/TST.COM "$V/MYPRO/X86FC2/X86FC2.COM"; else cp "$SRC/bin/X86FC2.COM" "$V/MYPRO/X86FC2/"; fi
cp "$SRC/tools/m2/HELLO.COM" "$V/TESTDIR/"
echo hi > "$V/TESTDIR/A.TXT"; echo hi > "$V/TESTDIR/B.TXT"; mkdir -p "$V/TESTDIR/SUB1/DEEP"; echo yo > "$V/TESTDIR/SUB1/C.TXT"; echo deep > "$V/TESTDIR/SUB1/DEEP/D.TXT"
cp "$SRC/tools/m2/HELLO.COM" "$V/TESTDIR/BIG.COM"; head -c 30000 /dev/zero >> "$V/TESTDIR/BIG.COM"; head -c 70000 /dev/urandom > "$V/OTHER/BIG.DAT"
echo x > "$V/OTHER/ZZ.TXT"; printf "ECHO bat>BAT.OUT\r\n" > "$V/TESTDIR/T.BAT"
if [ -f $W/TST.OVL ] && [ -z "$REL" ]; then cp $W/TST.OVL "$V/MYPRO/X86FC2/X86FC2.OVL"; else cp "${BIN:-$SRC/bin}/X86FC2.OVL" "$V/MYPRO/X86FC2/" 2>/dev/null; fi
cp "$V/MYPRO/X86FC2/"X86FC2.* "$V/"
