#!/usr/bin/env bash
# Automated tests for the Traffic Signal Simulation.
# Usage: make test      (or: bash tests/run_tests.sh)
cd "$(dirname "$0")/.." || exit 1

BIN=./traffic_signal
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
PASS=0; FAIL=0

ok()   { echo "  PASS: $1"; PASS=$((PASS+1)); }
bad()  { echo "  FAIL: $1"; FAIL=$((FAIL+1)); }
check() { # check "description" command...
    local d=$1; shift
    if "$@" >/dev/null 2>&1; then ok "$d"; else bad "$d"; fi
}

[ -x "$BIN" ] || make >/dev/null || { echo "build failed"; exit 1; }

leftovers() { pgrep -f "[t]raffic_signal .*$1" | wc -l; }

echo "Test 1: normal run, 2 cycles (about 12 s)"
LOG=$TMP/t1.log
$BIN -g 1 -y 1 -r 1 -c 2 -n -l "$LOG" > "$TMP/t1.out" 2>&1
check "exit status is 0"                 test $? -eq 0
check "2 cycles reported"                grep -q "Cycles completed     : 2" "$TMP/t1.out"
check "NS GREEN phase logged twice"      test "$(grep -c 'PHASE: NS GREEN' "$LOG")" -eq 2
check "EW GREEN phase logged twice"      test "$(grep -c 'PHASE: EW GREEN' "$LOG")" -eq 2
check "four light PIDs are different"    test "$(grep 'ready' "$LOG" | grep -o 'pid [0-9]*' | sort -u | wc -l)" -eq 4
check "all children exited with status 0" test "$(grep -c 'exited, status 0' "$LOG")" -eq 4
check "no leftover processes"            test "$(leftovers "$LOG")" -eq 0

echo "Test 2: safety - NS and EW are never non-red at the same time"
awk '
$3=="light" {
    name=$2; st=$7; s[name]=st
    ns = (s["NORTH"]!="RED" && s["NORTH"]!="") || (s["SOUTH"]!="RED" && s["SOUTH"]!="")
    ew = (s["EAST"] !="RED" && s["EAST"] !="") || (s["WEST"] !="RED" && s["WEST"] !="")
    if (ns && ew) { print "CONFLICT at: " $0; bad=1 }
}
END { exit bad }' "$LOG" > "$TMP/t2.out" 2>&1
check "no conflicting green/yellow" test $? -eq 0

echo "Test 3: emergency override (SIGUSR1)"
LOG=$TMP/t3.log
$BIN -g 3 -y 1 -r 1 -e 2 -c 1 -n -l "$LOG" > "$TMP/t3.out" 2>&1 &
PID=$!
sleep 1.5; kill -USR1 $PID
wait $PID; RC=$?
check "exit status is 0"                 test $RC -eq 0
check "emergency logged"                 grep -q "EMERGENCY vehicle" "$LOG"
check "emergency counted in summary"     grep -q "Emergency overrides  : 1" "$TMP/t3.out"
check "normal cycle resumed afterwards"  grep -q "Emergency over" "$LOG"

echo "Test 4: pedestrian request (SIGUSR2)"
LOG=$TMP/t4.log
$BIN -g 3 -y 1 -r 1 -p 2 -c 1 -n -l "$LOG" > "$TMP/t4.out" 2>&1 &
PID=$!
sleep 1; kill -USR2 $PID
wait $PID; RC=$?
check "exit status is 0"                 test $RC -eq 0
check "pedestrian walk logged"           grep -q "Pedestrian crossing" "$LOG"
check "pedestrian counted in summary"    grep -q "Pedestrian crossings : 1" "$TMP/t4.out"

echo "Test 5: graceful shutdown on SIGINT (Ctrl-C)"
LOG=$TMP/t5.log
$BIN -g 2 -y 1 -r 1 -n -l "$LOG" > "$TMP/t5.out" 2>&1 &
PID=$!
sleep 2.5; kill -INT $PID
wait $PID; RC=$?
check "exit status is 0"                 test $RC -eq 0
check "children terminated and reaped"   test "$(grep -c 'exited, status 0' "$LOG")" -eq 4
check "no leftover processes"            test "$(leftovers "$LOG")" -eq 0

echo "Test 6: graceful shutdown on SIGTERM"
LOG=$TMP/t6.log
$BIN -g 2 -y 1 -r 1 -n -l "$LOG" > "$TMP/t6.out" 2>&1 &
PID=$!
sleep 2; kill -TERM $PID
wait $PID; RC=$?
check "exit status is 0"                 test $RC -eq 0
check "no leftover processes"            test "$(leftovers "$LOG")" -eq 0

echo "Test 7: bad arguments are rejected"
$BIN -g 0 >/dev/null 2>&1;      check "-g 0 rejected"   test $? -ne 0
$BIN -y abc >/dev/null 2>&1;    check "-y abc rejected" test $? -ne 0
$BIN stray >/dev/null 2>&1;     check "stray argument rejected" test $? -ne 0

echo
echo "Result: $PASS passed, $FAIL failed"
[ "$FAIL" -eq 0 ]
