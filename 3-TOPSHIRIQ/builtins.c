#include "shell.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/utsname.h>
#include <unistd.h>

/* Ichki (built-in) buyruq ekanligini tekshirish */
int is_builtin(const char *cmd_name) {
    if (!cmd_name) return 0;
    return strcmp(cmd_name, "cd") == 0 ||
           strcmp(cmd_name, "pwd") == 0 ||
           strcmp(cmd_name, "history") == 0 ||
           strcmp(cmd_name, "jobs") == 0 ||
           strcmp(cmd_name, "sysinfo") == 0 ||
           strcmp(cmd_name, "help") == 0 ||
           strcmp(cmd_name, "exit") == 0;
}

void add_history_entry(ShellState *state, const char *line) {
    if (!line || line[0] == '\0') return;

    if (state->history_count >= UZSH_MAX_HISTORY) {
        free(state->history[0]);
        memmove(&state->history[0], &state->history[1],
                (size_t)(UZSH_MAX_HISTORY - 1) * sizeof(char *));
        state->history_count--;
    }

    size_t len = strlen(line);
    char *copy = malloc(len + 1);
    if (!copy) {
        perror("uzshell: malloc");
        return;
    }
    memcpy(copy, line, len + 1);
    state->history[state->history_count++] = copy;
}

void free_history(ShellState *state) {
    for (int i = 0; i < state->history_count; i++) {
        free(state->history[i]);
    }
    free(state->history);
    state->history = NULL;
    state->history_count = 0;
}

static int builtin_cd(Command *cmd) {
    const char *target = NULL;
    if (cmd->argc < 2 || strcmp(cmd->argv[1], "~") == 0) {
        target = getenv("HOME");
        if (!target) target = "/";
    } else if (strcmp(cmd->argv[1], "-") == 0) {
        target = getenv("OLDPWD");
        if (!target) {
            fprintf(stderr, "cd: OLDPWD o'zgaruvchisi aniqlanmagan\n");
            return 1;
        }
        printf("%s\n", target);
    } else {
        target = cmd->argv[1];
    }

    char old_cwd[PATH_MAX];
    int has_old = (getcwd(old_cwd, sizeof(old_cwd)) != NULL);

    if (chdir(target) != 0) {
        perror("cd");
        return 1;
    }

    if (has_old) {
        setenv("OLDPWD", old_cwd, 1);
    }
    char new_cwd[PATH_MAX];
    if (getcwd(new_cwd, sizeof(new_cwd)) != NULL) {
        setenv("PWD", new_cwd, 1);
    }
    return 0;
}

static int builtin_pwd(void) {
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("pwd");
        return 1;
    }
    printf("%s\n", cwd);
    return 0;
}

static int builtin_history(const ShellState *state) {
    for (int i = 0; i < state->history_count; i++) {
        printf("%4d  %s\n", i + 1, state->history[i]);
    }
    return 0;
}

static int builtin_jobs(ShellState *state) {
    reap_background_jobs(state, 0, 1);
    int found = 0;
    for (int i = 0; i < UZSH_MAX_JOBS; i++) {
        if (state->jobs[i].active) {
            printf("[%d]  Ishlamoqda  PID=%-7d  %s\n",
                   state->jobs[i].id, (int)state->jobs[i].pid,
                   state->jobs[i].cmdline);
            found = 1;
        }
    }
    if (!found) {
        printf("Faol fon jarayonlari mavjud emas.\n");
    }
    return 0;
}

