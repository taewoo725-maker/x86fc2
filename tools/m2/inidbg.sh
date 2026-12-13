#!/bin/bash
# 기존 INI 가 있을 때 연결 저장: 새 빌드와 M23 빌드 비교
H='/mnt/h/msx/msx용프로그램들/X86FC2'
V='/root/usb/Storage Device/VMFolder/NEXTOR2/Mypro/X86FC2'
sed 's/\r//' "$H/tools/m2/pick.sh" > /root/pick.sh
printf 'SCREEN = 212\r\nZZ9 = X %%s\r\n' > /root/inis.ini
K=$'\r\x12\x1f\x1f\r\x1f\x1f\r\r\r\r'
for b in new old; do
  cp /root/pick.sh /root/pick_b.sh
  [ $b = old ] && sed -i "s#\$H/bin/#\$H/backup/backup_M23_pick/bin/#g" /root/pick_b.sh
  TAIL=9000 bash /root/pick_b.sh s_$b $'\x1f\x1f\r' "$K" /root/inis.ini >/dev/null
  echo "== $b"; ls "$V" | tr '\n' ' '; echo; cat "$V/X86FC2.INI"
done
