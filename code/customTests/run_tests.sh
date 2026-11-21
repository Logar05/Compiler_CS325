#!/bin/bash
# [AI-generated: Claude] Runs all custom tests. Run from anywhere:
#   ./customTests/run_tests.sh            (all groups)
#   ./customTests/run_tests.sh stmts ast  (selected groups)
# Groups:
#   expr     - single expressions through a test-only harness (parser only)
#   programs - externs/params: AST "Function Prototype"/"Parameter" lines + exit code
#   stmts    - statements/blocks: exit code and error location
#   ast      - full AST printout compared to golden files
#   arrays   - run_*.c: compile + link with run_*.cpp driver, compare stdout;
#              err_*.c: exit code 2 and location of the (first) error
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CODE="$DIR/.."
MCCOMP="$CODE/mccomp"
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
GROUPS_TO_RUN=${*:-expr programs stmts ast arrays}
total_fail=0

report() { # group pass fail
  printf '%-9s pass=%-3s fail=%s\n' "$1" "$2" "$3"
  total_fail=$((total_fail + $3))
}

# run mccomp in a temp dir (output.ll must not land in the repo)
run_mccomp() { (cd "$TMP" && "$MCCOMP" "$1" >"$TMP/out" 2>"$TMP/err"); }

run_expr() {
  python3 "$DIR/tools/make_expr_harness.py" "$CODE/mccomp.cpp" "$TMP/harness.cpp" || return
  clang++ -std=c++17 -O0 "$TMP/harness.cpp" $(llvm-config --cppflags --ldflags --system-libs --libs all) \
    -Wno-unused-function -fno-exceptions -fno-rtti -o "$TMP/harness" 2>"$TMP/build.log" \
    || { echo "expr: harness build failed"; cat "$TMP/build.log"; total_fail=$((total_fail+1)); return; }
  local pass=0 fail=0
  for f in "$DIR"/expr/*.expr; do
    n=$(basename "$f" .expr)
    out=$("$TMP/harness" "$f" 2>"$TMP/err"); rc=$?
    if [ $rc -eq 2 ]; then got="EXIT 2: $(tail -1 "$TMP/err")"
    else got="$out"; [ $rc -ne 0 ] && got="$got [rc=$rc]"; fi
    if [ "$got" == "$(cat "$DIR/expr/$n.expected")" ]; then pass=$((pass+1))
    else fail=$((fail+1)); printf '  FAIL %-22s got: %s\n' "$n" "$got"; fi
  done
  report expr $pass $fail
}

run_programs() {
  local pass=0 fail=0
  for f in "$DIR"/programs/*.c; do
    n=$(basename "$f" .c)
    run_mccomp "$f"; rc=$?
    got=$(sed -nE 's/^ *(Function Prototype: .*|Parameter: .*)$/\1/p' "$TMP/out")
    [ -n "$got" ] && got="$got"$'\n'
    got="${got}EXIT $rc"
    [ $rc -ne 0 ] && got="$got"$'\n'"$(grep Error "$TMP/err" | tail -1)"
    if [ "$got" == "$(cat "$DIR/programs/$n.expected")" ]; then pass=$((pass+1))
    else fail=$((fail+1)); printf '  FAIL %s\n%s\n' "$n" "$got"; fi
  done
  report programs $pass $fail
}

run_stmts() {
  local pass=0 fail=0
  for f in "$DIR"/stmts/*.c; do
    n=$(basename "$f" .c)
    run_mccomp "$f"; rc=$?
    got="EXIT $rc"
    if [ $rc -ne 0 ]; then
      loc=$(grep -oE '^[0-9]+:[0-9]+ Error' "$TMP/err" | tail -1 | cut -d' ' -f1)
      got="$got @$loc"
    fi
    exp=$(cat "$DIR/stmts/$n.expected")
    if [ "$got" == "$exp" ]; then pass=$((pass+1))
    else fail=$((fail+1)); printf '  FAIL %-22s expected: %-14s got: %-14s %s\n' "$n" "$exp" "$got" "$(grep Error "$TMP/err" | tail -1)"; fi
  done
  report stmts $pass $fail
}

run_ast() {
  local pass=0 fail=0
  for s in "$DIR"/ast/*.src; do
    n=$(basename "$s" .src)
    src="$(cd "$DIR/ast" && realpath "$(cat "$s")")"
    run_mccomp "$src"; rc=$?
    sed '/FINAL IR (begin)/,$d' "$TMP/out" > "$TMP/ast"
    if [ $rc -eq 0 ] && diff -q "$TMP/ast" "$DIR/ast/$n.expected" >/dev/null; then pass=$((pass+1))
    else fail=$((fail+1)); echo "  FAIL $n (exit=$rc)"; diff "$DIR/ast/$n.expected" "$TMP/ast" | head -10; fi
  done
  report ast $pass $fail
}

run_arrays() {
  local pass=0 fail=0
  for f in "$DIR"/arrays/run_*.c; do
    n=$(basename "$f" .c)
    rm -f "$TMP/output.ll" "$TMP/$n"
    run_mccomp "$f"; rc=$?
    if [ $rc -ne 0 ]; then
      fail=$((fail+1)); printf '  FAIL %-22s mccomp exit %s: %s\n' "$n" "$rc" "$(grep -i error "$TMP/err" | tail -1)"; continue
    fi
    if ! clang++ "$DIR/arrays/$n.cpp" "$TMP/output.ll" -o "$TMP/$n" 2>"$TMP/link"; then
      fail=$((fail+1)); printf '  FAIL %-22s link failed: %s\n' "$n" "$(grep error "$TMP/link" | head -1)"; continue
    fi
    got=$("$TMP/$n")
    if [ "$got" == "$(cat "$DIR/arrays/$n.expected")" ]; then pass=$((pass+1))
    else fail=$((fail+1)); printf '  FAIL %s\n   got: %s\n   exp: %s\n' "$n" "$got" "$(cat "$DIR/arrays/$n.expected")"; fi
  done
  for f in "$DIR"/arrays/err_*.c; do
    n=$(basename "$f" .c)
    run_mccomp "$f"; rc=$?
    loc=$(grep -oE '^[0-9]+:[0-9]+ ' "$TMP/err" | tail -1 | tr -d ' ')
    got="EXIT $rc"; [ $rc -ne 0 ] && got="$got @$loc"
    exp=$(cat "$DIR/arrays/$n.expected")
    if [ "$got" == "$exp" ]; then pass=$((pass+1))
    else fail=$((fail+1)); printf '  FAIL %-22s expected: %-14s got: %-14s %s\n' "$n" "$exp" "$got" "$(grep -i error "$TMP/err" | tail -1)"; fi
  done
  report arrays $pass $fail
}

for g in $GROUPS_TO_RUN; do
  case $g in
    expr) run_expr ;; programs) run_programs ;; stmts) run_stmts ;; ast) run_ast ;; arrays) run_arrays ;;
    *) echo "unknown group: $g"; exit 1 ;;
  esac
done
[ $total_fail -eq 0 ] && echo "ALL CUSTOM TESTS PASSED" || { echo "$total_fail FAILED"; exit 1; }
