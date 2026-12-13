#!/bin/bash
# Usage: ./check.sh   (run in the project folder, after make)
BIN=./codexion
PASS=0; FAIL=0
ok()  { PASS=$((PASS+1)); echo "  [OK]   $1"; }
bad() { FAIL=$((FAIL+1)); echo "  [FAIL] $1"; }

# ---------- log checker ----------
# $1=file $2=required(compiles per coder, 0 = don't check) $3=expect_burnout(yes/no)
check_log() {
	local f=$1 req=$2 exp=$3
	if grep -vqE '^[0-9]+ [0-9]+ (has taken a dongle|is compiling|is debugging|is refactoring|burned out)$' "$f"; then
		bad "bad line format"; return 1; fi
	awk '{ if ($1 < p) { print "time goes back at line " NR; e=1 } p=$1 } END { exit e }' "$f" \
		|| { bad "timestamps not monotonic"; return 1; }
	local nb; nb=$(grep -c 'burned out' "$f")
	if [ "$exp" = yes ]; then
		[ "$nb" -eq 1 ] || { bad "expected exactly 1 burnout, got $nb"; return 1; }
		[ "$(tail -1 "$f" | grep -c 'burned out')" -eq 1 ] || { bad "lines after burnout"; return 1; }
	else
		[ "$nb" -eq 0 ] || { bad "unexpected burnout"; return 1; }
	fi
	awk '
	/has taken a dongle/ { t[$2]++ }
	/is compiling/ { if (t[$2] < 2) { print "coder " $2 " compiles w/o 2 dongles (line " NR ")"; e=1 } t[$2]=0; c[$2]++ }
	END { for (k in c) if (REQ > 0 && EXP == "no" && c[k] < REQ) { print "coder " k " only " c[k] " compiles"; e=1 } exit e }
	' REQ="$req" EXP="$exp" "$f" || { bad "dongle/compile logic"; return 1; }
	return 0
}

# $1=name $2=expect_burnout $3..=args
run_case() {
	local name=$1 exp=$2; shift 2
	local req=$6
	timeout 60 $BIN "$@" > /tmp/cx.out 2>/tmp/cx.err
	local rc=$?
	if [ $rc -eq 124 ]; then bad "$name: HANG (timeout)"; return; fi
	if [ $rc -ge 128 ]; then bad "$name: CRASH rc=$rc"; return; fi
	check_log /tmp/cx.out "$req" "$exp" && ok "$name" || echo "         ^ in case: $name ($*)"
}

echo "== 1. Build =="
make >/tmp/cx.mk 2>&1 && ok "make" || bad "make"
[ -x $BIN ] && ok "binary named codexion" || bad "no binary"
make 2>&1 | grep -qiE 'cc |gcc |clang' && bad "relink on 2nd make" || ok "no relink"
which norminette >/dev/null && { norminette . 2>&1 | grep -q Error && bad "norminette errors" || ok "norminette"; }
grep -nE '^(static )?(int|long|char|t_[a-z_]+)[[:space:]]+[a-z_]+[[:space:]]*(=|;)' *.c 2>/dev/null | grep -v '(' \
	&& bad "possible global variable (check above)" || ok "no globals found"
grep -nE '//' *.c *.h 2>/dev/null | grep -v '^.*://' | head -1 | grep -q . && bad "// comment (C89)" || ok "no // comments"

echo "== 2. Invalid args (must fail, no crash) =="
bads=(
"" "5 800 200 200 200 5 0" "5 800 200 200 200 5 0 fifo extra"
"0 800 200 200 200 5 0 fifo" "-5 800 200 200 200 5 0 fifo" "5 -1 200 200 200 5 0 fifo"
"5 800 200 200 200 5 -1 fifo" "abc 800 200 200 200 5 0 fifo" "5 12a 200 200 200 5 0 fifo"
"5 1.5 200 200 200 5 0 fifo" "5 + 200 200 200 5 0 fifo" "5 - 200 200 200 5 0 fifo"
"5 99999999999 200 200 200 5 0 fifo" "5 2147483648 200 200 200 5 0 fifo"
"5 800 200 200 200 5 0 FIFO" "5 800 200 200 200 5 0 Edf" "5 800 200 200 200 5 0 rr"
)
for a in "${bads[@]}"; do
	$BIN $a >/dev/null 2>&1; rc=$?
	if [ $rc -eq 0 ] || [ $rc -ge 128 ]; then bad "should reject cleanly: [$a] rc=$rc"; else ok "reject [$a]"; fi
done
$BIN 5 "" 200 200 200 5 0 fifo >/dev/null 2>&1; [ $? -eq 1 ] && ok 'reject empty string arg' || bad 'empty string arg'
$BIN 5 800 200 200 200 5 0 "fifo " >/dev/null 2>&1; [ $? -eq 1 ] && ok 'reject "fifo "' || bad 'fifo + space'

echo "== 3. Must finish without burnout =="
for s in fifo edf; do
	run_case "1 coder ($s) burns out" yes 1 800 200 200 200 5 0 $s
	run_case "2 coders $s"  no  2 800 200 200 200 5 0 $s
	run_case "3 coders $s"  no  3 800 200 200 200 5 0 $s
	run_case "5 coders $s"  no  5 800 200 200 200 7 0 $s
	run_case "cooldown 100 $s" no 5 1200 200 200 200 3 100 $s
	run_case "debug=refactor=0 $s" no 5 1200 200 0 0 3 0 $s
	run_case "50 coders $s" no 50 2000 200 200 200 3 0 $s
	run_case "200 coders $s" no 200 2500 200 200 200 3 0 $s
done

