#!/bin/sh
# macOS / GNU/Linux. Make calls this from the repository root.
set -u
ulimit -c 0 2>/dev/null || :
cd "$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)" || exit 2
target=${1:-help}
case "$target" in
  help)
    cat <<'HELP'
Exercise 7 | Native C17 five-instruction processor
make help check examples all clean
make test-a test-b test test-student
make example-fetch example-decode example-step example-run
examples: supplied components; all: build every entry point and check components
A: PC and control; B: step/run (requires A); student cases: A+B
CC is one host compiler path. CFLAGS defaults to -O0 -g.
HELP
    exit 0 ;;
  check|examples|all|test-a|test-b|test|example-fetch|example-decode|example-step|example-run|test-student|clean) ;;
  *) echo "[ENV] unknown target: $target" >&2; exit 2 ;;
esac
if [ -L build ] || { [ -e build ] && [ ! -d build ]; }; then
    echo "[ENV] build must be a real directory, not a symlink" >&2; exit 2
fi
mkdir -p build || exit 2
if [ "$target" = clean ]; then
    for item in build/run-*; do
        [ ! -L "$item" ] || { echo "[ENV] refusing symlink: $item" >&2; exit 2; }
    done
    for item in build/run-*; do
        [ ! -e "$item" ] || rm -rf -- "$item" || exit 2
    done
    echo "[PASS] clean (student files and build/.gitkeep retained)"
    exit 0
fi
run=$(mktemp -d build/run-XXXXXXXX) || exit 2
echo "LOGDIR=$run"
active='' timer=''
kill_tree()
{
    # Bootstrap only: recurse through descendants of the recorded child.
    for kt_child in $(ps -eo pid=,ppid= | awk -v p="$1" '$2 == p {print $1}'); do
        kill_tree "$kt_child"
    done
    kill -TERM "$1" 2>/dev/null || :
}
stop_timer()
{
    if [ -n "$timer" ]; then kill -TERM "$timer" 2>/dev/null || :; wait "$timer" 2>/dev/null || :; timer=''; fi
}
on_exit()
{
    trap '' HUP INT TERM
    stop_timer
    if [ -n "$active" ]; then
        kill_tree "$active"
        wait "$active" 2>/dev/null || :
    fi
}
trap 'on_exit; exit 7' HUP INT TERM
compile_seconds=${EX07_BUILD_TIMEOUT:-120}
seconds=${EX07_RUN_TIMEOUT:-20}
limit=${EX07_OUTPUT_LIMIT:-1048576}
case "$compile_seconds:$seconds:$limit" in *[!0-9:]*|:*|*::*|*:) echo "[ENV] limits must be positive integers" >&2; exit 2;; esac
if [ "$compile_seconds" -lt 1 ] || [ "$seconds" -lt 1 ] || [ "$limit" -lt 1024 ]; then
    echo "[ENV] invalid limits" >&2; exit 2
fi
if [ -z "${CC:-}" ]; then
    case "$(uname -s)" in Darwin) CC=clang;; *) CC=cc;; esac
fi
cc_path=$(command -v "$CC" 2>/dev/null) || {
    echo "[ENV] CC not found: $CC (no fallback for explicit CC)" >&2; exit 2;
}
[ -x "$cc_path" ] || { echo "[ENV] CC is not executable: $cc_path" >&2; exit 2; }
printf 'CC=%s\nCFLAGS=%s\nLDFLAGS=%s\n' "$cc_path" "${CFLAGS:--O0 -g}" "${LDFLAGS:-}" > "$run/config.txt"
"$cc_path" -std=c17 -Wall -Wextra -Wpedantic tools/guard.c -o "$run/guard" > "$run/bootstrap.stdout" 2> "$run/bootstrap.stderr" &
active=$!
printf 'pid=%s\n' "$active" > "$run/bootstrap.meta"
(
    child_sleep=''
    trap '[ -z "$child_sleep" ] || kill "$child_sleep" 2>/dev/null; wait 2>/dev/null; exit 0' TERM INT HUP
    sleep "$compile_seconds" & child_sleep=$!
    wait "$child_sleep"
    echo timeout > "$run/bootstrap.timeout"
    kill_tree "$active"
) &
timer=$!
wait "$active"; bootstrap_rc=$?; active=''
stop_timer
printf 'raw_exit=%s\n' "$bootstrap_rc" >> "$run/bootstrap.meta"
if [ "$bootstrap_rc" -ne 0 ] || [ -e "$run/bootstrap.timeout" ]; then
    cat "$run/bootstrap.stderr" >&2
    echo "[ENV] cannot build native monitor; check compiler/SDK" >&2; exit 2
