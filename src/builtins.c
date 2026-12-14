#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "shell.h"

static char *history[HISTORY_MAX];
static int history_count = 0;

void add_history(const char *line) {
    if (history_count < HISTORY_MAX) {
        history[history_count++] = strdup(line);
    } else {
        free(history[0]);
        memmove(history, history + 1, sizeof(char *) * (HISTORY_MAX - 1));
        history[HISTORY_MAX - 1] = strdup(line);
    }
}

void free_history(void) {
    for (int i = 0; i < history_count; i++) free(history[i]);
}

/* UNIQUE FUNCTION 1: Direct /proc/<pid>/status syscall inspector */
static void cmd_syspeek(char *pid_str) {
    if (!pid_str) {
        fprintf(stderr, "Usage: syspeek <pid>\n");
        return;
    }
    char path[128], buf[2048];
    snprintf(path, sizeof(path), "/proc/%s/status", pid_str);
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror("syspeek: open /proc failed");
        return;
    }
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = '\0';
        printf("=== Kernel Process Snapshot (PID %s) ===\n", pid_str);
        char *line = strtok(buf, "\n");
        while (line) {
            if (strncmp(line, "Name:", 5) == 0 ||
                strncmp(line, "State:", 6) == 0 ||
                strncmp(line, "PPid:", 5) == 0 ||
                strncmp(line, "VmRSS:", 6) == 0 ||
                strncmp(line, "Threads:", 8) == 0 ||
                strncmp(line, "voluntary_ctxt_switches:", 24) == 0 ||
                strncmp(line, "nonvoluntary_ctxt_switches:", 27) == 0) {
                printf("  %s\n", line);
            }
            line = strtok(NULL, "\n");
        }
    }
    close(fd);
}

int handle_builtin(Command *cmd) {
    if (!cmd->args[0]) return 1;

    if (strcmp(cmd->args[0], "exit") == 0) {
        free_history();
        exit(0);
    }
    if (strcmp(cmd->args[0], "cd") == 0) {
        const char *target = cmd->args[1] ? cmd->args[1] : getenv("HOME");
        if (chdir(target) != 0) perror("cd");
        return 1;
    }
    if (strcmp(cmd->args[0], "history") == 0) {
        for (int i = 0; i < history_count; i++) {
            printf("%d  %s\n", i + 1, history[i]);
        }
        return 1;
    }
    if (strcmp(cmd->args[0], "syspeek") == 0) {
        cmd_syspeek(cmd->args[1]);
        return 1;
    }
    if (strcmp(cmd->args[0], "timeit") == 0) {
        cmd_timeit(cmd);
        return 1;
    }
    if (strcmp(cmd->args[0], "help") == 0) {
        printf("CS311 Custom Mini-Shell Commands:\n");
        printf("  cd <dir>          Change working directory (chdir syscall)\n");
        printf("  history           Show session command history\n");
        printf("  syspeek <pid>     Inspect live /proc/<pid>/status metrics\n");
        printf("  timeit <cmd...>   Profile wall-clock & kernel/user CPU time\n");
        printf("  exit              Terminate mini-shell\n");
        printf("Supports pipes (|), redirection (<, >, >>), and background jobs (&)\n");
        return 1;
    }
    return 0;
}
