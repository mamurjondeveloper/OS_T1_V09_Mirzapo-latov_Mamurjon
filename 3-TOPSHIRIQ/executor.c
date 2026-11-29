#include "shell.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t sigchld_received = 0;

static void sigchld_handler(int sig) {
    (void)sig;
    sigchld_received = 1;
}

void setup_signals(void) {
    struct sigaction sa_int;
    memset(&sa_int, 0, sizeof(sa_int));
    sa_int.sa_handler = SIG_IGN; /* Shell Ctrl+C bosilganda yopilmasin */
    sigemptyset(&sa_int.sa_mask);
    sigaction(SIGINT, &sa_int, NULL);

    struct sigaction sa_chld;
    memset(&sa_chld, 0, sizeof(sa_chld));
    sa_chld.sa_handler = sigchld_handler;
    sigemptyset(&sa_chld.sa_mask);
    sa_chld.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigaction(SIGCHLD, &sa_chld, NULL);
}

void add_job(ShellState *state, pid_t pid, const char *cmdline) {
    for (int i = 0; i < UZSH_MAX_JOBS; i++) {
        if (!state->jobs[i].active) {
            state->jobs[i].active = 1;
            state->jobs[i].pid = pid;
            state->jobs[i].id = state->next_job_id++;
            size_t len = strlen(cmdline);
            state->jobs[i].cmdline = malloc(len + 1);
            if (state->jobs[i].cmdline) {
                memcpy(state->jobs[i].cmdline, cmdline, len + 1);
            }
            printf("[%d] Fon jarayoni ishga tushdi (PID=%d)\n",
                   state->jobs[i].id, (int)pid);
            return;
        }
    }
    fprintf(stderr, "uzshell: fon jarayonlari jadvali to'lgan\n");
}

void reap_background_jobs(ShellState *state, int notify, int force) {
    if (!force && !sigchld_received) return;
    sigchld_received = 0;
    int status = 0;
    pid_t pid;

    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        for (int i = 0; i < UZSH_MAX_JOBS; i++) {
            if (state->jobs[i].active && state->jobs[i].pid == pid) {
                if (notify) {
                    int code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
                    printf("[%d] Bajarildi (PID=%d, kod=%d)  %s\n",
                           state->jobs[i].id, (int)pid, code,
                           state->jobs[i].cmdline ? state->jobs[i].cmdline : "");
                }
                free(state->jobs[i].cmdline);
                state->jobs[i].cmdline = NULL;
                state->jobs[i].active = 0;
                break;
            }
        }
    }
}

void free_all_jobs(ShellState *state) {
    for (int i = 0; i < UZSH_MAX_JOBS; i++) {
        free(state->jobs[i].cmdline);
        state->jobs[i].cmdline = NULL;
        state->jobs[i].active = 0;
    }
}

/* Kiritish/chiqarishni fayllarga yo'naltirish (<, >, >>) */
static int apply_redirections(const Command *cmd) {
    if (cmd->input_file) {
        int fd_in = open(cmd->input_file, O_RDONLY);
        if (fd_in < 0) {
            perror(cmd->input_file);
            return -1;
        }
        if (dup2(fd_in, STDIN_FILENO) < 0) {
            perror("dup2 stdin");
            close(fd_in);
            return -1;
        }
        close(fd_in);
    }

    if (cmd->output_file) {
        int flags = O_WRONLY | O_CREAT | (cmd->append_mode ? O_APPEND : O_TRUNC);
        int fd_out = open(cmd->output_file, flags, 0644);
        if (fd_out < 0) {
            perror(cmd->output_file);
            return -1;
        }
        if (dup2(fd_out, STDOUT_FILENO) < 0) {
            perror("dup2 stdout");
            close(fd_out);
            return -1;
        }
        close(fd_out);
    }
    return 0;
}

