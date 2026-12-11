#!/bin/sh
# 큰 파일 복사 (X86FC2.FNT 252,669B → OTHER\)
T=$(printf '\t')
cd "$(dirname "$0")"
sh t.sh "c:|x86fc2|${T}j|${T}jjjjjjji|" "" 200
cp /root/x2t/out/s_99.png ./t9.png
ls -l "/root/x2t/root/Storage Device/VMFolder/NEXTOR2/OTHER"
cmp "/root/x2t/root/Storage Device/VMFolder/NEXTOR2/OTHER/X86FC2.FNT" "/root/x2t/root/Storage Device/VMFolder/NEXTOR2/X86FC2.FNT" && echo SAME
