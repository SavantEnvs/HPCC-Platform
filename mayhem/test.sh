#!/usr/bin/env bash
# mayhem/test.sh — runs the jlib known-answer self-test built by build.sh (mayhem/selftest/), which
# checks parsed values, round-trips and decoded output, and reports the counts as CTRF.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

EXPECTED=14
bin="$SRC/mayhem/out/jlib_selftest"
if [ ! -x "$bin" ]; then
  echo "test.sh: $bin missing — run mayhem/build.sh first" >&2
  emit_ctrf "jlib-selftest" 0 "$EXPECTED"
  exit 1
fi
log=$(mktemp)
"$bin" >"$log" 2>&1
rc=$?
cat "$log"
passed=$(grep -c '^PASS ' "$log")
failed=$(grep -c '^FAIL ' "$log")
rm -f "$log"
# Checks that never reported (the binary died or did nothing) count as failures, as does a non-zero exit.
missing=$(( EXPECTED - passed - failed ))
[ "$missing" -gt 0 ] && failed=$(( failed + missing ))
[ "$rc" -ne 0 ] && [ "$failed" -eq 0 ] && failed=1
emit_ctrf "jlib-selftest" "$passed" "$failed"
