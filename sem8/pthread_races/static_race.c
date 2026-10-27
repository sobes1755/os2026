/*

NAME

static_race -- race condition example: several threads increment static variable

SYNOPSIS

Usage: ./arg_ptr_race num_threads

DESCRIPTION

Demonstrates a race condition:
several threads increment a static counter,
race condition occurs due to non-atomicity of counter += 1 operation
(see static_race.asm).

*/

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

static volatile int counter = 0; // volatile protects cycle of counter += 1 operations from optimization

void *
thread_start([[maybe_unused]] void *ptr)
{
    for (int i = 0; i < 1000; ++i) {
        counter += 1;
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

    printf("Counter = %d\n", counter);

    free(thread);

    return EXIT_SUCCESS;
}
