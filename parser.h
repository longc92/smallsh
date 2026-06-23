#pragma once

#include "token.h"
#include "stdbool.h"

typedef struct {
    int target_fd;
    char* filename;
    int open_flags;
} Redirection;

typedef struct {
    bool bg;
    int argc;
    int redir_count;
    Redirection** redirs;
    char** argv;
} Command;

typedef enum {
    PARSE_SUCCESS = 0,
    PARSE_UNEXPECTED_TOKEN,
    PARSE_GENERAL_ERROR
} PARSE_RC;

PARSE_RC parse(Token tokens[], int num_tokens, Command* cmd);
Redirection* create_redirect(int filedesc, Token* filename);
int get_num_redirs(Token tokens[], int num_tokens);
