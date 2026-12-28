
#!/bin/bash

set -eu

CINDER=${1:-./cinder}

case "$CINDER" in
    /*) ;;
    *) CINDER="$(pwd)/$CINDER" ;;
esac

TEMP_DIR=$(mktemp -d)
trap 'rm -rf "$TEMP_DIR"' EXIT

run_shell()
{
    (
        cd "$TEMP_DIR"
        printf '%s\n' "$@" | "$CINDER"
    )
}

assert_contains()
{
    output="$1"
    expected="$2"

    if ! printf '%s\n' "$output" | grep -qF "$expected"; then
        echo "FAIL: Expected output to contain: $expected"
        echo "Actual output:"
        printf '%s\n' "$output"
        exit 1
    fi

    echo "PASS: $expected"
}

echo "Running Cinder shell tests..."

# Test 1: Built-in echo
output=$(run_shell 'echo hello' 'exit')
assert_contains "$output" "hello"

# Test 2: External command
output=$(run_shell 'pwd' 'exit')
assert_contains "$output" "$TEMP_DIR"

# Test 3: Exit status
output=$(run_shell 'false' 'echo $?' 'exit')
assert_contains "$output" "1"

# Test 4: Output redirection
output=$(run_shell 'echo first > output.txt' 'cat output.txt' 'exit')
assert_contains "$output" "first"

# Test 5: Append redirection
output=$(run_shell 'echo first > output.txt' 'echo second >> output.txt' 'cat output.txt' 'exit')
assert_contains "$output" "first"
assert_contains "$output" "second"

# Test 6: Input redirection
output=$(run_shell 'echo banana > names.txt' 'cat < names.txt' 'exit')
assert_contains "$output" "banana"

# Test 7: Pipeline
output=$(run_shell 'echo hello | wc -l' 'exit')
assert_contains "$output" "1"


# Test 8: Quoted arguments
output=$(run_shell 'echo "hello | world"' 'exit')
assert_contains "$output" "hello | world"

# Test 9: Environment variable expansion
output=$(run_shell 'export CINDER_TEST=working' 'echo $CINDER_TEST' 'exit')
assert_contains "$output" "working"

# Test 10: Error redirection
output=$(run_shell 'ls nonexistent_file 2> errors.txt' 'cat errors.txt' 'exit')
assert_contains "$output" "nonexistent_file"

# Test 11: Background execution
output=$(run_shell 'sleep 1 &' 'exit')
assert_contains "$output" "Started background process"



# Test 12: Error append redirection
output=$(run_shell 'ls missing_one 2> errors.txt' 'ls missing_two 2>> errors.txt' 'cat errors.txt' 'exit')
assert_contains "$output" "missing_one"
assert_contains "$output" "missing_two"

# Test 13: Failed input redirection
output=$(run_shell 'cat < missing_file' 'echo shell_still_works' 'exit')
assert_contains "$output" "shell_still_works"

# Test 14: Invalid pipeline syntax
output=$(run_shell 'echo hello || wc -l' 'echo $?' 'exit')
assert_contains "$output" "2"

# Test 15: Builtin isolation inside pipeline
output=$(run_shell 'cd / | cat' 'pwd' 'exit')
assert_contains "$output" "$TEMP_DIR"

# Test 16: Background pipeline does not block the shell
start=$SECONDS

output=$(run_shell \
    'sleep 3 | cat > /dev/null &' \
    'echo background_pipeline_works' \
    'exit')

elapsed=$((SECONDS - start))

assert_contains "$output" "background_pipeline_works"

if [ "$elapsed" -ge 3 ]; then
    echo "FAIL: Background pipeline blocked the shell"
    exit 1
fi

echo "PASS: Background pipeline executed without blocking"

# Test 17: Pipeline exit status - last command succeeds
output=$(run_shell 'false | true' 'echo $?' 'exit')
assert_contains "$output" "0"

# Test 18: Pipeline exit status - last command fails
output=$(run_shell 'true | false' 'echo $?' 'exit')
assert_contains "$output" "1"


echo "All Cinder shell tests passed!"
