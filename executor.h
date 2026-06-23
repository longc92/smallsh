#pragma once
#define _GNU_SOURCE

#include <signal.h>
#include <stdlib.h>

#include "parser.h"

extern pid_t *bg_pids[];
extern int num_bg_pids;

int execute(Command* cmd);
int builtin_exit(int argc, char** argv);
int builtin_cd(int argc, char** argv);
int builtin_status(int argc, char** argv);

typedef int (*builtin_cmd)(int argc, char** argv);

void sigchld_handler(int signo, siginfo_t* info, void* context);
void sigtstp_handler(int signo, siginfo_t* info, void* context);

void track_pid(pid_t pid);
void untrack_pid(pid_t pid);
bool is_tracked_pid(pid_t pid);