fi
guard="$run/guard"
serial=0
invoke()
{
    label=$1; completion=$2; duration=$3; shift 3
    serial=$((serial + 1)); prefix="$run/$(printf '%03d' "$serial")-$label"
    "$guard" run "$duration" "$limit" "$prefix" "$completion" "$@" &
    active=$!; wait "$active"; invoked_rc=$?; active=''
    [ ! -f "$prefix.stdout" ] || cat "$prefix.stdout"
    [ ! -f "$prefix.stderr" ] || cat "$prefix.stderr" >&2
    return "$invoked_rc"
}
invoke compiler-version - "$compile_seconds" "$cc_path" --version > "$run/compiler.txt" 2>&1 || {
    echo "[ENV] compiler --version failed/timed out" >&2; exit 2;
}
invoke compiler-target - "$compile_seconds" "$cc_path" -dumpmachine > "$run/target.txt" 2>&1 || {
    echo "[ENV] compiler target query failed/timed out" >&2; exit 2;
}
# No eval: flags are whitespace-separated tokens; CC remains one exact path.
set -f
build()
{
    build_label=$1; output=$2; shift 2
    invoke "build-$build_label" - "$compile_seconds" "$cc_path" -std=c17 -Wall -Wextra -Wpedantic \
        ${CFLAGS:--O0 -g} -Iinclude -Itests "$@" ${LDFLAGS:-} -o "$output"
    result=$?
    if [ "$result" -ne 0 ]; then echo "[BUILD] $build_label compilation/link failed" >&2; return 4; fi
}
build probe "$run/probe" tools/probe.c
if [ "$?" -ne 0 ]; then echo "[ENV] native C17 probe did not build" >&2; exit 2; fi
invoke check check "$seconds" "$run/probe"
if [ "$?" -ne 0 ]; then echo "[ENV] generated C17 executable did not run correctly" >&2; exit 2; fi
[ "$target" != check ] || exit 0
"$guard" source > "$run/source.stdout" 2> "$run/source.stderr"; result=$?
cat "$run/source.stdout"; cat "$run/source.stderr" >&2
[ "$result" -eq 0 ] || exit 8
sources="src/word.c src/gates.c src/mux.c src/adder.c src/alu.c src/register_support.c src/memory_support.c src/registers.c src/memory.c src/processor_support.c tasks/control_task.c tasks/processor_task.c tests/checks.c tests/parts.c tests/control.c tests/processor.c tests/student_cases.c tests/main.c examples/observe.c"
case "$target" in
  all|examples)
    build parts "$run/parts" src/word.c src/gates.c src/mux.c src/adder.c src/alu.c src/register_support.c src/memory_support.c src/registers.c src/memory.c src/processor_support.c tests/checks.c tests/parts.c examples/parts_demo.c || exit 4
    invoke parts parts "$seconds" "$run/parts" || exit $?
    [ "$target" != examples ] || exit 0;;
esac
build exercise "$run/exercise" $sources || exit 4
[ "$target" != all ] || { echo "[PASS] built all entry points"; exit 0; }
run_group() { invoke "$1" "$1" "$seconds" "$run/exercise" "$1"; }
run_group parts || exit $?
case "$target" in
  example-fetch|example-decode) run_group "$target"; exit $?;;
esac
run_group control; a_rc=$?
echo "SUMMARY A control=$a_rc"
[ "$target" != test-a ] || exit "$a_rc"
if [ "$a_rc" -ne 0 ]; then
    echo "[DEPENDENCY] B skipped: A control=$a_rc; cases=0"
    exit 9
fi
case "$target" in example-step|example-run) run_group "$target"; exit $?;; esac
run_group processor; b_rc=$?
if [ "$b_rc" -eq 0 ]; then
    for k in below align above next; do
        case "$k" in
          below) id=ADDR_BELOW; addr=003ffffc;;
          align) id=ADDR_ALIGN; addr=00400002;;
          *) id=ADDR_ABOVE; addr=00401000;;
        esac
        invoke "E-fetch-$k" "error/10/$id/InstMemory/$addr/00400000" "$seconds"             "$run/exercise" error fetch "$k" || b_rc=$?
    done
fi
echo "SUMMARY B processor=$b_rc"
if [ "$target" = test-b ]; then exit "$b_rc"; fi
if [ "$b_rc" -ne 0 ]; then
    [ "$target" != test-student ] || echo "[DEPENDENCY] student cases skipped: B processor=$b_rc"
    exit 9
fi
if [ "$target" = test-student ]; then run_group student || exit $?; fi
echo "[PASS] $target completed"
exit 0
