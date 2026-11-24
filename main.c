#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>

#define GBS_RL_BUFSIZE 1024
#define GBS_MAXARGS 128
#define BUILTIN_DONE 1
#define BUILTIN_ERR (-1)
#define NOT_BUILTIN 0

int parser(const char *cmdline, char **argv) {
    static char array[GBS_RL_BUFSIZE];
    char *buf= array;

    if (strlen(cmdline) >= GBS_RL_BUFSIZE) return -1;

    strcpy(buf, cmdline);
    for (size_t i = 0; i<strlen(buf); i++) {
        if (buf[i] == '\n' || buf[i] == '\t' ||buf[i] == '\r') {
            buf[i] = ' ';
        }
    }


    int argc = 0;
    while (*buf) {
        if (*buf != ' ' && (buf == array || *(buf-1) == '\0')) {
            if (argc == GBS_MAXARGS-1) {
                argv[argc] = NULL;
                return -1;
            }
            argv[argc++] = buf;
        }else if (*buf == ' '){
            *buf = '\0';
        }
        buf++;
    }

    argv[argc] = NULL;

    return argc;
}

int builtin_cmd(char **argv) {
    if (argv[0] != NULL && !strcmp("cd", argv[0])) {
        if (argv[1] == NULL) {
            const char *path = getenv("HOME");
            if (path == NULL) {
                fprintf(stderr, "gbsh: $HOME went to shit\n"); return BUILTIN_ERR;
            }
            if (chdir(path) == 0) {
                printf("cded to this fucker: %s\n", path);
                return BUILTIN_DONE;
            }
            perror("gbsh -> cd");
            return BUILTIN_ERR;
        }
        if (chdir(argv[1]) == -1) {
            perror("gbsh -> cd");
            return BUILTIN_ERR;
        }
        printf("cded to this fucker: %s\n", argv[1]);
        return BUILTIN_DONE;
    }

    return NOT_BUILTIN;
}

int main(int argc, char **argv) {
    char *args[GBS_MAXARGS];
    char *line = NULL;
    size_t len = 0;
    ssize_t nread;

    while (true) {
        printf("gbsh> ");
        fflush(stdout);
        if ((nread = getline(&line, &len, stdin)) == -1) {
            printf("\n");
            break;
        }

        if (parser(line , args) == -1) {
            fprintf(stderr, "gbsh: syntax error\n");
            continue;
        }

        int builtin_result = builtin_cmd(args);

        if (args[0] != NULL && !strcmp("exit", args[0])) break;
    }
    free(line);

    exit(EXIT_SUCCESS);
}
