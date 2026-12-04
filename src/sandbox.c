#include "sandbox.h"

#include <limits.h>
#include <stdio.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <unistd.h>

#define MEMORY_LIMIT_BYTES \
    (64ULL * 1024ULL * 1024ULL)

int sandbox_apply(void) {
    if (close_range(
            STDERR_FILENO + 1,
            UINT_MAX,
            0
        ) == -1) {
            perror("close_range");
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