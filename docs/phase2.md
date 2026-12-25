
# Phase 2: Process I/O and Redirection

## Overview

Phase 2 focuses on handling input and output redirection in Cinder. It introduces file descriptor management to control where commands read input and send their output.

## Implemented Features

### 1. Output Redirection (`>`)

Redirects standard output (stdout) to a file.

```bash
echo hello > output.txt
```

Creates the file if it does not exist and truncates it if it already exists.

### 2. Append Output (`>>`)

Appends standard output to a file without removing its existing contents.

```bash
echo world >> output.txt
```

Uses `O_APPEND` to write at the end of the file.

### 3. Error Redirection (`2>`)

Redirects standard error (stderr) to a file.

```bash
ls missing.txt 2> errors.txt
```

Creates the file if necessary and truncates existing contents.

### 4. Append Error (`2>>`)

Appends error messages to a file without truncating it.

```bash
ls missing.txt 2>> errors.txt
```

### 5. Input Redirection (`<`)

Redirects standard input (stdin) from a file.

```bash
sort < names.txt
```

### 6. Pipes and Pipeline Execution (`|`)

Pipes allow multiple commands to communicate with each other by passing the standard output of one command as the standard input of the next.

**Examples:**

```bash
ls | sort
cat README.md | grep cinder | wc -l
ls | sort | head -n 3
```

The command reads input from the specified file instead of the terminal.

## Implementation Details

Cinder uses the following system calls:

- `open()` to open files with appropriate flags.
- `dup()` to save the original standard file descriptors.
- `dup2()` to redirect stdin, stdout and stderr.
- `close()` to release file descriptors.

Original file descriptors are restored after command execution to ensure that redirection does not affect subsequent commands or the shell prompt.

Redirection is supported for both built-in and external commands.

## Testing

All implemented redirection operators were tested with built-in and external commands where applicable, including combinations of stdout and stderr redirection. Input redirection and descriptor restoration were also verified.

## Current Status

**Completed:**
- `>`
- `>>`
- `2>`
- `2>>`
- `<`
- Multi-command pipelines (`|`) for external commands (up to 16 commands).
- Built-in command support inside pipelines.


**Remaining:**
- Redirection combined with pipelines.
- Background process execution (`&`)
- Improved signal handling and process management

Phase 2 is currently in progress.
