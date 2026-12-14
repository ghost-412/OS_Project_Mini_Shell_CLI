#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/resource.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>
#include "shell.h"

/* UNIQUE FUNCTION 2: Execution & Kernel Resource Profiler */
void cmd_timeit(Command *cmd) {
    if (!cmd->args[1]) {
        fprintf(stderr, "Usage: timeit <command> [args...]\n");
        return;
    }
    struct timespec start, end;
    struct rusage ru_before, ru_after;

    getrusage(RUSAGE_CHILDREN, &ru_before);
    clock_gettime(CLOCK_MONOTONIC, &start);

    pid_t pid = fork();
    if (pid == 0) {
        signal(SIGINT, SIG_DFL);
        execvp(cmd->args[1], &cmd->args[1]);
        perror("timeit: execvp");
        exit(127);
    } else if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);
        clock_gettime(CLOCK_MONOTONIC, &end);
        getrusage(RUSAGE_CHILDREN, &ru_after);

        double wall_ms = (end.tv_sec - start.tv_sec) * 1000.0 +
                         (end.tv_nsec - start.tv_nsec) / 1e6;
        double user_ms = ((ru_after.ru_utime.tv_sec - ru_before.ru_utime.tv_sec) * 1000.0) +
                         ((ru_after.ru_utime.tv_usec - ru_before.ru_utime.tv_usec) / 1000.0);
        double sys_ms  = ((ru_after.ru_stime.tv_sec - ru_before.ru_stime.tv_sec) * 1000.0) +
                         ((ru_after.ru_stime.tv_usec - ru_before.ru_stime.tv_usec) / 1000.0);
        long ctx_vol   = ru_after.ru_nvcsw - ru_before.ru_nvcsw;
        long ctx_invol = ru_after.ru_nivcsw - ru_before.ru_nivcsw;

        printf("\n=== Execution Profile (Exit Status: %d) ===\n", WEXITSTATUS(status));
        printf("  Wall-Clock Time : %.3f ms\n", wall_ms);
        printf("  User CPU Time   : %.3f ms\n", user_ms);
        printf("  Kernel CPU Time : %.3f ms\n", sys_ms);
        printf("  Context Switches: %ld voluntary, %ld involuntary\n", ctx_vol, ctx_invol);
    } else {
        perror("timeit: fork");
    }
}

void execute_pipeline(Command cmds[], int num_cmds, int background) {
    if (num_cmds == 1 && handle_builtin(&cmds[0])) return;

    int prev_pipe_read = -1;
    pid_t pids[MAX_CMDS];

    for (int i = 0; i < num_cmds; i++) {
        int pipefd[2];
        if (i < num_cmds - 1 && pipe(pipefd) < 0) {
            perror("pipe");
            return;
        }

        pids[i] = fork();
        if (pids[i] < 0) {
            perror("fork");
            return;
        }

        if (pids[i] == 0) {
            signal(SIGINT, SIG_DFL);

            if (prev_pipe_read != -1) {
                dup2(prev_pipe_read, STDIN_FILENO);
                close(prev_pipe_read);
            }
            if (i < num_cmds - 1) {
                close(pipefd[0]);
                dup2(pipefd[1], STDOUT_FILENO);
                close(pipefd[1]);
            }
            if (cmds[i].input_file) {
                int fd = open(cmds[i].input_file, O_RDONLY);
                if (fd < 0) { perror("open input"); exit(1); }
                dup2(fd, STDIN_FILENO);
                close(fd);
            }
            if (cmds[i].output_file) {
                int flags = O_WRONLY | O_CREAT | (cmds[i].append ? O_APPEND : O_TRUNC);
                int fd = open(cmds[i].output_file, flags, 0644);
                if (fd < 0) { perror("open output"); exit(1); }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }

            execvp(cmds[i].args[0], cmds[i].args);
            perror("execvp");
            exit(127);
        }

        if (prev_pipe_read != -1) close(prev_pipe_read);
        if (i < num_cmds - 1) {
            close(pipefd[1]);
            prev_pipe_read = pipefd[0];
        }
    }

    if (!background) {
        for (int i = 0; i < num_cmds; i++) {
            waitpid(pids[i], NULL, 0);
        }
    } else {
        printf("[BG] Started PID %d\n", pids[num_cmds - 1]);
    }
}
