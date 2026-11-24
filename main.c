#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

#define GBS_RL_BUFSIZE 1024
#define GBS_MAXARGS 128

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
            buf++;
        }else if (*buf == ' '){
            *buf = '\0';
        }
    }

    argv[argc] = NULL;

    return argc;
}


int main(int argc, char **argv) {

    return 0;
}
