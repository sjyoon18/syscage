#include "sandbox.h"

#include <limits.h>
#include <stdio.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <unistd.h>
#include <stdlib.h>

#define MEMORY_LIMIT_BYTES \
    (64ULL * 1024ULL * 1024ULL)

static int sanitize_environment(void) {
    if (clearenv() == -1) {
        perror("clearenv");
        return -1;
    }

    if (setenv(
            "PATH",
            "/usr/bin:/bin",
            1
        ) == -1) {
        perror("setenv(PATH)");
        return -1;
    }

    if (setenv(
            "LANG",
            "C",
            1
        ) == -1) {
        perror("setenv(LANG)");
        return -1;
    }

    return 0;
}

int sandbox_apply(void) {
    if (close_range(
            STDERR_FILENO + 1,
            UINT_MAX,
            0
        ) == -1) {
            perror("close_range");
            return -1;
    }

    if (sanitize_environment() == -1) {
        return -1;
    }

    if (prctl(
            PR_SET_NO_NEW_PRIVS,
            1,
            0,
            0,
            0
        ) == -1) {
        perror("prctl(PR_SET_NO_NEW_PRIVS)");
        return -1;
    }

    struct rlimit cpu_limit = {
        .rlim_cur = 1,
        .rlim_max = 2
    };

    if (setrlimit(RLIMIT_CPU, &cpu_limit) == -1) {
        perror("setrlimit(RLIMIT_CPU)");
        return -1;
    }

    struct rlimit memory_limit = {
        .rlim_cur = MEMORY_LIMIT_BYTES,
        .rlim_max = MEMORY_LIMIT_BYTES
    };

    if (setrlimit(RLIMIT_AS, &memory_limit) == -1) {
        perror("setrlimit(RLIMIT_AS)");
        return -1;
    }
    
    return 0;
}