#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "smallsh.h"
#include "token.h"

int
token_stream(char* input, Token* tokens) {
    int num_tk = 0;
    const char* DELIMITER = " \t";
    if (strlen(input) == 0) {
        return num_tk;
    }
    
    char* saveptr;
    char* curr_lexeme = strtok_r(input, DELIMITER, &saveptr);
    if (curr_lexeme == NULL) {
        return num_tk;
    }
    if (curr_lexeme[0] == '#') {
        return num_tk;
    }
    tokens[0].type = token(curr_lexeme);
    tokens[0].lexeme = malloc(strlen(curr_lexeme) * sizeof(char));
    strcpy(tokens[num_tk].lexeme, curr_lexeme);
    num_tk++;

    while ((curr_lexeme = strtok_r(NULL, DELIMITER, &saveptr)) != NULL) {
        tokens[num_tk].type = token(curr_lexeme);
        tokens[num_tk].lexeme = malloc(strlen(curr_lexeme) * sizeof(char));
        strcpy(tokens[num_tk].lexeme, curr_lexeme);
        if (curr_lexeme[0] == '#') {
            break;
        }
        num_tk++;
    }
    return num_tk;
}

TokenType
token(char* lexeme) {
    if (strcmp(lexeme, "<") == 0) {
        return TOKEN_REDIRECT_IN;
    }
    if (strcmp(lexeme, ">") == 0) {
        return TOKEN_REDIRECT_OUT;
    }
    if (strcmp(lexeme, "&") == 0) {
        return TOKEN_BACKGROUND;
    }
    return TOKEN_WORD;
}
