#!/bin/sh
# 시험 빌드 COM 을 /root/x2t/TST.COM 으로 (prep.sh 가 이게 있으면 X86FC2.COM 대신 넣음)
H="${SRCD:-/mnt/h/msx/msx용프로그램들/X86FC2}"
cd $H/src && python3 ../tools/mkstr.py kstr.inc && python3 ../tools/mktst.py x86fc2.asm /root/x2t/tst.asm && cp *.inc /root/x2t/ && cd /root/x2t && pasmo --bin tst.asm TST.COM && ls -l TST.COM && python3 $H/tools/mkovl.py /root/x2t/tst.asm /root/x2t/TST.OVL /root/x2t/ovw
