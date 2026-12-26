# NetworkProject (myftp & myftpserve)

A concurrent FTP client and multi-process server implemented in C using raw POSIX TCP sockets. Designed for reliable file transfers, strict 1-request/1-reply protocol synchronization, and resilient handling of partial writes, malformed inputs, and early disconnects.

## Features

- **Multi-Process Concurrency:** The server forks a dedicated child process for each incoming client connection and reaps exited children using non-blocking `waitpid(-1, NULL, WNOHANG)` loops to prevent zombies.
- **Dual-Socket Architecture:** Separates the persistent control connection from ephemeral data connections (bound to port `0` and resolved via `getsockname()` and `ntohs()`).
- **Reliable Stream I/O:** Custom `write_all()` loops handle partial TCP writes, while `read_line()` enforces newline-delimited framing with overflow draining and distinct EOF/error handling.
- **Safe File Operations:** Uses `lstat()` and `S_ISREG()` to reject directories and symbolic links, and `O_WRONLY | O_CREAT | O_EXCL` to prevent accidental file overwrites.
- **Process Redirection & Paging:** Uses `fork()`, `pipe()`, `dup2()`, and `execlp()` to stream `ls -l` output and remote files directly into `more -20`.
- **Signal Resilience:** Ignores `SIGPIPE` globally (`SIG_IGN`) and guards blocking syscalls against `EINTR` so broken pipes or early pager exits never crash the client or server.

## Project Structure

- `myftp.c` - Interactive CLI client implementation
- `myftpserve.c` - Concurrent forking FTP server implementation
- `myftp.h` - Shared constants, headers, and I/O helpers (`read_line`, `write_all`, `print_error`)
- `Makefile` - Build targets for compiling and cleaning executables

## Build

Compile both executables:

```bash
make
```

Remove compiled binaries:

```bash
make clean
```

## Usage

Start the server (optional `-d` flag enables debug logging):

```bash
./myftpserve [-d]
```

Connect the client to the server:

```bash
./myftp [-d] <port> <hostname | IP address>
```

Example:

```bash
./myftp 21212 localhost
```

## Client Commands

| Command | Description |
| :--- | :--- |
| `cd <path>` | Change the client's local working directory |
| `ls` | List the client's local directory (`ls -l \| more -20`) |
| `rcd <path>` | Change the server session's working directory |
| `rls` | List the server's current working directory, paged through `more -20` |
| `get <path>` | Download a regular file from the server into the current local directory |
| `put <path>` | Upload a regular file from the client to the server's current directory |
| `show <path>` | Stream a remote regular file and view it with `more -20` |
| `exit` | Send quit command (`Q`), wait for acknowledgement, and close the session |

## Wire Protocol

All control commands and replies are newline-terminated (`\n`). Every request receives a single reply: `A` (acknowledgement, optionally followed by a port number) or `E<message>` (error).

- `D` - Open an ephemeral data port; server replies `A<port>`
- `C<path>` - Change remote directory; server replies `A` or `E<message>`
- `L` - Stream `ls -l` over the active data connection; server replies `A` or `E<message>`
- `G<path>` - Stream requested file over the active data connection; server replies `A` or `E<message>`
- `P<path>` - Receive uploaded file over the active data connection; server replies `A` or `E<message>`
- `Q` - Terminate the client session; server replies `A` and exits the child process