/* Bitta built-in buyruqni asosiy jarayonda yo'naltirish bilan bajarish */
static int run_single_parent_builtin(ShellState *state, Command *cmd) {
    int saved_stdin = -1;
    int saved_stdout = -1;

    if (cmd->input_file) {
        saved_stdin = dup(STDIN_FILENO);
        if (saved_stdin < 0) { perror("dup"); return 1; }
    }
    if (cmd->output_file) {
        saved_stdout = dup(STDOUT_FILENO);
        if (saved_stdout < 0) {
            if (saved_stdin >= 0) close(saved_stdin);
            perror("dup");
            return 1;
        }
    }

    int rc = 1;
    if (apply_redirections(cmd) == 0) {
        rc = execute_builtin(state, cmd, 0);
    }

    if (saved_stdin >= 0) {
        dup2(saved_stdin, STDIN_FILENO);
        close(saved_stdin);
    }
    if (saved_stdout >= 0) {
        dup2(saved_stdout, STDOUT_FILENO);
        close(saved_stdout);
    }
    return rc;
}

int execute_pipeline(ShellState *state, Pipeline *pl, const char *raw_line) {
    if (!pl || pl->cmd_count == 0) return 0;

    /* Yagona built-in buyruq (fon emas) asosiy jarayonda bajariladi */
    if (pl->cmd_count == 1 && !pl->background && is_builtin(pl->cmds[0].argv[0])) {
        return run_single_parent_builtin(state, &pl->cmds[0]);
    }

    int n = pl->cmd_count;
    int pipes[UZSH_MAX_CMDS - 1][2];

    for (int i = 0; i < n - 1; i++) {
        if (pipe(pipes[i]) < 0) {
            perror("pipe");
            for (int k = 0; k < i; k++) {
                close(pipes[k][0]);
                close(pipes[k][1]);
            }
            return 1;
        }
    }

    pid_t pids[UZSH_MAX_CMDS];
    for (int i = 0; i < n; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            for (int k = 0; k < n - 1; k++) {
                close(pipes[k][0]);
                close(pipes[k][1]);
            }
            for (int prev = 0; prev < i; prev++) {
                waitpid(pids[prev], NULL, 0);
            }
            return 1;
        }

        if (pid == 0) {
            /* Bola jarayon: standart Ctrl+C signalini tiklash */
            struct sigaction sa_dfl;
            memset(&sa_dfl, 0, sizeof(sa_dfl));
            sa_dfl.sa_handler = SIG_DFL;
            sigemptyset(&sa_dfl.sa_mask);
            sigaction(SIGINT, &sa_dfl, NULL);

            if (i > 0) {
                if (dup2(pipes[i - 1][0], STDIN_FILENO) < 0) {
                    perror("dup2 pipe in");
                    _exit(126);
                }
            }
            if (i < n - 1) {
                if (dup2(pipes[i][1], STDOUT_FILENO) < 0) {
                    perror("dup2 pipe out");
                    _exit(126);
                }
            }

            /* Barcha foydalanilmagan pipe deskriptorlarini yopish */
            for (int k = 0; k < n - 1; k++) {
                close(pipes[k][0]);
                close(pipes[k][1]);
            }

            if (apply_redirections(&pl->cmds[i]) < 0) {
                _exit(1);
            }

            if (is_builtin(pl->cmds[i].argv[0])) {
                int bcode = execute_builtin(state, &pl->cmds[i], 1);
                _exit(bcode);
            }

            execvp(pl->cmds[i].argv[0], pl->cmds[i].argv);
            fprintf(stderr, "uzshell: '%s' buyrug'i topilmadi: %s\n",
                    pl->cmds[i].argv[0], strerror(errno));
            _exit(127);
        }

        pids[i] = pid;
    }

    /* Ota jarayon barcha pipe deskriptorlarini yopadi */
    for (int k = 0; k < n - 1; k++) {
        close(pipes[k][0]);
        close(pipes[k][1]);
    }

    if (pl->background) {
        add_job(state, pids[n - 1], raw_line);
        return 0;
    }

    int last_status = 0;
    for (int i = 0; i < n; i++) {
        int st = 0;
        while (waitpid(pids[i], &st, 0) < 0) {
            if (errno != EINTR) break;
        }
        if (i == n - 1) {
            if (WIFEXITED(st)) {
                last_status = WEXITSTATUS(st);
            } else if (WIFSIGNALED(st)) {
                last_status = 128 + WTERMSIG(st);
            }
        }
    }
    return last_status;
}
