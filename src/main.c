#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include <sys/prctl.h>
#include <sys/resource.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <program> [arguments...]\n", argv[0]);
        return EXIT_FAILURE;
    }

    pid_t child_pid = fork();
    if (child_pid == -1) {
        perror("fork");

        return EXIT_FAILURE;
    }

    if (child_pid == 0) {
        if (close_range(
            STDERR_FILENO + 1,
            UINT_MAX,
            0
        ) == -1) {
            perror("close_range");
            _exit(125);
        }

        if (prctl(
                PR_SET_NO_NEW_PRIVS,
                1,
                0,
                0,
                0
            ) == -1) {
            perror("prctl(PR_SET_NO_NEW_PRIVS)");
            _exit(125);
        }

        struct rlimit cpu_limit = {
            .rlim_cur = 1,
            .rlim_max = 2
        };

        if (setrlimit(RLIMIT_CPU, &cpu_limit) == -1) {
            perror("setrlimit(RLIMIT_CPU)");
            _exit(125);
        }

        execvp(argv[1], &argv[1]);

        perror("execvp");
        _exit(127);
    }

    printf("Parent: PID = %ld, created child PID = %ld\n",
        (long)getpid(),
        (long)child_pid
    );
    printf("Target program: %s\n", argv[1]);

    int child_status = 0;
    pid_t wait_result;

    do {
        wait_result = waitpid(child_pid, &child_status, 0);
    } while (wait_result == -1 && errno == EINTR);

    if (wait_result == -1) {
        perror("waitpid");

        return EXIT_FAILURE;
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