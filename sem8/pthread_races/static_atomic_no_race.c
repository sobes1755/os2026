#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdatomic.h> // atomic_int, atomic_fetch_add, atomic_load
#include <string.h>
#include <pthread.h>

static atomic_int counter = 0; // Macro atomic_int is defined as _Atomic(int).

void *
thread_start([[maybe_unused]] void *ptr)
{
    for (int i = 0; i < 1000; ++i) {
        atomic_fetch_add(&counter, 1); // Just for readability: simple counter += 1 would work as well.
    }

    return nullptr;
}

int
main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s num_threads\n", argv[0]);
        return EXIT_FAILURE;
    }

    errno = 0;
    char *endptr = nullptr;
    long num_threads = strtol(argv[1], &endptr, 10);

    if (errno == ERANGE || endptr == argv[1] || *endptr != '\0' || num_threads < 1) {
        fprintf(stderr, "Invalid or unsafe quantity of threads: %s.\n", argv[1]);
        return EXIT_FAILURE;
    }

    pthread_t *thread = (pthread_t *) calloc(num_threads, sizeof(*thread));

    if (thread == nullptr) {
        fprintf(stderr, "Allocation failed for thread descriptors: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    for (long i = 0; i < num_threads; ++i) {
        int create_rc = pthread_create(&thread[i], nullptr, thread_start, nullptr);

        if (create_rc != 0) {
            fprintf(stderr, "Failed to create thread %ld: %s.\n", i, strerror(create_rc));
            exit(EXIT_FAILURE);
        }
    }

    for (long i = 0; i < num_threads; ++i) {
        int join_rc = pthread_join(thread[i], nullptr);

        if (join_rc != 0) {
            fprintf(stderr, "Error joining thread %ld: %s.\n", i, strerror(join_rc));
            exit(EXIT_FAILURE);
        }
    }

    printf("Counter = %d\n", atomic_load(&counter)); // Rughly speaking, atomic_load makes int from atomic_int.

    free(thread);

    return EXIT_SUCCESS;
}
