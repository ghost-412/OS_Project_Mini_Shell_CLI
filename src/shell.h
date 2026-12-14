#ifndef SHELL_H
#define SHELL_H

#define _POSIX_C_SOURCE 200809L
#define MAX_LINE 1024
#define MAX_ARGS 64
#define MAX_CMDS 16
#define HISTORY_MAX 50

typedef struct {
    char *args[MAX_ARGS];
    char *input_file;
    char *output_file;
    int append;
} Command;

/* parser.c */
int parse_pipeline(char *line, Command cmds[], int *background);

/* builtins.c */
void add_history(const char *line);
void free_history(void);
int handle_builtin(Command *cmd);

/* executor.c */
void execute_pipeline(Command cmds[], int num_cmds, int background);
void cmd_timeit(Command *cmd);

#endif
