#!/bin/sh
# run.sh SECONDS SHOT_EVERY INPUT: a test run with screenshots, converted to PNG; the log, output and shots go to build.
cd "$(dirname "$0")/build" && rm -f jsrf.log shot*
JSRF_SHOT=$2 JSRF_INPUT="$3" timeout "$1" ../jsrf.exe > out.txt 2>&1
echo "exit $?"
grep -v "^  \|missing file" out.txt | grep -v "fps" | head -30
grep -A25 "CRASH\|no frame" out.txt | head -40
grep fps out.txt | tail -3
python ../tools/shots.py . | awk '{print $1, $3}' | tr '\n' ' '
