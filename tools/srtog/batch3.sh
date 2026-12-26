#!/bin/bash
# batch3.sh REL ids...
R=$1; shift
for h in "$@"; do mkdir -p runs_$R; [ -f runs_$R/$h/run.json ] && continue; SRTOG_REL=$R timeout 1800 python3 run.py 0x$h 2 > runs_$R/log_$h.txt 2>&1; done
