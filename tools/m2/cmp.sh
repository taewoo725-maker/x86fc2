#!/bin/sh
# 화면 비교 시험: sh cmp.sh <태그> [소스 폴더(기본 X86FC2, 또는 backup_before_opt)]
# 같은 키 순서를 돌려 /root/x2t/img_<태그>/NN.png 로 저장 (두 태그를 PIL 로 픽셀 비교)
TAG=$1; D=${2:-/mnt/h/msx/msx용프로그램들/X86FC2}
T=$(printf '\t'); BS=$(printf '\b\b\b\b\b')
export SRCD=$D BIN=$D/bin
H=/mnt/h/msx/msx용프로그램들/X86FC2/tools/m2
sh $H/tbuild.sh >/dev/null
OUT=/root/x2t/img_$TAG; rm -rf $OUT; mkdir -p $OUT
n=0
run() { n=$((n+1)); sh $H/prep.sh; cd /root/x2t; FETYPE="$1" FETYPE_F=400 KEYS="" START=800 GAP=30 TAIL=${2:-100} sh $H/run.sh >/dev/null; cp /root/x2t/out/s_99.png $OUT/$(printf %02d $n).png; }
run "c:|cd testdir|\\x86fc2|"
run "c:|cd testdir|\\x86fc2|f"
run "c:|cd testdir|\\x86fc2|jjjjjd"
run "c:|cd testdir|\\x86fc2|jjjr${BS}ZZ.DAT|"
run "c:|cd testdir|\\x86fc2|jjjr"
run "c:|cd testdir|\\x86fc2|jj${T}j|${T}"
run "c:|cd testdir|\\x86fc2|jjb"
run "c:|cd testdir|\\x86fc2|jjjjm"
run "c:|cd testdir|\\x86fc2|js"
run "c:|cd testdir|\\x86fc2|fjjjjx"
ls $OUT | wc -l
