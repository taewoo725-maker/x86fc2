#!/bin/bash
# 압축 시험 한꺼번에: atall.sh 이름1 이름2 ...  (결과 그림 tools/a_<이름>.png)
for a in "$@"; do
  echo "=== $a"
  /root/at.sh "$a" "a_$a"
done
