#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

int
main(int argc, char *argv[], char *env[])
{

    uid_t ruid, euid, suid;
    gid_t rgid, egid, sgid;

    getresuid(&ruid, &euid, &suid);
    getresgid(&rgid, &egid, &sgid);

    printf("ruid = %d, euid = %d, suid = %d.\n", ruid, euid, suid);
    printf("rgid = %d, egid = %d, sgid = %d.\n", rgid, egid, sgid);

    printf("argv = \n");
    while (*argv) printf("%s\n", *argv++);

    return EXIT_SUCCESS;

}