echo "== 4. Must burn out =="
for s in fifo edf; do
	run_case "4 310 200 100 100 ($s)" yes 4 310 200 100 100 10 0 $s
	run_case "5 400 200 200 200 ($s)" yes 5 400 200 200 200 5 0 $s
	run_case "burnout < compile ($s)" yes 3 100 200 100 100 5 0 $s
done

echo "== 5. Burnout precision (<= 10ms) =="
for a in "1 800 200 200 200 5 0 fifo" "4 310 200 100 100 10 0 fifo" "5 400 200 200 200 5 0 edf"; do
	set -- $a; $BIN $a > /tmp/cx.out
	t=$(grep 'burned out' /tmp/cx.out | cut -d' ' -f1)
	id=$(grep 'burned out' /tmp/cx.out | cut -d' ' -f2)
	last=$(grep " $id is compiling" /tmp/cx.out | tail -1 | cut -d' ' -f1); [ -z "$last" ] && last=0
	d=$((t - last - $2))
	[ $d -ge 0 ] && [ $d -le 10 ] && ok "[$a] delay=${d}ms" || bad "[$a] delay=${d}ms"
done

echo "== 6. Exit code and speed after finish =="
s=$(date +%s%N); $BIN 5 800 200 200 200 3 0 edf >/dev/null; rc=$?; e=$(( ($(date +%s%N)-s)/1000000 ))
[ $rc -eq 0 ] && ok "exit code 0 (${e}ms)" || bad "exit code $rc"

echo "== 7. Stress: 100 runs (hang / crash / format) =="
f=0
for i in $(seq 1 40); do
	timeout 30 $BIN 5 800 100 100 100 5 0 edf > /tmp/cx.out; rc=$?
	[ $rc -ne 0 ] && { f=1; echo "    run $i rc=$rc"; break; }
	check_log /tmp/cx.out 5 no >/dev/null 2>&1 || { f=1; echo "    run $i bad log"; break; }
done
[ $f -eq 0 ] && ok "40 runs edf" || bad "stress edf"
f=0
for i in $(seq 1 10); do
	timeout 30 $BIN 200 2500 200 200 200 3 0 fifo > /dev/null; [ $? -ne 0 ] && { f=1; break; }
done
[ $f -eq 0 ] && ok "10 runs 200 coders" || bad "stress 200"

echo "== 8. Under CPU load =="
for i in 1 2 3 4; do (timeout 20 sh -c 'while :; do :; done' &) ; done
$BIN 4 310 200 100 100 10 0 fifo > /tmp/cx.out
t=$(grep 'burned out' /tmp/cx.out | cut -d' ' -f1); id=$(grep 'burned out' /tmp/cx.out | cut -d' ' -f2)
last=$(grep " $id is compiling" /tmp/cx.out | tail -1 | cut -d' ' -f1); [ -z "$last" ] && last=0
d=$((t - last - 310)); [ $d -le 10 ] && ok "burnout delay under load ${d}ms" || bad "under load ${d}ms"
pkill -f 'while :; do :; done' 2>/dev/null

echo "== 9. Sanitizers / valgrind =="
SRC=$(ls *.c)
cc -Wall -Wextra -Werror -pthread -g -fsanitize=thread $SRC -o /tmp/cx_tsan 2>/dev/null
cc -Wall -Wextra -Werror -pthread -g -fsanitize=address -fno-omit-frame-pointer $SRC -o /tmp/cx_asan 2>/dev/null
for a in "5 800 200 200 200 3 0 edf" "5 800 200 200 200 3 0 fifo" "4 310 200 100 100 10 0 fifo" "1 800 200 200 200 5 0 fifo" "2 800 200 200 200 3 100 edf"; do
	/tmp/cx_tsan $a 2>&1 >/dev/null | grep -q 'WARNING: ThreadSanitizer' && bad "TSAN [$a]" || ok "TSAN [$a]"
	/tmp/cx_asan $a 2>&1 >/dev/null | grep -q 'ERROR: \(Address\|Leak\)' && bad "ASAN [$a]" || ok "ASAN [$a]"
done
if which valgrind >/dev/null; then
	for a in "5 800 200 200 200 2 0 edf" "4 310 200 100 100 10 0 fifo" "1 800 200 200 200 5 0 fifo"; do
		valgrind -q --leak-check=full --show-leak-kinds=all --error-exitcode=9 $BIN $a >/dev/null 2>&1
		[ $? -eq 9 ] && bad "valgrind [$a]" || ok "valgrind [$a]"
		valgrind -q --tool=helgrind --error-exitcode=9 $BIN $a >/dev/null 2>&1
		[ $? -eq 9 ] && bad "helgrind [$a]" || ok "helgrind [$a]"
	done
	valgrind -q --leak-check=full --error-exitcode=9 $BIN 0 800 200 200 200 5 0 fifo >/dev/null 2>&1
	[ $? -eq 9 ] && bad "valgrind on invalid args" || ok "valgrind on invalid args"
else
	echo "  (valgrind not installed, skipped)"
fi

echo "== 10. Forbidden functions =="
allowed='pthread_create|pthread_join|pthread_mutex_|pthread_cond_|gettimeofday|clock_gettime|usleep|write|malloc|free|printf|fprintf|strcmp|strlen|atoi|memset|__|_ITM|_fini|_init|_start|stderr|stdout|memcpy|puts|putchar|fwrite'
nm -u $BIN 2>/dev/null | awk '{print $2}' | grep -vE "^($allowed)" | sed 's/@.*//' | grep -vE '^(|GLIBC)' \
	| while read s; do echo "  [WARN] external symbol: $s"; done

echo
echo "RESULT: $PASS passed, $FAIL failed"
[ $FAIL -eq 0 ]
