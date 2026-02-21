#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/time.h>
#include <wait.h>

#define N 4000
#define SB 0
#define SE 1
#define SF 2
#define P -1
#define V  1

struct sembuf start_produce[2] = { {SE, P, 0}, {SB, P, 0} };
struct sembuf stop_produce[2] =  { {SB, V, 0}, {SF, V, 0} };
struct sembuf start_consume[2] = { {SF, P, 0}, {SB, P, 0} };
struct sembuf stop_consume[2] =  { {SB, V, 0}, {SE, V, 0} };

bool flag = 1;
void sig_handler(int signum) {
  printf("%d catch sig %d\n", getpid(), signum);
  flag = 0;
}

void producer(int semfd, char **prod_ptr, char *letter_ptr) {
  while(flag) {
    if (semop(semfd, start_produce, 2) == -1) {
      perror("semop");
      exit(1);
    }
    **prod_ptr = *letter_ptr;
    printf("Producer %d - %c\n", getpid(), **prod_ptr);
    (*prod_ptr)++;
    if (*letter_ptr == 'z')
      *letter_ptr = 'a';
    else
      (*letter_ptr)++;
    if (semop(semfd, stop_produce, 2) == -1) {
      perror("semop");
      exit(1);
    }
  }
  exit(0);
}

void consumer(const int semfd, char **cons_ptr) {
  while(flag) {
    if (semop(semfd, start_consume, 2) == -1) {
      perror("semop");
      exit(1);
    }
    printf("Consumer %d - %c\n", getpid(), **cons_ptr);
    (*cons_ptr)++;
    if (semop(semfd, stop_consume, 2) == -1) {
      perror("semop");
      exit(1);
    }
  }
  exit(0);
}

int main(void) {
  int semfd, shmfd, status;
  int perms = S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH;
  pid_t pid;
  key_t semkey, shmkey;
  char *addr;
  char **prod_ptr, **cons_ptr;
  char *letter_ptr;
  if ((semkey = ftok("./key.txt", 1)) == -1) {
    perror("ftok");
    exit(1);
  }
  if ((semfd = semget(semkey, 3, IPC_CREAT | perms)) == -1) {
    perror("semget");
    exit(1);
  }
  if (semctl(semfd, SB, SETVAL, 1) == -1) {
    perror("semctl");
    exit(1);
  }
  if (semctl(semfd, SE, SETVAL, N) == -1) {
    perror("semctl");
    exit(1);
  }
  if (semctl(semfd, SF, SETVAL, 0) == -1) {
    perror("semctl");
    exit(1);
  }
  if ((shmkey = ftok("./key.txt", 3)) == -1) {
    perror("ftok");
    exit(1);
  }
  if ((shmfd = shmget(shmkey, 3 * sizeof(char *) + N * sizeof(char), IPC_CREAT | perms)) == -1) {
    perror("shmget");
    exit(1);
  }
  addr = shmat(shmfd, NULL, 0);
  if (addr == (char *) -1) {
    perror("shmat");
    exit(1);
  }
  if (signal(SIGALRM, sig_handler) == SIG_ERR) {
    perror("signal");
    exit(1);
  }
  prod_ptr = (char **) addr;
  cons_ptr = (char **) (addr + sizeof(char *));
  letter_ptr = (char *) (addr + 2 * sizeof(char *));
  *cons_ptr = letter_ptr + 1;
  *prod_ptr = *cons_ptr;
  *letter_ptr = 'a';
  struct itimerval timer[6];
  for (size_t i = 0; i < 6; i++) {
    if ((pid = fork()) == -1) {
      perror("fork");
      exit(1);
    }
    if (pid == 0) {
      if (ualarm(5000, 0) == -1) {
        perror("ualarm");
        exit(1);
      }
      if (i % 2 == 0)
        consumer(semfd, cons_ptr);
      else
        producer(semfd, prod_ptr, letter_ptr);
    }
  }
  for (size_t i = 0; i < 6; i++) {
    if ((pid = wait(&status)) == -1) {
      perror("wait");
      exit(1);
    }
    if (WIFEXITED(status))
      printf("Child (PID: %d) exited with status = %d\n", pid, WEXITSTATUS(status));
    else if (WIFSIGNALED(status))
      printf("Child (PID: %d) with (signal %d) killed\n", pid, WTERMSIG(status));
    else if (WIFSTOPPED(status))
      printf("Child (PID: %d) with (signal %d) stopped\n", pid, WSTOPSIG(status));
  }
  if (shmdt((void *) addr) == -1) {
    perror("shmdt");
    exit(1);
  }
  if (semctl(semfd, 0, IPC_RMID) == -1) {
    perror("semctl");
    exit(1);
  }
  if (shmctl(shmfd, IPC_RMID, NULL) == -1) {
    perror("sfmctl");
    exit(1);
  }
  exit(0);
}
