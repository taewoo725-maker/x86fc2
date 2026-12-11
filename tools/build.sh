#!/bin/sh
# 빌드 (WSL): sh tools/build.sh   → bin/X86FC2.COM + bin/X86FC2.OVL  (글꼴 FNT 는 fnt1to2.py 로 따로)
D="$(cd "$(dirname "$0")/.." && pwd)"
cd "$D/src" && python3 ../tools/mkstr.py kstr.inc && pasmo --bin x86fc2.asm ../bin/X86FC2.COM && ls -l ../bin/X86FC2.COM && python3 ../tools/mkovl.py x86fc2.asm ../bin/X86FC2.OVL
