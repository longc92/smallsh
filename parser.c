#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "smallsh.h"

PARSE_RC
parse(Token tokens[], int num_tokens, Command* cmd) {
    int num_args = 0;
    int curr_cmd_len = 0;
    int curr_redir = 0;

    cmd->argv = malloc(num_tokens * sizeof(char*) + 1);
    cmd->redir_count = get_num_redirs(tokens, num_tokens);
    cmd->redirs = malloc(cmd->redir_count * sizeof(Redirection));

    int i = 0;
    for (i = 0; i < num_tokens; ++i) {
        switch (tokens[i].type) {
        case TOKEN_REDIRECT_IN:
            if (i == num_tokens - 1) { // return error if no next token
                return PARSE_UNEXPECTED_TOKEN;
            }
            (cmd->redirs)[curr_redir] = create_redirect(0, &tokens[i + 1]);
            ++curr_redir;
            ++i;
            break;
        case TOKEN_REDIRECT_OUT:
            if (i == num_tokens - 1) { // return error if no next token
                return PARSE_UNEXPECTED_TOKEN;
            }
            (cmd->redirs)[curr_redir] = create_redirect(1, &tokens[i + 1]);
            ++curr_redir;
            ++i;
            break;
        case TOKEN_BACKGROUND:
            if (background_allowed == 0) {
                break;
            }
            if (i != num_tokens - 1) {
                return PARSE_UNEXPECTED_TOKEN;
            }
            cmd->bg = true;
            break;
        case TOKEN_WORD:
            curr_cmd_len = strlen(tokens[i].lexeme);
            (cmd->argv)[i] = malloc(curr_cmd_len * sizeof(char) + 1);
            strcpy((cmd->argv)[i], tokens[i].lexeme);
            num_args++;
        }
    }

    // setting redirects for background processes
    Token redir_in_bg = {TOKEN_REDIRECT_IN, "/dev/null"};
    Token redir_out_bg = {TOKEN_REDIRECT_OUT, "/dev/null"};
    if (cmd->bg && background_allowed == 1) {
        bool redir_in = false;
        bool redir_out = false;
        for (i = 0; i < cmd->redir_count; ++i) {
            if (cmd->redirs[i]->target_fd == 0) {
                redir_in = true;
            } else if (cmd->redirs[i]->target_fd == 1) {
                redir_out = true;
            }
        }
        if (!redir_in) {
            (cmd->redirs)[0] = create_redirect(0, &redir_in_bg);
            cmd->redir_count++;
        }
        if (!redir_out) {
            (cmd->redirs)[1] = create_redirect(1, &redir_out_bg);
            cmd->redir_count++;
        }
    }

    cmd->argc = num_args;
    cmd->argv[num_args] = NULL;
    return PARSE_SUCCESS;
}

Redirection*
create_redirect(int filedesc, Token* filename) {
    Redirection* rd = malloc(sizeof(Redirection));
    rd->filename = strdup(filename->lexeme);
    rd->target_fd = filedesc;
    switch (filedesc) {
    case 0:
        rd->open_flags = O_RDONLY;
        break;
    case 1:
        rd->open_flags = O_RDWR | O_CREAT | O_TRUNC;
        break;
    }
    return rd;
}

int
get_num_redirs(Token tokens[], int num_tokens) {
    int num_redirs = 0;
    for (int i = 0; i < num_tokens; ++i) {
        switch (tokens[i].type) {
        case TOKEN_REDIRECT_IN:
        case TOKEN_REDIRECT_OUT:
            ++num_redirs;
            break;
        default:
            break;
        }
    }
    return num_redirs;
}
