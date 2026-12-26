#!/bin/bash
for h in "$@"; do [ -f runs/$h/run.json ] && continue; timeout 1500 python3 run.py 0x$h 2 > runs_$h.txt 2>&1; done
