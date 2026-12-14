# CS311 Operating Systems Project: A Custom "Mini-Shell" (CLI)
**Team Members:** Sharjeel Ellahi Chaudhry, Sara Faysal (Group #8)

## Build & Run
    make
    ./mini_shell

## Supported Features & System Calls
- **Process Creation & Execution:** fork(), execvp(), waitpid()
- **Built-in Commands:** cd (chdir()), history, help, exit
- **Multi-Stage Pipelines:** pipe(), dup2(), close()
- **I/O Redirection:** <, >, >> via open() and dup2()
- **Background Jobs & Signal Handling:** sigaction() (SIGINT, SIGCHLD zombie reaping)
- **Unique Functions:**
  - syspeek <pid>: Reads /proc/<pid>/status via open()/read() to inspect kernel state, RSS memory, and context switches.
  - timeit <cmd>: Profiles wall-clock latency (clock_gettime) and user/kernel CPU time (getrusage).
