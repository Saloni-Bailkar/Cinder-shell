
# Phase 1: Basic Shell

## Overview

Phase 1 focused on building the basic functionality of Cinder Shell, an interactive Unix-like command-line shell written in C.

The objective was to understand how a shell reads commands, parses input, executes programs, manages processes and handles user interaction.

## 1. Shell Execution Flow

Cinder follows a continuous execution loop:

1. Display the shell prompt.
2. Read user input.
3. Parse the input into command arguments.
4. Check whether the command is a built-in.
5. Execute the built-in or create a child process for an external command.
6. Collect the command's exit status.
7. Repeat until the user exits the shell.

## 2. External Command Execution

External commands are executed using three important system calls:

- `fork()` creates a child process.
- `execvp()` replaces the child process with the requested program.
- `waitpid()` allows the parent shell to wait for the child process to finish.

The parent process maintains the shell, while the child process executes the external command.

## 3. Built-in Commands

Some commands must be implemented inside the shell itself.

For example, `cd` changes the current working directory. If it were executed in a child process, only that child would change its directory, leaving Cinder unaffected.

The implemented built-in commands are:

- `cd`
- `pwd`
- `echo`
- `clear`
- `history`
- `export`
- `unset`
- `help`
- `exit`

Directory navigation also supports `cd -`, home directory navigation and tilde expansion.

## 4. Command Parsing

The parser converts the input command into arguments that can be passed to the execution functions.

The parser supports:

- Splitting commands into arguments.
- Single and double quotes.
- Mixed quoting.
- Escape character handling.
- Empty quoted arguments.
- Environment variable expansion.
- Last command status expansion using `$?`.
- Detection of unmatched quotes and invalid syntax.

## 5. Environment Variables

Cinder supports environment variable operations.

Important functions used:

- `getenv()` retrieves an environment variable.
- `setenv()` creates or updates an environment variable.
- `unsetenv()` removes an environment variable.

The shell supports commands such as:

```bash
export NAME=Cinder
echo $NAME
unset NAME
```

Single-quoted text prevents environment variable expansion.

Currently, environment variable changes are maintained within the running Cinder session. Persistence across separate sessions is planned for Phase 2.

## 6. Command History

Cinder maintains a history of previously entered commands.

The `history` built-in displays the stored commands.

History navigation using the up and down arrow keys is planned for a later phase.

## 7. Exit Status

Cinder maintains the exit status of the last executed command.

The special parameter `$?` expands to that status.

Examples:

```bash
true
echo $?

false
echo $?
```

The shell also handles different command and parser error conditions using appropriate status values.

## 8. Signal Handling

Signal handling allows Cinder to respond properly to keyboard interrupts.

### Ctrl+C (SIGINT)

Cinder handles Ctrl+C in three situations:

- At an empty prompt, it displays a fresh prompt.
- While entering a command, it discards the unfinished input.
- While an external command is running, it terminates the child process without terminating Cinder.

Important concepts used:

- `sigaction()` registers the signal handler.
- `SIGINT` represents the interrupt signal.
- `SIG_DFL` restores the default signal behavior in the child process.
- `sig_atomic_t` is used for a signal-safe flag.
- `EINTR` indicates that a system call was interrupted by a signal.

### Ctrl+D (EOF)

Ctrl+D signals the end of input. Cinder handles this condition and exits the shell.

## 9. Error Handling and Memory Management

Phase 1 also introduced basic error handling and dynamic memory management.

Some important concepts used:

- Checking return values of system calls.
- Handling failed memory allocations.
- Using `malloc()`, `realloc()` and `free()`.
- Handling invalid commands and parser errors.
- Managing child process exit statuses.

## 10. Current Limitations

The following features are not implemented yet:

- Input and output redirection.
- Append redirection.
- Pipes.
- Background process execution.
- Command history navigation.
- Persistent environment variables across shell sessions.
- More advanced Bash-like parsing.

These features are part of Phase 2.

## Phase 1 Status

**Completed**

The basic interactive shell functionality has been implemented and tested.
