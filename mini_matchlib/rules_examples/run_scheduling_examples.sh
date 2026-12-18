#!/bin/sh
# Run from any directory after sourcing setenvs.sh at the kit root.
set -eu
cd "$(dirname "$0")"
case "${1:-}" in
  "") trace=no ;;
  --trace) trace=yes ;;
  *) echo "Usage: $0 [--trace]" >&2; exit 2 ;;
esac
count=0
for d in rules_[0-9][0-9][0-9]_*; do
  [ -d "$d" ] || continue
  for mode in default policy_s; do
    printf '\n=== %s  %s ===\n' "$d" "$mode"
    (
      cd "$d"
      if [ "$mode" = default ]; then sh build.sh; else sh build.sh -D__SYNTHESIS__; fi
      if [ "$trace" = yes ]; then ./sim_sc "trace_$mode"; else ./sim_sc; fi
    )
    count=$((count + 1))
  done
done
if [ "$count" -eq 0 ]; then
  echo "No scheduling examples found beside the runner." >&2
  exit 1
fi
printf '\nAll %s scheduling simulations passed.\n' "$count"
