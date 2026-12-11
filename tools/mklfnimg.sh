#!/bin/sh
# 긴 이름 시험용 하드 이미지 (WSL, mtools·sfdisk 필요). NEXTOR.SYS 는 Nextor 2 것, COMMAND2.COM 은 MSX-DOS2 것을 인자로.
# 사용: mklfnimg.sh NEXTOR.SYS COMMAND2.COM X86FC2.COM X86FC2.FNT out.img
set -e
NS="$1"; CMD="$2"; COM="$3"; FNT="$4"; IMG="$5"
rm -f "$IMG"; truncate -s 32M "$IMG"
printf 'label: dos\nstart=2048, type=6, bootable\n' | sfdisk "$IMG" >/dev/null
P="$IMG@@1048576"
mformat -i "$P" -H 2048 -v LFN ::
mcopy -i "$P" "$NS" "$CMD" "$COM" "$FNT" ::
mmd -i "$P" ::/MYPRO
mcopy -i "$P" "$COM" "$FNT" ::/MYPRO/
T=$(mktemp -d); cd "$T"
echo hi > "A long root file name.txt"; echo x > "Test file with a long name.txt"
echo k > "한글 이름 파일.txt"; echo k > "가나다라마바사.txt"; echo y > SHORT.TXT
mkdir "Another Long Name Folder"; echo a > "하위 폴더 안의 긴 이름 파일.txt"
mcopy -i "$P" -s ./* ::
mcopy -i "$P" "하위 폴더 안의 긴 이름 파일.txt" ::/MYPRO/
# 시험 실행(fehost): FEVHD=- FEVHD_F=2 FEHD=0:/lfn.img FEHD_F=4 FEV9968=1 FETYPE="c:|x86fc2|" (이미지는 ROOT 폴더 안에)
