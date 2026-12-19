#!/bin/bash
# usage: sweep_assign.sh slack call_limit "H:n" ...   (all shifts 0..n/2; mirror symmetry s <-> n-s)
slack=$1; lim=$2; shift 2
for hn in "$@"; do H=${hn%:*}; n=${hn#*:}
  for ((s=0; s<=n/2; s++)); do
    d=$(mktemp -d)
    t0=$(date +%s)
    r=$(python3 mkopts.py $H $n $s $slack | ./enum_assign $lim $d | tail -1)
    c=$(python3 check_sweep.py $H $n $s $slack $d)
    echo "H=$H n=$n s=$s slack=$slack | $r | $c | $(( $(date +%s)-t0 ))s"
    rm -rf $d
  done
done
