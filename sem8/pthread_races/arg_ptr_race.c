/*

NAME

arg_ptr_race -- demonstrates a pair of common errors with pthreads

SYNOPSIS

Usage: ./arg_ptr_race num_threads

DESCRIPTION

Demonstrates a pair of common errors with pthreads:
1) a ptr to the same local variable is passed to threads as input,
causing race condition;
1) a ptr to the local variable is passed from threads as output,
causing undefined behaviour.

*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>

void *
thread_start(void *ptr)
{
    int input = *(int *) ptr;
    printf("Thread input: %d\n", input);
    int output = -input;
    pthread_exit(&output);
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

    if (errno == ERANGE || endptr == argv[1] || *endptr != '\0' || (int) num_threads_long != num_threads_long ||
        num_threads_long < 1) {
        fprintf(stderr, "Invalid number of threads: %s.\n", argv[1]);
        return EXIT_FAILURE;
    }

    int num_threads = (int) num_threads_long;

    pthread_t *thread = (pthread_t *) calloc(num_threads, sizeof(*thread));

    if (thread == nullptr) {
        fprintf(stderr, "Allocation failed for thread descriptors: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    for (int i = 0; i < num_threads; ++i) {
        void *input_ptr = &i;
        int create_rc = pthread_create(&thread[i], nullptr, thread_start, input_ptr);

        if (create_rc != 0) {
            fprintf(stderr, "Failed to create thread %d: %s.\n", i, strerror(create_rc));
            exit(EXIT_FAILURE);
        }
    }

    for (int i = 0; i < num_threads; ++i) {
        void *output_ptr;
        int join_rc = pthread_join(thread[i], &output_ptr);

        if (join_rc != 0) {
            fprintf(stderr, "Error joining thread %d: %s.\n", i, strerror(join_rc));
            exit(EXIT_FAILURE);
        }

        int output = *(int *) output_ptr;
        printf("Thread output: %d\n", output);
    }

    free(thread);

    return EXIT_SUCCESS;
}
