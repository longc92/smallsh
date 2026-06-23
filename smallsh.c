#define _GNU_SOURCE

#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "executor.h"
#include "parser.h"
#include "smallsh.h"
#include "token.h"

int last_cmd_rc = 0;
volatile sig_atomic_t background_allowed = 1;

SHRC
sh_run(void) {
    char inbuffer[MAX_INPUT_LEN];
    inbuffer[0] = '\0';

    register_sigchld();
    set_ignore_sigint();
    register_sigtstp();

    printf(": ");

    while (true) {
        fgets(inbuffer, MAX_INPUT_LEN, stdin);
        inbuffer[strcspn(inbuffer, "\n")] = '\0';
        Token tokens[MAX_INPUT_LEN] = {0};
        Command cmd = {0};
        
        int num_tokens = token_stream(inbuffer, tokens);
        if (num_tokens > 0) {
            if (parse(tokens, num_tokens, &cmd) == PARSE_SUCCESS) {
                execute(&cmd);
                fflush(NULL);
                for (int i = 0; i < cmd.argc; ++i) {
                    free(cmd.argv[i]);
                }
                free(cmd.argv);
                for (int i = 0; i < cmd.redir_count; ++i) {
                free(cmd.redirs[i]->filename);
                    free(cmd.redirs[i]);
                }
                free(cmd.redirs);
            } else {
                last_cmd_rc = 1;
                fprintf(stderr, "smallsh: syntax error\n");
            }
        }
       
        for (int i = 0; i < num_tokens; ++i) {
            free(tokens[i].lexeme);
        }

        printf(": ");
    }
}

void
register_sigchld(void) {
    struct sigaction sa_sigchld;    
    memset(&sa_sigchld, 0, sizeof(sa_sigchld));
    sa_sigchld.sa_sigaction = sigchld_handler;
    sa_sigchld.sa_flags = SA_RESTART | SA_NOCLDSTOP; // might not be needed
    sigemptyset(&sa_sigchld.sa_mask);

    if (sigaction(SIGCHLD, &sa_sigchld, NULL) < 0) {
        perror("sigaction");
        exit(1);
    }
}

void
register_sigtstp(void) {
    struct sigaction sa_sigtstp;
    memset(&sa_sigtstp, 0, sizeof(sa_sigtstp));
    sa_sigtstp.sa_sigaction = sigtstp_handler;
    sa_sigtstp.sa_flags = SA_RESTART | SA_NOCLDSTOP; // might not be needed
    sigemptyset(&sa_sigtstp.sa_mask);

    if (sigaction(SIGTSTP, &sa_sigtstp, NULL) < 0) {
        perror("sigaction");
        exit(1);
    }
}

void
set_ignore_sigint(void) {
    struct sigaction sa_sigint_ignore;
    sa_sigint_ignore.sa_handler = SIG_IGN;
    sigemptyset(&sa_sigint_ignore.sa_mask);
    sa_sigint_ignore.sa_flags = 0;
    sigaction(SIGINT, &sa_sigint_ignore, NULL);
}

void
set_ignore_sigtstp(void) {
    struct sigaction sa_sigtstp_ignore;
    sa_sigtstp_ignore.sa_handler = SIG_IGN;
    sigemptyset(&sa_sigtstp_ignore.sa_mask);
    sa_sigtstp_ignore.sa_flags = 0;
    sigaction(SIGTSTP, &sa_sigtstp_ignore, NULL);
}