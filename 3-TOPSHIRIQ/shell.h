#ifndef SHELL_H
#define SHELL_H

#include <sys/types.h>

/* Maksimal chegaralar */
#define UZSH_MAX_ARGS     128
#define UZSH_MAX_CMDS     32
#define UZSH_MAX_JOBS     64
#define UZSH_MAX_HISTORY  256

/* ANSI rang kodlari (faqat interaktiv terminalda) */
#define CLR_RESET   "\033[0m"
#define CLR_BOLD    "\033[1m"
#define CLR_CYAN    "\033[1;36m"
#define CLR_BLUE    "\033[1;34m"
#define CLR_GREEN   "\033[1;32m"
#define CLR_YELLOW  "\033[1;33m"
#define CLR_RED     "\033[1;31m"
#define CLR_DIM     "\033[0;37m"

/* Bitta buyruq tuzilmasi (masalan: grep -i main < in.txt > out.txt) */
typedef struct {
    char **argv;          /* NULL bilan tugaydigan argumentlar massivi */
    int argc;             /* Argumentlar soni */
    char *input_file;     /* '<' orqali kiritish fayli */
    char *output_file;    /* '>' yoki '>>' orqali chiqarish fayli */
    int append_mode;      /* 1 bo'lsa '>>', 0 bo'lsa '>' */
} Command;

/* Quvur (pipeline) va fon rejimi bilan to'liq buyruqlar zanjiri */
typedef struct {
    Command *cmds;        /* Buyruqlar dinamik massivi */
    int cmd_count;        /* Quvurdagi buyruqlar soni */
    int background;       /* 1 bo'lsa '&' fon jarayoni */
} Pipeline;

/* Fon jarayoni (background job) qaydi */
typedef struct {
    int id;               /* Vazifa tartib raqami [1], [2], ... */
    pid_t pid;            /* Jarayon identifikatori (PID) */
    char *cmdline;        /* Boshlangan buyruq matni */
    int active;           /* 1 = ishlamoqda, 0 = bo'sh o'rin */
} Job;

/* Shell global holati */
typedef struct {
    int interactive;      /* 1 = terminal (TTY), 0 = fayl/pipe kiritish */
    int should_exit;      /* exit buyrug'i berilganda 1 bo'ladi */
    int exit_code;        /* Oxirgi buyruq chiqish kodi */
    char **history;       /* Buyruqlar tarixi massivi */
    int history_count;    /* Tarixdagi yozuvlar soni */
    Job jobs[UZSH_MAX_JOBS];
    int next_job_id;
} ShellState;

/* parser.c */
Pipeline *parse_line(const char *line, int *syntax_err);
void free_pipeline(Pipeline *pl);

/* builtins.c */
int is_builtin(const char *cmd_name);
int execute_builtin(ShellState *state, Command *cmd, int in_child);
void add_history_entry(ShellState *state, const char *line);
void free_history(ShellState *state);

/* executor.c */
void setup_signals(void);
void reap_background_jobs(ShellState *state, int notify, int force);
void add_job(ShellState *state, pid_t pid, const char *cmdline);
void free_all_jobs(ShellState *state);
int execute_pipeline(ShellState *state, Pipeline *pl, const char *raw_line);

#endif /* SHELL_H */
