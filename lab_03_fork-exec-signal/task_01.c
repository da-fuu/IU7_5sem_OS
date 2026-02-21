#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>

int main(void)
{
    pid_t childpid[2];
    for (size_t i = 0; i < 2; i++)
    {
        childpid[i] = fork();
        if (childpid[i] == -1)
        {
            perror("Can't fork.\n");
            exit(1);
        }
        else if (childpid[i] == 0)
        {
            printf("Child process before sleep: pid = %d, ppid = %d, pgrp = %d\n", getpid(), getppid(), getpgrp());
            sleep(2);
            printf("\nChild process after sleep: pid = %d, ppid = %d, pgrp = %d\n", getpid(), getppid(), getpgrp());
            // exit(0);
        }
        else
        {
            printf("Parent process: pid = %d, pgrp = %d, child %d: pid = %d\n", getpid(), getpgrp(), i, childpid[i]);
        }
    }
    exit(0);
}
