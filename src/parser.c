#include <string.h>
#include "shell.h"

int parse_pipeline(char *line, Command cmds[], int *background) {
    *background = 0;
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == ' ')) {
        line[--len] = '\0';
    }
    if (len > 0 && line[len - 1] == '&') {
        *background = 1;
        line[--len] = '\0';
    }

    int num_cmds = 0;
    char *saveptr_pipe;
    char *segment = strtok_r(line, "|", &saveptr_pipe);

    while (segment && num_cmds < MAX_CMDS) {
        memset(&cmds[num_cmds], 0, sizeof(Command));
        int argc = 0;
        char *saveptr_tok;
        char *tok = strtok_r(segment, " \t", &saveptr_tok);

        while (tok && argc < MAX_ARGS - 1) {
            if (strcmp(tok, "<") == 0) {
                cmds[num_cmds].input_file = strtok_r(NULL, " \t", &saveptr_tok);
            } else if (strcmp(tok, ">") == 0) {
                cmds[num_cmds].output_file = strtok_r(NULL, " \t", &saveptr_tok);
                cmds[num_cmds].append = 0;
            } else if (strcmp(tok, ">>") == 0) {
                cmds[num_cmds].output_file = strtok_r(NULL, " \t", &saveptr_tok);
                cmds[num_cmds].append = 1;
            } else {
                cmds[num_cmds].args[argc++] = tok;
            }
            tok = strtok_r(NULL, " \t", &saveptr_tok);
        }
        cmds[num_cmds].args[argc] = NULL;
        if (argc > 0) num_cmds++;
        segment = strtok_r(NULL, "|", &saveptr_pipe);
    }
    return num_cmds;
}
