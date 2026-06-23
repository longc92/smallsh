#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "executor.h"
#include "smallsh.h"

const struct {
    const char* name;
    builtin_cmd cmd;
} builtin_cmds[] = {
    {"exit", &builtin_exit},
    {"cd", &builtin_cd},
    {"status", &builtin_status},
    {NULL, NULL}
};

pid_t *bg_pids[MAX_BG_PROC] = {NULL};
int num_bg_pids = 0;

int
execute(Command* cmd) {
    int i = 0;
    while ( builtin_cmds[i].name != NULL ) {
        if ( strcmp((cmd->argv)[0], builtin_cmds[i].name) == 0 ) {
            builtin_cmds[i].cmd(cmd->argc, cmd->argv);
            return 0;
        }
        ++i;
    }

    int child_status;
    pid_t pid_child = fork();
    if (pid_child == -1) {
        perror("error: call to fork() failed\n");
    } else if (pid_child == 0) {
        if (cmd->redir_count > 0) {
            for (int i = 0; i < cmd->redir_count; ++i) {
                Redirection* curr_rd = cmd->redirs[i];
                int fd = open(curr_rd->filename, curr_rd->open_flags, 0644);
                if (fd < 0) {
                    perror("redirect");
                    last_cmd_rc = 1;
                    exit(1);
                }
                if (dup2(fd, curr_rd->target_fd) < 0) {
                    perror("redirect");
                    last_cmd_rc = 1;
                    close(fd);
                    exit(1);
                }
                close(fd);
            }
        }

        if (strchr((cmd->argv)[0], '/') == NULL) { 
            execvp((cmd->argv)[0], cmd->argv);
        } else {
            execv((cmd->argv)[0], cmd->argv);
        }
        perror((cmd->argv)[0]);
        _exit(1);
    } else {
        register_sigtstp();
        if (!cmd->bg) {
            sigset_t mask, prev_mask;
            sigemptyset(&mask);
            sigaddset(&mask, SIGCHLD);
            sigprocmask(SIG_BLOCK, &mask, &prev_mask);

            waitpid(pid_child, &child_status, 0);
            if (WIFEXITED(child_status)) {
                last_cmd_rc = WEXITSTATUS(child_status);
            } else if (WIFSIGNALED(child_status) && WTERMSIG(child_status) == SIGINT) {
                last_cmd_rc = WTERMSIG(child_status);
                printf("terminated by signal %d\n", child_status);
            } else if (WIFSTOPPED(child_status)) {
                last_cmd_rc = WSTOPSIG(child_status);
            }
            sigprocmask(SIG_SETMASK, &prev_mask, NULL);
        } else {
            printf("background pid is %d\n", pid_child);
            track_pid(pid_child);
            waitpid(pid_child, &child_status, WNOHANG);
        }
    }

    return 0;
}

int
builtin_exit(int argc, char** argv) {
    (void)argc;
    (void)argv;
    // implement kill all child processes of the shell; FIXME
    exit(0);
}

int
builtin_cd(int argc, char** argv) {
    int retval;

    if (argc == 1) {
        char* homedir = getenv("HOME");
        retval = chdir(homedir);
    } else if (argc == 2) {
        retval = chdir(argv[1]);
    } else if (argc > 2) {
        retval = 1;
    }

    if (retval != 0) {
        perror("cd");
    }
    return retval;
}

int 
builtin_status(int argc, char** argv) {
    (void)argc;
    (void)argv;
    printf("%d\n", last_cmd_rc);
    return 0;
}

void
sigchld_handler(int signo, siginfo_t* info, void* context) {
    int saved_errno = errno;
    pid_t pid;
    int status;
    int exit_code;

    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED)) > 0) {
        if (is_tracked_pid(pid)) {
            untrack_pid(pid);

            if (WIFEXITED(status)) {
                exit_code = WEXITSTATUS(status);
                printf("\nbackground pid %d is done: exit value %d\n: ", pid, exit_code);
            } else if (WIFSIGNALED(status)) {
                printf("background pid %d is done: terminated by signal %d\n", pid, WTERMSIG(status));
                exit_code = WTERMSIG(status);
            } else if (WIFSTOPPED(status)) {
                exit_code = WSTOPSIG(status);
            }
            fflush(NULL);
        }
    }
    
    errno = saved_errno;
}

void
sigtstp_handler(int signo, siginfo_t* info, void* context) {
    if (background_allowed == 0) {
        char* msg = "\nExiting foreground-only mode\n: ";
        write(STDOUT_FILENO, msg, strlen(msg));
        background_allowed = 1;
    } else {
        char* msg = "\nEntering foreground-only mode (& is now ignored)\n: ";
        write(STDOUT_FILENO, msg, strlen(msg));
        background_allowed = 0;
    }
}

void
track_pid(pid_t pid) {
    for (int i = 0; i < MAX_BG_PROC; ++i) {
        if (bg_pids[i] == NULL) {
            bg_pids[i] = malloc(sizeof(pid_t));
            *(bg_pids[i]) = pid;
            ++num_bg_pids;
        }
    }
}

void
untrack_pid(pid_t pid) {
    for (int i = 0; i < MAX_BG_PROC; ++i) {
        if (*(bg_pids[i]) == pid) {
            free(bg_pids[i]);
            bg_pids[i] = NULL;
            --num_bg_pids;
        }
    }
}

bool
is_tracked_pid(pid_t pid) {
    for (int i = 0; i < MAX_BG_PROC; ++i) {
        if (*(bg_pids[i]) == pid) {
            return true;
        }
    }
    return false;
}