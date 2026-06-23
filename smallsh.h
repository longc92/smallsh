#pragma once

#define _GNU_SOURCE

#include <signal.h>
#include <stdbool.h>

#define MAX_INPUT_LEN 2048
#define MAX_CMD_ARGS 512
#define MAX_BG_PROC 512

extern int last_cmd_rc;
extern volatile sig_atomic_t background_allowed;

typedef enum {
    SH_SUCCESS = 0,
    SH_FAILURE,
    SH_ERROR
} SHRC; // shell return code

SHRC sh_run(void);
void register_sigchld(void);
void set_ignore_sigint(void);
void set_ignore_sigtstp(void);
void register_sigtstp(void);
