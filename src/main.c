#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>
#include "shell.h"

static void sigchld_handler(int sig) {
    (void)sig;
    int saved_errno = errno;
    while (waitpid(-1, NULL, WNOHANG) > 0);
    errno = saved_errno;
}

int main(void) {
    char *line = NULL;
    size_t len = 0;
    char cwd[512];
    Command cmds[MAX_CMDS];
    int background = 0;

    signal(SIGINT, SIG_IGN);
    struct sigaction sa = { .sa_handler = sigchld_handler, .sa_flags = SA_RESTART };
    sigemptyset(&sa.sa_mask);
    sigaction(SIGCHLD, &sa, NULL);

    while (1) {
        if (getcwd(cwd, sizeof(cwd))) {
            printf("\033[1;32mmini-shell\033[0m:\033[1;34m%s\033[0m$ ", cwd);
        } else {
            printf("mini-shell$ ");
        }
        fflush(stdout);

        if (getline(&line, &len, stdin) == -1) {
            printf("\n");
            break;
        }
        if (line[0] == '\n') continue;

        char *hist_copy = strdup(line);
        hist_copy[strcspn(hist_copy, "\n")] = 0;
        add_history(hist_copy);
        free(hist_copy);

        int num_cmds = parse_pipeline(line, cmds, &background);
        if (num_cmds > 0) {
            execute_pipeline(cmds, num_cmds, background);
        }
    }

    free(line);
    free_history();
    return 0;
}
