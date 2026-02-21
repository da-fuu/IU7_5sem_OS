#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdbool.h>

bool flag = 0;

void sig_handler(int signum)
{
    flag = 1;
}

int main(void)
{
    pid_t childpid[2];
    char *messages[] = {"aaa", "bbbbbbbbbb"};
    char buffer[15];
    int fd[2];
    int status;
    int recieved;
    if (pipe(fd) == -1)
    {
        perror("Can't pipe.\n");
        exit(1);
    }
    if (signal(SIGINT, sig_handler) == SIG_ERR)
    {
        perror("Can't signal.\n");
        exit(1);
    }
    sleep(2);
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
            if (flag)
            {
                if (close(fd[0]) == -1)
                {
                    perror("Can't close.\n");
                    exit(1);
                }
                if (write(fd[1], messages[i], strlen(messages[i])) == -1)
                {
                    perror("Can't write.\n");
                    exit(1);
                }
            }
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
    if (close(fd[1]) == -1)
    {
        perror("Can't close.\n");
        exit(1);
    }
    for (size_t i = 0; i < 2; i++)
    {
        recieved = read(fd[0], buffer, strlen(messages[i]));
        if (recieved == -1)
        {
            perror("Can't read.\n");
            exit(1);
        }
        printf("Received: %s %d\n", buffer, recieved);

    }
    exit(0);
}
