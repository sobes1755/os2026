#define _POSIX_C_SOURCE 200809L    // getpgid

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <string.h>

int
main(int argc, char *argv[], char *env[])
{

    if (argc < 2) {
        fprintf(stderr, "Not enough parameters (argc = %d)!\n", argc);
        return EXIT_FAILURE;
    }

    printf("Before fork: ppid = %d, pid = %d, pgid = %d.\n", getppid(), getpid(), getpgid(getpid()));

    pid_t pid = fork();

    printf("After fork: ppid = %d, pid = %d, pgid = %d.\n", getppid(), getpid(), getpgid(getpid()));

    if (pid > 0) {

        int status;

        waitpid(pid, &status, 0);

        if (WIFEXITED(status)) {
            printf("Process %d exited with status %d.\n", pid, WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("Process %d terminated with signal %d.\n", pid, WTERMSIG(status));
        }

    } else if (pid == 0) {

        char *path = argv[1];

        if (execve(path, &argv[1], env) < 0) {

            fprintf(stderr, "Execve failed (errno = %d, errmsg = %s)!\n", errno, strerror(errno));

            _exit(EXIT_FAILURE);

        }

    } else if (pid < 0) {

        printf("Fork failed: errno = %d, errmsg = %s!\n", errno, strerror(errno));

        return EXIT_FAILURE;

    }
        
    return EXIT_SUCCESS;

}
