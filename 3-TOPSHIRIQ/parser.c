#include "shell.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Dinamik xotirada satr nusxasini xavfsiz yaratish */
static char *xstrdup(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s);
    char *copy = malloc(len + 1);
    if (!copy) {
        perror("uzshell: malloc");
        exit(EXIT_FAILURE);
    }
    memcpy(copy, s, len + 1);
    return copy;
}

typedef enum {
    TOK_WORD,
    TOK_PIPE,     /* | */
    TOK_REDIR_IN, /* < */
    TOK_REDIR_OUT,/* > */
    TOK_REDIR_APP,/* >> */
    TOK_BG        /* & */
} TokenType;

typedef struct {
    TokenType type;
    char *text;
} Token;

/* Satrni leksik tokenlarga ajratish (qo'shtirnoq va maxsus belgilarni hisobga olib) */
static Token *tokenize(const char *line, int *count, int *syntax_err) {
    int cap = 32;
    int n = 0;
    Token *toks = malloc((size_t)cap * sizeof(Token));
    if (!toks) {
        perror("uzshell: malloc");
        exit(EXIT_FAILURE);
    }

    const char *p = line;
    *syntax_err = 0;

    while (*p != '\0') {
        while (*p != '\0' && isspace((unsigned char)*p)) {
            p++;
        }
        if (*p == '\0' || *p == '#') {
            break; /* Izoh yoki satr oxiri */
        }

        if (n >= cap) {
            cap *= 2;
            Token *tmp = realloc(toks, (size_t)cap * sizeof(Token));
            if (!tmp) {
                perror("uzshell: realloc");
                exit(EXIT_FAILURE);
            }
            toks = tmp;
        }

        if (*p == '|') {
            toks[n++] = (Token){TOK_PIPE, NULL};
            p++;
        } else if (*p == '<') {
            toks[n++] = (Token){TOK_REDIR_IN, NULL};
            p++;
        } else if (*p == '>') {
            if (*(p + 1) == '>') {
                toks[n++] = (Token){TOK_REDIR_APP, NULL};
                p += 2;
            } else {
                toks[n++] = (Token){TOK_REDIR_OUT, NULL};
                p++;
            }
        } else if (*p == '&') {
            toks[n++] = (Token){TOK_BG, NULL};
            p++;
        } else {
            /* Oddiy so'z yoki tirnoq ichidagi matnni o'qish */
            size_t bcap = 64;
            size_t blen = 0;
            char *buf = malloc(bcap);
            if (!buf) {
                perror("uzshell: malloc");
                exit(EXIT_FAILURE);
            }

            char quote = '\0';
            while (*p != '\0') {
                if (quote == '\0') {
                    if (isspace((unsigned char)*p) || *p == '|' ||
                        *p == '<' || *p == '>' || *p == '&') {
                        break;
                    }
                    if (*p == '\'' || *p == '"') {
                        quote = *p++;
                        continue;
                    }
                    if (*p == '\\' && *(p + 1) != '\0') {
                        p++;
                    }
                } else {
                    if (*p == quote) {
                        quote = '\0';
                        p++;
                        continue;
                    }
                    if (quote == '"' && *p == '\\' &&
                        (*(p + 1) == '"' || *(p + 1) == '\\')) {
                        p++;
                    }
                }

                if (blen + 2 >= bcap) {
                    bcap *= 2;
                    char *tmp = realloc(buf, bcap);
                    if (!tmp) {
                        perror("uzshell: realloc");
                        exit(EXIT_FAILURE);
                    }
                    buf = tmp;
                }
                buf[blen++] = *p++;
            }

            if (quote != '\0') {
                fprintf(stderr, "uzshell: sintaksis xatosi — yopilmagan qo'shtirnoq\n");
                free(buf);
                *syntax_err = 1;
                for (int i = 0; i < n; i++) free(toks[i].text);
                free(toks);
                *count = 0;
                return NULL;
            }

            buf[blen] = '\0';
            toks[n++] = (Token){TOK_WORD, buf};
        }
    }

    *count = n;
    return toks;
}

