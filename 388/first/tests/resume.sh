#!/usr/bin/env bash
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
job_env=(K=44 X1_SMALL=500000000000 SIEVE_CHUNK=5000000000 ELL_CHUNK=100000000 THREADS=4)

fresh_copy() {
    rm -rf "${work:?}/$1"
    cp -r "$root/job" "$work/$1"
    rm -rf "$work/$1/out" "$work/$1/search"
}

echo "== job/run.sh with k = 44, x1 = 5e11: uninterrupted run vs run killed mid-search (after 20 chunk files) and resumed"
fresh_copy job_straight
(cd "$work/job_straight" && env "${job_env[@]}" nice -n 19 taskset -c "$cores" bash run.sh > straight.log 2>&1)
echo "  uninterrupted: $(tail -n 2 "$work/job_straight/out/run.log" | head -n 1)"

fresh_copy job_killed
(cd "$work/job_killed" && env "${job_env[@]}" setsid nohup bash -c 'echo $$ > pid; exec nice -n 19 taskset -c "$0" bash run.sh' "$cores" < /dev/null > first.log 2>&1 &)
for _ in $(seq 600); do
    [ -d "$work/job_killed/out/run/chunks" ] && [ "$(ls "$work/job_killed/out/run/chunks" | wc -l)" -ge 20 ] && break
    sleep 0.1
done
group="$(cat "$work/job_killed/pid")"
kill -- "-$group"
for _ in $(seq 100); do
    kill -0 -- "-$group" 2> /dev/null || break
    sleep 0.1
done
still_running=0
kill -0 -- "-$group" 2> /dev/null && still_running=1
finished_before=0
grep -q "search finished" "$work/job_killed/out/run.log" && finished_before=1
done_before=$(ls "$work/job_killed/out/run/chunks" | wc -l)
echo "  killed process group $group with $done_before of 196 chunk files written (still running: $still_running, search had finished: $finished_before)"
(cd "$work/job_killed" && env "${job_env[@]}" nice -n 19 taskset -c "$cores" bash run.sh > second.log 2>&1)
echo "  resumed: $(grep 'chunks total' "$work/job_killed/out/search.log" | tail -n 1)"
echo "  resumed: $(tail -n 2 "$work/job_killed/out/run.log" | head -n 1)"
same=0
diff <(grep -v cpu_seconds "$work/job_straight/out/summary.txt") <(grep -v cpu_seconds "$work/job_killed/out/summary.txt") > /dev/null && same=1
resumed_pending="$(grep 'chunks total' "$work/job_killed/out/search.log" | tail -n 1 | sed 's/.*pending=\([0-9]*\).*/\1/')"
valid=0
[ "$still_running" = 0 ] && [ "$finished_before" = 0 ] && [ "$resumed_pending" -gt 0 ] && [ "$resumed_pending" -lt 196 ] && valid=1
verdict "the kill happened mid-run and the restart resumed only the missing chunks" "$valid"
verdict "killed-and-resumed job gives the same summary as the uninterrupted job" "$same"
