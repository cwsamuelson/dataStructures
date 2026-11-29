#!/usr/bin/env bash

# Run the test binary many times in parallel and summarise the results.
# Usage: vet.bash [runs] [binary]
# Exits non-zero if any run failed; output of failed runs is kept for review.

runs=${1:-100}
binary=${2:-./build/Release/test/mypkg-test}

logs=$(mktemp -d)
trap 'rm -rf "$logs"' EXIT

pids=()
for i in $(seq "$runs"); do
  (
    "$binary" >"$logs/$i.log" 2>&1
    echo $? >"$logs/$i.status"
  ) &
  pids+=($!)
done

wait "${pids[@]}"

failed=()
for i in $(seq "$runs"); do
  status=$(cat "$logs/$i.status" 2>/dev/null || echo "missing")
  [[ $status == 0 ]] || failed+=("$i:$status")
done

passed=$((runs - ${#failed[@]}))
echo "passed: $passed/$runs"

if ((${#failed[@]} > 0)); then
  echo "failed (run:exit-code): ${failed[*]}"
  echo "(139 = segfault, 134 = abort)"

  # Show the output of the first failure only, to keep the log short.
  first=${failed[0]%%:*}
  echo "--- output of run $first ---"
  tail -n 40 "$logs/$first.log"
  exit 1
fi
