#!/bin/bash
# INI 크기 시험: 약 3.5KB(끝에 연결 줄) → 연결 추가 뒤 모두 남아야 함 / 4KB 초과 → 파일이 그대로여야 함
H="/mnt/h/msx/msx용프로그램들/X86FC2"
V="/root/usb/Storage Device/VMFolder/NEXTOR2/Mypro/X86FC2"
sed 's/\r//' "$H/tools/m2/pick.sh" > /root/pick.sh
python3 - <<'E'
def make(path, n):
    s = 'SCREEN = 424\r\n;X86FC2 long-first-word comment\r\n'
    i = 0
    while len(s) < n:
        s += '; filler line %03d ................................\r\n' % i
        i += 1
    s += 'ZZ9 = TAILCMD %s\r\n'
    open(path, 'w', newline='').write(s)
make('/root/ini35.ini', 3500)
make('/root/ini50.ini', 5000)
E
KEYS2=$'\r\x12\x1f\x1f\r\x1f\x1f\r\r'
bash /root/pick.sh i35 $'\x1f\x1f\r' "$KEYS2" /root/ini35.ini >/dev/null
echo "== 3.5KB: size before/after"; wc -c < /root/ini35.ini; wc -c < "$V/X86FC2.INI"
grep -c 'filler' /root/ini35.ini; grep -c 'filler' "$V/X86FC2.INI"; grep 'ZZ9\|QQ1\|long-first\|SCREEN' "$V/X86FC2.INI"
bash /root/pick.sh i50 $'\x1f\x1f\r' "$KEYS2" /root/ini50.ini >/dev/null
echo "== 5KB"; cmp /root/ini50.ini "$V/X86FC2.INI" && echo UNCHANGED
