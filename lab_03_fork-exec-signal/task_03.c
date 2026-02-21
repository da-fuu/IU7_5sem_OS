#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdlib.h>

int main(void)
{
    pid_t childpid[2];
    char *child_programms[] = {"./child_1", "./child_2"};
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
            printf("%d\n", getpid());
            execl(child_programms[i], child_programms[i], NULL);
        }
        else
        {
            printf("%d\n", getpid());
        }
    }
    for (size_t i = 0; i < 2; i++)
    {
        int status;
        pid_t childpid = wait(&status);
        printf("Child process (PID %d) finished. Status: %d\n", childpid, status);
        if (WIFEXITED(status))
        {
            printf("Child process %d exited with code: %d\n", i, WEXITSTATUS(status));
        }
        else if (WIFSIGNALED(status))
        {
            printf("Child process %d finished from signal with code: %d\n", i, WTERMSIG(status));
        }
        else if (WIFSTOPPED(status))
        {
            printf("Child process %d stopped with code: %d\n", i, WSTOPSIG(status));
        }
    }
    exit(0);
}
