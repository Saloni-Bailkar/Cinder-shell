
# Phase 2: Process I/O and Redirection

## Overview

Phase 2 focuses on handling input and output redirection and pipeline execution in Cinder. It introduces file descriptor management, allowing commands to read input from files, write output to files, and communicate with other commands through pipes.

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

Cinder supports pipelines containing up to 16 commands.

### 7. Built-in Commands in Pipelines

Built-in commands can also be executed inside pipelines.

**Examples:**

```bash
echo hello | wc -w
pwd | wc -l
echo Cinder | grep Cinder
```

Built-ins inside pipelines execute in child processes. Therefore, changes made by commands such as `cd` do not affect the parent shell's working directory.

### 8. Redirection Combined with Pipelines

Cinder supports combining input, output, append, and error redirection with pipelines.

**Output redirection:**

```bash
cat names.txt | sort > sorted.txt
```

**Input redirection:**

```bash
sort < names.txt | wc -l
```

**Append output:**

```bash
echo first | cat >> output.txt
```

**Error redirection:**

```bash
ls missing.txt 2> errors.txt | wc -l
```

Redirection is applied after the pipeline file descriptors are connected. This allows explicit file redirection to override the corresponding pipe input or output.

## Implementation Details

Cinder uses the following system calls and functions:

- `open()` to open files with appropriate flags.
- `pipe()` to create communication channels between processes.
- `fork()` to create child processes for pipeline commands.
- `dup()` to save the original standard file descriptors during normal command redirection.
- `dup2()` to connect pipes and redirect stdin, stdout, and stderr.
- `close()` to release unused file descriptors.
- `execvp()` to execute external commands.
- `waitpid()` to wait for child processes and collect their exit statuses.

Original file descriptors are restored after normal command execution to ensure that redirection does not affect subsequent commands or the shell prompt.

For pipelines, each command executes in a separate child process. Pipe descriptors are closed when no longer needed, and the parent waits for all pipeline processes to finish.

Redirection is supported for both built-in and external commands, including commands executed inside pipelines.

## Testing

The following features and combinations were tested:

- Output redirection (`>`).
- Append output (`>>`).
- Error redirection (`2>`).
- Append error (`2>>`).
- Input redirection (`<`).
- Multi-command pipelines.
- Built-in and external commands inside pipelines.
- Input and output redirection combined with pipelines.
- Append and error redirection combined with pipelines.
- Parent shell state isolation when executing built-ins such as `cd` inside pipelines.

## Current Status

**Completed:**

- `>`
- `>>`
- `2>`
- `2>>`
- `<`
- Multi-command pipelines (`|`) supporting up to 16 commands.
- Built-in command support inside pipelines.
- Redirection combined with pipelines.

**Remaining:**

- Background process execution (`&`).
- Improved signal handling and process management.

Phase 2 is currently in progress.
