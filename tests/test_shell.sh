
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

echo "All Cinder shell tests passed!"