/* Linux /proc fayl tizimi va uname() orqali tizim ma'lumotlarini o'qish */
static int builtin_sysinfo(void) {
    struct utsname uts;
    if (uname(&uts) == 0) {
        printf("Tizim va yadro : %s %s (%s)\n", uts.sysname, uts.release, uts.machine);
        printf("Host nomi      : %s\n", uts.nodename);
    }
    printf("Shell PID      : %d (PPID: %d)\n", (int)getpid(), (int)getppid());

    FILE *fp = fopen("/proc/uptime", "r");
    if (fp) {
        double up_sec = 0.0;
        if (fscanf(fp, "%lf", &up_sec) == 1) {
            long total = (long)up_sec;
            printf("Ish vaqti      : %ld soat %ld daqiqa %ld soniya\n",
                   total / 3600, (total % 3600) / 60, total % 60);
        }
        fclose(fp);
    }

    fp = fopen("/proc/loadavg", "r");
    if (fp) {
        double l1 = 0, l5 = 0, l15 = 0;
        if (fscanf(fp, "%lf %lf %lf", &l1, &l5, &l15) == 3) {
            printf("CPU yuklama    : %.2f (1m), %.2f (5m), %.2f (15m)\n", l1, l5, l15);
        }
        fclose(fp);
    }

    fp = fopen("/proc/meminfo", "r");
    if (fp) {
        char line[256];
        long mem_total_kb = -1, mem_avail_kb = -1;
        while (fgets(line, sizeof(line), fp)) {
            sscanf(line, "MemTotal: %ld kB", &mem_total_kb);
            sscanf(line, "MemAvailable: %ld kB", &mem_avail_kb);
        }
        fclose(fp);
        if (mem_total_kb > 0 && mem_avail_kb >= 0) {
            long used_mb = (mem_total_kb - mem_avail_kb) / 1024;
            long total_mb = mem_total_kb / 1024;
            printf("Xotira (RAM)   : %ld MB ishlatilgan / %ld MB jami\n",
                   used_mb, total_mb);
        }
    }
    return 0;
}

static int builtin_help(void) {
    printf("UzShell — Operatsion tizimlar fani uchun POSIX Mini Shell\n");
    printf("Ichki (built-in) buyruqlar:\n");
    printf("  cd [katalog]  - joriy katalogni o'zgartirish (chdir)\n");
    printf("  pwd           - joriy katalog yo'lini chiqarish (getcwd)\n");
    printf("  jobs          - faol fon jarayonlarini ko'rish\n");
    printf("  history       - kiritilgan buyruqlar tarixini chiqarish\n");
    printf("  sysinfo       - yadro, PID va /proc xotira/CPU holati\n");
    printf("  help          - ushbu yordam xabarini ko'rsatish\n");
    printf("  exit [kod]    - shell dasturidan chiqish\n");
    printf("Operatorlar:\n");
    printf("  cmd1 | cmd2   - quvur (pipe + dup2)\n");
    printf("  cmd < f       - standart kiritishni fayldan olish\n");
    printf("  cmd > f / >>f - standart chiqarishni faylga yozish/qo'shish\n");
    printf("  cmd &         - fon rejimida (background) ishga tushirish\n");
    return 0;
}

static int builtin_exit(ShellState *state, Command *cmd, int in_child) {
    int code = state->exit_code;
    if (cmd->argc >= 2) {
        char *endp = NULL;
        errno = 0;
        long val = strtol(cmd->argv[1], &endp, 10);
        if (errno != 0 || endp == cmd->argv[1] || *endp != '\0') {
            fprintf(stderr, "exit: raqamli argument kutilgan: %s\n", cmd->argv[1]);
            code = 2;
        } else {
            code = (int)(val & 0xFF);
        }
    }
    if (in_child) {
        _exit(code);
    }
    state->should_exit = 1;
    state->exit_code = code;
    return code;
}

int execute_builtin(ShellState *state, Command *cmd, int in_child) {
    const char *name = cmd->argv[0];
    if (strcmp(name, "cd") == 0)      return builtin_cd(cmd);
    if (strcmp(name, "pwd") == 0)     return builtin_pwd();
    if (strcmp(name, "history") == 0) return builtin_history(state);
    if (strcmp(name, "jobs") == 0)    return builtin_jobs(state);
    if (strcmp(name, "sysinfo") == 0) return builtin_sysinfo();
    if (strcmp(name, "help") == 0)    return builtin_help();
    if (strcmp(name, "exit") == 0)    return builtin_exit(state, cmd, in_child);
    return 1;
}
