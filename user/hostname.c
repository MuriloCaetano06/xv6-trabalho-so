#include "kernel/types.h"
#include "user/user.h"

#define HOSTNAME_GET 0
#define HOSTNAME_SET 1
#define HOSTNAME_MAX 64



int
main(int argc, char *argv[])
{
    char name[HOSTNAME_MAX];

    if (argc == 2 && strcmp(argv[1], "get") == 0) {

        if (hostname(name, HOSTNAME_GET) < 0) {
            printf("hostname: error getting hostname\n");
            exit(1);
        }

        printf("%s\n", name);

    } else if (argc == 3 && strcmp(argv[1], "set") == 0) {

        if (strlen(argv[2]) >= HOSTNAME_MAX || strlen(argv[2]) == 0) {
            printf("hostname: invalid hostname\n");
            exit(1);
        }

        if (hostname(argv[2], HOSTNAME_SET) < 0) {
            printf("hostname: error setting hostname\n");
            exit(1);
        }

    } else {
        printf("Usage: hostname get | hostname set <name>\n");
        exit(1);
    }

    exit(0);
}