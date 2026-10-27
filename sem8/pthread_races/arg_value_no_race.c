/*

NAME

arg_value_no_race -- example of integer by value passing to and from threads using intptr_t

SYNOPSIS

Usage: ./arg_value_no_race num_threads

DESCRIPTION

Demonstrates integer by value passing to and from threads using intptr_t,
and printing intptr_t with PRIdPTR macros.

*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <stdint.h>   // intptr_t
#include <inttypes.h> // PRIdPTR

void *
thread_start(void *ptr)
{
    intptr_t input = (intptr_t) ptr;
    printf("Thread input: %" PRIdPTR "\n", input);
    intptr_t output = -input;
    pthread_exit((void *) output);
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
    long num_threads_long = strtol(argv[1], &endptr, 10);

    if (errno == ERANGE || endptr == argv[1] || *endptr != '\0' || (intptr_t) num_threads_long != num_threads_long ||
        num_threads_long < 1) {
        fprintf(stderr, "Invalid number of threads: %s.\n", argv[1]);
        return EXIT_FAILURE;
    }

    intptr_t num_threads = (intptr_t) num_threads_long;

    pthread_t *thread = (pthread_t *) calloc(num_threads, sizeof(*thread));

    if (thread == nullptr) {
        fprintf(stderr, "Allocation failed for thread descriptors: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    for (intptr_t i = 0; i < num_threads; ++i) {
        void *input_ptr = (void *) i;
        int create_rc = pthread_create(&thread[i], nullptr, thread_start, input_ptr);

        if (create_rc != 0) {
            fprintf(stderr, "Failed to create thread %" PRIdPTR ": %s.\n", i, strerror(create_rc));
            exit(EXIT_FAILURE);
        }
    }

    for (intptr_t i = 0; i < num_threads; ++i) {
        void *output_ptr;
        int join_rc = pthread_join(thread[i], &output_ptr);

        if (join_rc != 0) {
            fprintf(stderr, "Error joining thread %" PRIdPTR ": %s.\n", i, strerror(join_rc));
            exit(EXIT_FAILURE);
        }

        intptr_t output = (intptr_t) output_ptr;
        printf("Thread output: %" PRIdPTR "\n", output);
    }

    free(thread);

    return EXIT_SUCCESS;
}
