/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * parser.h
 *
 * Parser for the shell
 *
 */

#ifndef PA2_PARSER_H
#define PA2_PARSER_H

#include "pa2.h"

#include <sys/types.h>

#define MAX_TOKENS 1000

typedef enum {
    TOKEN_COMMAND,
    TOKEN_ARGUMENT,
    TOKEN_VARIABLE, // $VAR | ~
    TOKEN_PIPE, // |
    TOKEN_REDIRECT_IN, // <
    TOKEN_REDIRECT_OUT, // >
    TOKEN_REDIRECT_APPEND, // >>
    TOKEN_BACKGROUND, // &
    TOKEN_SEP, // ; or \n
    TOKEN_END,
} TokenType;

typedef struct token {
    TokenType type;
    char *data;
} Token;

typedef enum {
    COMMAND_NULL,
    COMMAND_BUILTIN, // cd, pwd, exit, fg, bg, jobs
    COMMAND_IMPLEMENTED, // head, tail, cp, mv, rm
    COMMAND_OTHER
} CommandType;

typedef struct Command {
    char *args[MAX_TOKENS];
    char *stdin;
    char *stdout;
    size_t num_args;
    bool append_stdout;
    CommandType type;
    struct Command *next_command;
} Command;

typedef struct Pipeline {
    bool is_in_background;
    Command *first_command;
    struct Pipeline *next_command_line;
    uint64_t num_commands;
} Pipeline;

typedef struct {
    Pipeline *first_command_line;
    size_t num_command_lines;
} Input;

void free_tokens(Token tokens[]);

[[nodiscard]] Command *default_command();

Pipeline *default_pipeline();

static inline bool pipeline_is_empty(Pipeline *pipeline) {
    return pipeline == nullptr || pipeline->num_commands == 0 || (pipeline->num_commands == 1 && pipeline->first_command->num_args >= 1 && pipeline->first_command->args[0][0] == '#');
}

void free_input(Input *input);

static inline bool is_background(const Token token) {
    return token.type == TOKEN_BACKGROUND;
}

static inline bool is_separator(const Token token) {
    return token.type == TOKEN_SEP;
}

static inline bool is_special_char(const char c) {
    return c == '<' || c == '>' || c == '|' || c == '\'' || c == '"' || c == '&' || c == ';' || c == '\n' || c == '\0' || c == ' ';
}

static inline bool is_pipe(const Token token) {
    return token.type == TOKEN_PIPE;
}

static inline bool is_redirection(const Token token) {
    return token.type == TOKEN_REDIRECT_IN || token.type == TOKEN_REDIRECT_OUT || token.type == TOKEN_REDIRECT_APPEND;
}

static inline bool is_end(const Token token) {
    return token.type == TOKEN_END;
}

bool is_builtin_command(const Token token);
bool is_implemented_command(const Token token);

static inline bool is_command(Token token) {
    return token.type == TOKEN_COMMAND;
}

static inline bool is_argument(Token token) {
    return token.type == TOKEN_ARGUMENT;
}

static inline bool is_variable(Token token) {
    return token.type == TOKEN_VARIABLE;
}

static inline bool is_single_builtin_command(Pipeline *pipeline) {
    return pipeline->num_commands == 1 && pipeline->first_command->type == COMMAND_BUILTIN;
}

int lex(const char *cmd, Token *tokens);
int parse(Token *tokens, Input *input, int last_status);

#endif
