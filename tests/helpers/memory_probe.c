#include <stdio.h>
#include <stdlib.h>


int main(void) {
    const size_t allocation_size =
        128ULL * 1024ULL * 1024ULL;

    char *allocation = malloc(allocation_size);

    if (allocation == NULL) {
        perror("malloc");

        return EXIT_FAILURE;
    }

    allocation[0] = 'x';
    allocation[allocation_size - 1] = 'x';

    printf("Allocated 128 MiB successfully.\n");

    free(allocation);

    return EXIT_SUCCESS;
}
