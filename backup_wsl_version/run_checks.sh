#!/usr/bin/env bash
# run_checks.sh - runs the whole test checklist in one go (Ubuntu or WSL).
# Usage:   bash run_checks.sh
# Results are saved in outputs/wsl_run/ so you can paste them into the report.

cd "$(dirname "$0")" || exit 1
OUT=outputs/wsl_run
mkdir -p "$OUT"
PASS=0
FAIL=0

ok()   { echo "  PASS  $1"; PASS=$((PASS + 1)); }
bad()  { echo "  FAIL  $1"; FAIL=$((FAIL + 1)); }

echo "== 0. Tools =="
for tool in gcc make strace; do
	if ! command -v "$tool" > /dev/null; then
		echo "Missing: $tool"
		echo "Install everything with:  sudo apt update && sudo apt install -y build-essential strace"
		echo "Then run this script again."
		exit 1
	fi
done
{
	echo "date:    $(date)"
	echo "kernel:  $(uname -r)"
	echo "system:  $(grep PRETTY_NAME /etc/os-release 2>/dev/null | cut -d= -f2 | tr -d '\"')"
	echo "gcc:     $(gcc --version | head -1)"
	echo "strace:  $(strace -V 2>&1 | head -1)"
	echo "cpus:    $(nproc)"
} | tee "$OUT/environment.txt"

echo
echo "== 1. Build =="
make clean > /dev/null
make 2>&1 | tee "$OUT/build.txt"
if [ -x dining_naive ] && [ -x dining_solution ]; then ok "make built both programs"; else bad "make did not build both programs"; exit 1; fi
if grep -qi "warning" "$OUT/build.txt"; then bad "build printed warnings"; else ok "build has no warnings"; fi

echo
echo "== 2. Naive version must deadlock (exit code 2) =="
./dining_naive > "$OUT/naive_run.txt" 2>&1
rc=$?
tail -2 "$OUT/naive_run.txt"
if [ "$rc" -eq 2 ]; then ok "dining_naive deadlocked, exit code 2"; else bad "dining_naive exit code was $rc (expected 2)"; fi

echo
echo "== 3. Solution must finish (exit code 0) =="
./dining_solution > "$OUT/solution_run.txt" 2>&1
rc=$?
tail -8 "$OUT/solution_run.txt"
if [ "$rc" -eq 0 ]; then ok "dining_solution finished, exit code 0"; else bad "dining_solution exit code was $rc (expected 0)"; fi
if grep -q "Neighbours eating together: 0 times" "$OUT/solution_run.txt"; then ok "no two neighbours ate together"; else bad "safety check did not report 0"; fi

echo
echo "== 4. Solution, 10 runs in a row =="
codes=""
bad_runs=0
for i in $(seq 10); do
	./dining_solution > /dev/null 2>&1
	rc=$?
	codes="$codes $rc"
	[ "$rc" -ne 0 ] && bad_runs=$((bad_runs + 1))
done
echo "exit codes:$codes" | tee "$OUT/ten_runs.txt"
if [ "$bad_runs" -eq 0 ]; then ok "10 of 10 runs finished"; else bad "$bad_runs of 10 runs failed"; fi

echo
echo "== 5. System calls with strace =="
strace -f -c -o "$OUT/strace_summary_solution.txt" ./dining_solution > /dev/null 2>&1
strace -f -c -o "$OUT/strace_summary_naive.txt" ./dining_naive > /dev/null 2>&1
if [ -s "$OUT/strace_summary_solution.txt" ]; then
	grep -E "syscall|clone3|futex|clock_nanosleep|write|total" "$OUT/strace_summary_solution.txt"
	clones=$(grep -w clone3 "$OUT/strace_summary_solution.txt" | awk '{print $4}')
	if [ "$clones" = "5" ]; then ok "clone3 called 5 times (one per philosopher)"; else bad "clone3 count was '$clones' (expected 5)"; fi
else
	bad "strace produced no output (does your WSL allow ptrace? WSL 2 does)"
fi
strace -f -e trace=clone3,futex -o "$OUT/strace_futex_naive.txt" ./dining_naive > /dev/null 2>&1

echo
echo "== 6. Threads (ps -L) while the naive version is stuck =="
./dining_naive > /dev/null 2>&1 &
sleep 1
ps -L -o pid,lwp,nlwp,comm -C dining_naive | tee "$OUT/ps_threads.txt"
lines=$(( $(grep -c dining_naive "$OUT/ps_threads.txt") ))
wait
if [ "$lines" -eq 6 ]; then ok "6 threads: main plus 5 philosophers"; else bad "saw $lines threads (expected 6)"; fi

echo
echo "== Summary =="
echo "$PASS passed, $FAIL failed" | tee "$OUT/summary.txt"
echo "All results are in $OUT/"
[ "$FAIL" -eq 0 ]
