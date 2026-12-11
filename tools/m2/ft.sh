#!/bin/sh
# 파일 작업 시험: sh ft.sh <번호> "<FETYPE>" ; 결과 그림 ft<번호>.png, 호스트 폴더 목록
H=/mnt/h/msx/msx용프로그램들/X86FC2/tools/m2
sh $H/t.sh "$2" "" ${3:-150} >/dev/null 2>&1
cp /root/x2t/out/s_99.png $H/ft$1.png
V="/root/x2t/root/Storage Device/VMFolder/NEXTOR2"
(cd "$V" && find . -type f \( -path './TESTDIR/*' -o -path './OTHER/*' -o -name 'A.TXT' -o -name 'B.TXT' -o -path './SUB1/*' \) | sort | xargs ls -l | awk '{print $5, $9}')
