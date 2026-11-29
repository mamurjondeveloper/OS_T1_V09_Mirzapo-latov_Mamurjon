#include "shell.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Joriy katalogni chiroyli chiqarish (HOME ni ~ ga almashtirish) */
static void print_prompt(const ShellState *state) {
    char cwd[PATH_MAX];
    const char *home = getenv("HOME");
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        strcpy(cwd, "?");
    }

    const char *display_cwd = cwd;
    char short_cwd[PATH_MAX];
    if (home && strncmp(cwd, home, strlen(home)) == 0) {
        snprintf(short_cwd, sizeof(short_cwd), "~%s", cwd + strlen(home));
        display_cwd = short_cwd;
    }

    if (state->exit_code == 0) {
        printf(CLR_CYAN "uzshell" CLR_RESET ":" CLR_BLUE "%s" CLR_RESET
               CLR_GREEN " $ " CLR_RESET, display_cwd);
    } else {
        printf(CLR_CYAN "uzshell" CLR_RESET ":" CLR_BLUE "%s" CLR_RESET
               CLR_RED " [%d]$ " CLR_RESET, display_cwd, state->exit_code);
    }
    fflush(stdout);
}

static void print_banner(void) {
    printf(CLR_CYAN "============================================================\n" CLR_RESET);
    printf(CLR_BOLD "  UzShell v1.0 — Operatsion Tizimlar (POSIX Mini Shell)\n" CLR_RESET);
    printf(CLR_DIM  "  Talaba: Mirzapo'latov Ma'murjon | Guruh: 313-24 | PID: %d\n" CLR_RESET,
           (int)getpid());
    printf(CLR_DIM  "  Buyruqlar ro'yxati uchun 'help', chiqish uchun 'exit' yozing.\n" CLR_RESET);
    printf(CLR_CYAN "============================================================\n" CLR_RESET);
}

int main(void) {
    ShellState state;
    memset(&state, 0, sizeof(state));
    state.interactive = isatty(STDIN_FILENO);
    state.next_job_id = 1;
    state.history = calloc(UZSH_MAX_HISTORY, sizeof(char *));
    if (!state.history) {
        perror("uzshell: calloc");
        return EXIT_FAILURE;
    }

    setup_signals();

    if (state.interactive) {
        print_banner();
    }

    char *line = NULL;
    size_t cap = 0;

    while (!state.should_exit) {
        reap_background_jobs(&state, state.interactive, 0);

        if (state.interactive) {
            print_prompt(&state);
        }

        ssize_t nread = getline(&line, &cap, stdin);
        if (nread < 0) {
            if (state.interactive) {
                printf("\n");
            }
            break;
        }

        while (nread > 0 && (line[nread - 1] == '\n' || line[nread - 1] == '\r')) {
            line[--nread] = '\0';
        }

        /* Bo'sh satr yoki '#' izohlarni o'tkazib yuborish */
        char *trim = line;
        while (*trim == ' ' || *trim == '\t') trim++;
        if (*trim == '\0' || *trim == '#') {
            continue;
        }

        add_history_entry(&state, trim);

        int syntax_err = 0;
        Pipeline *pl = parse_line(trim, &syntax_err);
        if (syntax_err) {
            state.exit_code = 2;
            continue;
        }
        if (!pl) {
            continue;
        }

        state.exit_code = execute_pipeline(&state, pl, trim);
        free_pipeline(pl);
    }

    free(line);
    free_history(&state);
    free_all_jobs(&state);

    if (state.interactive) {
        printf(CLR_DIM "UzShell yakunlandi (chiqish kodi: %d).\n" CLR_RESET, state.exit_code);
    }
    return state.exit_code;
}
