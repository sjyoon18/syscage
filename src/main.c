#include "sandbox.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <sys/syscall.h>
#include <stdbool.h>

#define WALL_TIMEOUT_MILLISECONDS 3000


static int open_pidfd(pid_t pid) {
    return (int)syscall(
        SYS_pidfd_open,
        pid,
        0
    );
}

static int send_pidfd_signal(
    int pidfd,
    int signal_number
) {
    return (int)syscall(
        SYS_pidfd_send_signal,
        pidfd,
        signal_number,
        NULL,
        0
    );
}

static int terminate_child(
    int pidfd,
    pid_t child_pid
) {
    if (pidfd != -1) {
        if (send_pidfd_signal(
            pidfd,
            SIGKILL
        ) == 0) {
            return 0;
        }

        if (errno == ESRCH) {
            return 0;
        }

        perror("pidfd_send_signal");
    }

    if (kill(child_pid, SIGKILL) == -1) {
        if (errno == ESRCH) {
            return 0;
        }

        perror("kill");
        return -1;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(
            stderr,
            "Usage: %s <program> [arguments...]\n",
            argv[0]
        );

        return EXIT_FAILURE;
    }

    pid_t child_pid = fork();
    if (child_pid == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (child_pid == 0) {
        if (sandbox_apply() == -1) {
            _exit(125);
        }

        execvp(argv[1], &argv[1]);

        perror("execvp");
        _exit(127);
    }

    printf(
        "Parent: PID = %ld, created child PID = %ld\n",
        (long)getpid(),
        (long)child_pid
    );
    printf("Target program: %s\n", argv[1]);

    bool timed_out = false;
    bool supervision_failed = false;

    int child_pidfd = open_pidfd(child_pid);

    if (child_pidfd == -1) {
        perror("pidfd_open");
        supervision_failed = true;

        if (terminate_child(-1, child_pid) == -1) {
            fprintf(
                stderr,
                "Failed to terminate child after pidfd failure\n"
            );
        }
    } else {
        struct pollfd child_poll = {
            .fd = child_pidfd,
            .events = POLLIN
        };

        int poll_result;

        do {
            poll_result = poll(
                &child_poll,
                1,
                WALL_TIMEOUT_MILLISECONDS
            );
        } while (
            poll_result == -1 && errno == EINTR
        );

        if (poll_result == -1) {
            perror("poll");
            supervision_failed = true;

            if (terminate_child(
                    child_pidfd,
                    child_pid
                ) == -1) {
                fprintf(
                    stderr,
                    "Failed to terminate child after poll failure\n"
                );
            }
        } else if (poll_result == 0) {
            timed_out = true;
            
            if (terminate_child(
                child_pidfd,
                child_pid
            ) == -1) {
                supervision_failed = true;
            }
        } else if (
            (child_poll.revents & POLLIN) == 0
        ) {
            fprintf(
                stderr,
                "poll(pidfd): unexpected events: 0x%x\n",
                child_poll.revents
            );

            supervision_failed = true;

            if (terminate_child(
                child_pidfd,
                child_pid
            ) == -1) {
                fprintf(
                    stderr,
                    "Failed to terminate child after unexpected poll events\n"
                );
            }
        }

        if (close(child_pidfd) == -1) {
            perror("close(pidfd)");
            supervision_failed = true;
        }
    }

    int child_status = 0;
    pid_t wait_result;

    do {
        wait_result = waitpid(child_pid, &child_status, 0);
    } while (wait_result == -1 && errno == EINTR);

    if (wait_result == -1) {
        perror("waitpid");
        return EXIT_FAILURE;
    }

    if (supervision_failed) {
        return EXIT_FAILURE;
    }

    if (timed_out) {
        fprintf(
            stderr,
            "Child %ld exceeded the wall-clock limit\n",
            (long)child_pid
        );

        return 124;
    }

    if (WIFEXITED(child_status)) {
        int exit_status = WEXITSTATUS(child_status);

        printf("Child %ld exited with status %d\n",
            (long)child_pid,
            exit_status
        );

        return exit_status;
    }

    if (WIFSIGNALED(child_status)) {
        int signal_number = WTERMSIG(child_status);

        fprintf(stderr,
                "Child %ld terminated by signal %d\n",
                (long)child_pid,
                signal_number
        );

        return 128 + signal_number;
    }

    fprintf(stderr, "Child %ld ended in an unexpected state\n",
        (long)child_pid
    );

    return EXIT_FAILURE;
}