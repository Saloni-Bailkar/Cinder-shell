
# Phase 3 — Reliability and Code Quality

## Overview

Phase 3 focused on improving Cinder's reliability, cleaning up its implementation, and introducing automated testing.

The goal was to make the existing shell features more robust and easier to maintain without changing the overall architecture.

## 1. Code Refactoring

- Extracted redirection handling into a separate module:
  - `src/redirection.c`
  - `include/redirection.h`
- Simplified external command execution in `execution.c`.
- Improved cleanup when redirection operations fail.
- Improved restoration of stdin, stdout, and stderr.
- Removed unnecessary code and unused dependencies.

## 2. Error Handling and Reliability

- Improved pipeline execution error handling.
- Improved handling of invalid pipeline syntax.
- Fixed signal flag handling.
- Preserved the correct exit status of pipeline commands.
- Ensured failed redirection operations do not leave the shell's file descriptors incorrectly configured.

Pipeline exit status follows the last command's status.

Examples:

```bash
false | true
echo $?    # 0

true | false
echo $?    # 1
```

## 3. Automated Testing

Introduced automated tests to verify Cinder's functionality and prevent regressions.

### Unit Tests

Added `tests/test_pipeline.c` to test pipeline parsing.

Coverage includes:

- Valid pipelines.
- Multiple commands in a pipeline.
- Quoted pipe characters.
- Invalid pipeline syntax.
- Empty pipeline segments.

### Integration Tests

Added `tests/test_shell.sh` to test the shell as a whole.

Coverage includes:

- External command execution.
- Built-in commands.
- Exit status handling.
- Environment variable expansion.
- Input and output redirection.
- Error redirection and append mode.
- Pipeline execution.
- Background execution.
- Background pipeline execution.
- Built-in isolation inside pipelines.
- Invalid pipeline syntax.
- Pipeline exit status.
- Shell responsiveness after errors.

### Running Tests

Run the complete test suite using:

```bash
make test
```

## 4. Build System Improvements

Updated the Makefile to support:

- Separate compilation of source files.
- Pipeline unit test compilation.
- Automated test execution.
- Cleaning generated build artifacts.

Added `.gitignore` to exclude generated files:

- Object files (`*.o`)
- Cinder executable
- Pipeline test executable

## 5. Memory and Resource Checks

Used Valgrind to inspect memory management and file descriptor usage.

Checks performed:

- Memory leak detection.
- Invalid memory access detection.
- File descriptor tracking.
- Error-path testing.
- Repeated execution under stress.

### Stress Testing

Executed 100 iterations of:

- Output redirection.
- Append redirection.
- Pipeline execution.

Results:

- Parent process: zero bytes in use at exit.
- No definitely or indirectly lost memory blocks.
- No additional file descriptors left open by the parent.
- No invalid memory operations reported.

Some pipeline child processes reported memory as still reachable at exit. No definitely lost memory was reported.

## 6. Known Limitations

The following improvements are deferred to future phases:

- Background process notifications can interrupt the interactive input line.
- More robust handling of interrupted input through `getline()`.
- Complete job control with process groups and terminal management.
- More advanced shell syntax and command chaining.
- Arbitrary ordering and combinations of redirection operators.

## Phase 3 Outcome

Phase 3 improved Cinder's code organization, error handling, memory/resource management, and test coverage.

The shell now has automated unit and integration tests and has undergone Valgrind and stress testing.

**Status: Completed**
