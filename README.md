# Cinder Shell

A custom Unix-like command-line shell written in C for Linux.

Cinder Shell is a systems programming project focused on building a shell from scratch and understanding how command execution, process management, parsing, and other shell features work.


## Features

### 1. Interactive Shell
- Interactive command prompt (`cinder>`).
- Read and execute commands continuously.
- Handle empty input.
- Exit the shell using `exit` or Ctrl+D.

### 2. External Command Execution
- Execute external Linux commands.
- Process creation using `fork()`.
- Program execution using `execvp()`.
- Child process management using `waitpid()`.

### 3. Built-in Commands

| Command | Description |
|---|---|
| `cd` | Change the current working directory. |
| `pwd` | Display the current working directory. |
| `echo` | Display text and expanded variables. |
| `clear` | Clear the terminal screen. |
| `history` | Display previously entered commands. |
| `export` | Set environment variables in the current shell session. |
| `unset` | Remove environment variables. |
| `help` | Display available commands. |
| `exit` | Exit Cinder Shell. |

Additional directory navigation support:
- `cd` navigates to the home directory.
- `cd ~` and `cd ~/path` support tilde expansion.
- `cd -` returns to the previous directory.
- `PWD` and `OLDPWD` are maintained.

### 4. Command Parsing
- Single-quoted and double-quoted strings.
- Mixed quoting.
- Escape character handling.
- Empty quoted arguments.
- Environment variable expansion using `$VAR`.
- Last command status expansion using `$?`.
- Handling of unmatched quotes and invalid command syntax.

### 5. Environment Variables
- Expand environment variables in commands.
- Set variables using `export NAME=value`.
- Remove variables using `unset NAME`.
- Single quotes prevent variable expansion.

### 6. Command Status
- Maintain the exit status of the last executed command.
- Support `$?` to access the previous command's status.
- Handle command execution failures and parser errors.

### 7. Signal Handling
- Ctrl+C at an empty prompt displays a fresh prompt.
- Ctrl+C while entering a command discards the unfinished input.
- Ctrl+C during an external command terminates the child process without terminating Cinder.
- Ctrl+D exits the shell.

## Technology Stack

- **Language:** C (C11)
- **Operating System:** Linux
- **Compiler:** GCC
- **Build System:** GNU Make
- **Version Control:** Git


## Getting Started

Clone the repository:

```bash
git clone https://github.com/saloniamc/Cinder-shell.git
```

Navigate to the project directory:

```bash
cd Cinder-shell
```

Build the project:

```bash
make
```

Run Cinder Shell:

```bash
./cinder
```

## Example Usage

```text
cinder> pwd
/home/user

cinder> echo Hello from Cinder
Hello from Cinder

cinder> export NAME=Cinder

cinder> echo Hello $NAME
Hello Cinder

cinder> cd /tmp

cinder> pwd
/tmp

cinder> cd -

cinder> history

cinder> exit
```


## Build Commands

Build:

```bash
make
```

Clean build files:

```bash
make clean
```


Run

```bash
./cinder
```




## Project Status

Under active development. Features will be implemented incrementally, with testing and documentation added along the way.
