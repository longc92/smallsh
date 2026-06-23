#pragma once

typedef enum {
    TOKEN_WORD = 0,
    TOKEN_REDIRECT_IN,
    TOKEN_REDIRECT_OUT,
    TOKEN_BACKGROUND
} TokenType;

typedef enum {
    TKN_SUCCESS = 0,
    TKN_ERROR
} TKN_RC; // Token return code

typedef struct {
    TokenType type;
    char* lexeme;
} Token;

int token_stream(char* input, Token* tokens);
TokenType token(char* lexeme);
