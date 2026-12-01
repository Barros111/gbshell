/* SPDX-License-Identifier: MIT */
/*
 * gbtokenize.h - tokenizer interface for gbshell
 *
 * Copyright (c) 2026 Guilherme Barros
 */

#ifndef GBSHELL_JOBHANDLER_H
#define GBSHELL_JOBHANDLER_H

#include <unistd.h>

#define GBS_MAXARGS	128
#define FGROUND 0
#define BGROUND 1
#define GBS_MAXJOBS 16

enum pstate {
    PSTATE_RUNNING,
    PSTATE_DONE,
    PSTATE_STOPPED
};

struct job {
    int ground; /*0 fg 1 bg*/
    pid_t pgid;
    char *pipeline;
    int amount;
    int job_numb;
    enum pstate pstate;
};

void reap_jobs(void);
int add_job(int ground, pid_t pgid, char *pipeline, int amount);
int remove_job(int job);
//int create_job_table(void);
struct job *get_job(int job);
void print_jobs(void);
int current_job(void);

#endif //GBSHELL_JOBHANDLER_H