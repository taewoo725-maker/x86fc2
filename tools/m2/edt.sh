H=/mnt/h/msx/msx용프로그램들/X86FC2
for TAG in before after; do
  if [ $TAG = before ]; then D=$H/backup/backup_M16_before_opt3; else D=$H; fi
  export SRCD=$D BIN=$D/bin
  sh $H/tools/m2/tbuild.sh >/dev/null 2>&1
  sh $H/tools/m2/prep.sh >/dev/null 2>&1
  cd /root/x2t
  FETYPE=$'c:|cd testdir|\\x86fc2|\x1f\x1fe\tabrkskek\x13\x1b' FETYPE_F=400 KEYS="" START=800 GAP=30 TAIL=${TL:-300} sh $H/tools/m2/run.sh >/dev/null 2>&1
  V="/root/x2t/root/Storage Device/VMFolder/NEXTOR2/TESTDIR"
  echo "$TAG: $(od -An -c "$V/A.TXT" | head -3 | tr -s ' ')  $(md5sum < "$V/A.TXT")"
done
