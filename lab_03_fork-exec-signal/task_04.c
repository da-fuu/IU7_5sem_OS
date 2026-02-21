#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

int main(void)
{
    pid_t childpid[2];
    char *messages[] = {"aaa", "bbbbbbbbbb", " "};
    char buffer[15] = { 0 };
    int fd[2];
    int status;
    int recieved;
    if (pipe(fd) == -1)
    {
        perror("Can't pipe.\n");
        exit(1);
    }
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
            close(fd[0]);
            write(fd[1], messages[i], strlen(messages[i]));
            exit(0);
        }
    }
    for (size_t i = 0; i < 2; i++)
    {
        pid_t childpid = wait(&status);
        if (WIFEXITED(status))
        {
            printf("Child %d exited with code: %d\n", i, WEXITSTATUS(status));
        }
        else if (WIFSIGNALED(status))
        {
            printf("Child %d finished from signal with code: %d\n", i, WTERMSIG(status));
        }
        else if (WIFSTOPPED(status))
        {
            printf("Child %d stopped with code: %d\n", i, WSTOPSIG(status));
        }
    }
    close(fd[1]);
    for (size_t i = 0; i < 3; i++)
    {
        recieved = read(fd[0], buffer, strlen(messages[i]));
        buffer[recieved] = '\0';
        printf("Received: %s, %d\n", buffer, recieved);

    }
    exit(0);
}