static void init_command(Command *cmd) {
    cmd->argv = calloc(UZSH_MAX_ARGS, sizeof(char *));
    if (!cmd->argv) {
        perror("uzshell: calloc");
        exit(EXIT_FAILURE);
    }
    cmd->argc = 0;
    cmd->input_file = NULL;
    cmd->output_file = NULL;
    cmd->append_mode = 0;
}

Pipeline *parse_line(const char *line, int *syntax_err) {
    int tok_count = 0;
    Token *toks = tokenize(line, &tok_count, syntax_err);
    if (*syntax_err || tok_count == 0) {
        free(toks);
        return NULL;
    }

    Pipeline *pl = malloc(sizeof(Pipeline));
    if (!pl) {
        perror("uzshell: malloc");
        exit(EXIT_FAILURE);
    }
    pl->cmds = malloc(UZSH_MAX_CMDS * sizeof(Command));
    if (!pl->cmds) {
        perror("uzshell: malloc");
        exit(EXIT_FAILURE);
    }
    pl->cmd_count = 1;
    pl->background = 0;
    init_command(&pl->cmds[0]);

    int parse_fail = 0;
    for (int i = 0; i < tok_count; i++) {
        Command *cur = &pl->cmds[pl->cmd_count - 1];
        TokenType t = toks[i].type;

        if (t == TOK_WORD) {
            if (cur->argc < UZSH_MAX_ARGS - 1) {
                cur->argv[cur->argc++] = xstrdup(toks[i].text);
                cur->argv[cur->argc] = NULL;
            } else {
                fprintf(stderr, "uzshell: argumentlar soni limitdan oshdi\n");
                parse_fail = 1;
                break;
            }
        } else if (t == TOK_PIPE) {
            if (cur->argc == 0 || i + 1 >= tok_count || toks[i + 1].type == TOK_PIPE) {
                fprintf(stderr, "uzshell: '|' operatori noto'g'ri ishlatilgan\n");
                parse_fail = 1;
                break;
            }
            if (pl->cmd_count >= UZSH_MAX_CMDS) {
                fprintf(stderr, "uzshell: quvurdagi buyruqlar soni juda ko'p\n");
                parse_fail = 1;
                break;
            }
            init_command(&pl->cmds[pl->cmd_count++]);
        } else if (t == TOK_REDIR_IN || t == TOK_REDIR_OUT || t == TOK_REDIR_APP) {
            if (i + 1 >= tok_count || toks[i + 1].type != TOK_WORD) {
                fprintf(stderr, "uzshell: yo'naltirish uchun fayl nomi ko'rsatilmagan\n");
                parse_fail = 1;
                break;
            }
            i++;
            if (t == TOK_REDIR_IN) {
                free(cur->input_file);
                cur->input_file = xstrdup(toks[i].text);
            } else {
                free(cur->output_file);
                cur->output_file = xstrdup(toks[i].text);
                cur->append_mode = (t == TOK_REDIR_APP);
            }
        } else if (t == TOK_BG) {
            if (i != tok_count - 1 || cur->argc == 0) {
                fprintf(stderr, "uzshell: '&' faqat buyruq oxirida kelishi mumkin\n");
                parse_fail = 1;
                break;
            }
            pl->background = 1;
        }
    }

    for (int i = 0; i < tok_count; i++) {
        free(toks[i].text);
    }
    free(toks);

    if (parse_fail || pl->cmds[pl->cmd_count - 1].argc == 0) {
        *syntax_err = 1;
        free_pipeline(pl);
        return NULL;
    }

    return pl;
}

void free_pipeline(Pipeline *pl) {
    if (!pl) return;
    for (int i = 0; i < pl->cmd_count; i++) {
        Command *c = &pl->cmds[i];
        for (int j = 0; j < c->argc; j++) {
            free(c->argv[j]);
        }
        free(c->argv);
        free(c->input_file);
        free(c->output_file);
    }
    free(pl->cmds);
    free(pl);
}
