#!/bin/sh
# F6 이름 바꾸기: TESTDIR 의 B.TXT → NEW.DAT
BS=$(printf '\b\b\b\b\b')
cd "$(dirname "$0")"
sh t.sh "c:|x86fc2|jj|jjjr${BS}NEW.DAT|" "" 200
cp /root/x2t/out/s_99.png ./t4.png
ls "/root/x2t/root/Storage Device/VMFolder/NEXTOR2/TESTDIR"
