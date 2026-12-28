
# Phase 2: Process I/O and Redirection

## Overview

Phase 2 focuses on handling input and output redirection, pipeline execution, and background process management in Cinder. It introduces file descriptor management, allowing commands to read input from files, write output to files, communicate with other commands through pipes, and execute without blocking the shell.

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

For foreground pipelines, the exit status is determined by the exit status of the last command in the pipeline. Cinder does not currently implement `pipefail`.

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

### 9. Background Process Execution (`&`)

Cinder supports running commands in the background using `&`.

A background command allows the shell to return to the prompt without waiting for the command to finish.

**Examples:**

```bash
sleep 10 &
echo hello
```

Cinder starts the background process, displays its process ID (PID), and immediately accepts another command.

Background execution is supported for:
- External commands.
- Built-in commands.
- Pipelines.

Background built-ins execute in child processes so that changes to the child's state, such as changing the working directory with `cd`, do not affect the parent shell.

**Background pipeline example:**

```bash
sleep 5 | cat &
```

All commands in the pipeline execute in separate child processes. The parent shell returns to the prompt without waiting for them.

Cinder displays the PIDs of the background pipeline processes.

### 10. Background Process Monitoring and Reaping

Cinder uses the `SIGCHLD` signal to detect changes in child process states.

A minimal signal handler sets a flag when a child process changes state. The main shell loop checks this flag and calls:

```c
waitpid(-1, &status, WNOHANG);
```

The `WNOHANG` option allows Cinder to check for completed child processes without blocking.

Cinder repeatedly calls `waitpid()` to reap all available completed children and displays a completion notification for each reaped process.

This prevents terminated background processes from remaining as zombies.

## Implementation Details

Cinder uses the following system calls and functions:

- `open()` to open files with appropriate flags.
- `pipe()` to create communication channels between processes.
- `fork()` to create child processes for command execution.
- `dup()` to save the original standard file descriptors during normal command redirection.
- `dup2()` to connect pipes and redirect stdin, stdout, and stderr.
- `close()` to release unused file descriptors.
- `execvp()` to execute external commands.
- `waitpid()` to wait for foreground processes and reap completed background processes.
- `sigaction()` to configure signal handling.
- `SIGCHLD` to detect child process state changes.

Original file descriptors are restored after normal command execution to ensure that redirection does not affect subsequent commands or the shell prompt.

For pipelines, each command executes in a separate child process. Pipe descriptors are closed when no longer needed.

For foreground pipelines, the parent waits for all pipeline processes to finish. For background pipelines, the parent returns immediately after creating the child processes.

Background child processes are monitored using `SIGCHLD` and reaped using non-blocking `waitpid()` calls.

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
- Background execution of external commands.
- Background execution of built-in commands.
- Background execution of pipelines.
- Execution of multiple background processes.
- Background process completion notifications.
- Non-blocking child process reaping.
- Redirection combined with background execution.
- Parent shell state isolation when executing background built-ins such as `cd`.
- Foreground pipeline exit status handling.


## Phase 2 Outcome

Phase 2 successfully introduced process I/O management, redirection, pipeline execution, and basic background process execution in Cinder.

The shell now supports:

- Input, output, append, and error redirection.
- Multi-command pipelines supporting up to 16 commands.
- Built-in and external commands inside pipelines.
- Redirection combined with pipelines.
- Background execution of external commands, built-ins, and pipelines.
- Background process monitoring using `SIGCHLD`.
- Non-blocking child process reaping using `waitpid()`.
- Foreground pipeline exit status handling.

The implementation provides the foundation for more advanced process management and job control in subsequent phases.

**Status: Completed**
