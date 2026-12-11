#!/bin/sh
# 사용: t.sh "FETYPE글" "KEYS" [TAIL]  → 결과 그림 /root/x2t/out
H="/mnt/h/msx/msx용프로그램들/X86FC2"
sh $H/tools/build.sh >/dev/null && sh $H/tools/m2/tbuild.sh >/dev/null && sh $H/tools/m2/prep.sh
cd /root/x2t
FETYPE="$1" FETYPE_F=${FT:-400} KEYS="$2" START=${START:-800} GAP=${GAP:-30} TAIL=${3:-100} sh $H/tools/m2/run.sh
