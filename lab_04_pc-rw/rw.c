#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/stat.h>

#define SEM_READERS_QUEUE 0
#define SEM_WRITERS_QUEUE 1
#define SEM_ACTIVE_READERS 2
#define SEM_ACTIVE_WRITER 3

struct sembuf start_read[5] = { {SEM_READERS_QUEUE, 1, 0},
                                {SEM_WRITERS_QUEUE, 0, 0},
                                {SEM_ACTIVE_WRITER, 0, 0},
                                {SEM_ACTIVE_READERS, 1, 0},
                                {SEM_READERS_QUEUE, -1, 0} };
struct sembuf stop_read[1] = { {SEM_ACTIVE_READERS, -1, 0} };
struct sembuf start_write[5] = {{SEM_WRITERS_QUEUE, 1, 0}, 
                                {SEM_ACTIVE_WRITER, 0, 0},
                                {SEM_ACTIVE_READERS, 0, 0},
                                {SEM_ACTIVE_WRITER, 1, 0},
                                {SEM_WRITERS_QUEUE, -1, 0} };
struct sembuf stop_write[1] = { {SEM_ACTIVE_WRITER, -1, 0} };

int flag = 1;
void sig_handler(int signum) {
  printf("%d catch sig %d\n", getpid(), signum);
  flag = 0;
}

void reader(int semfd, char *storage) {
  while(flag) {
    if (semop(semfd, start_read, 5) == -1) {
      perror("semop");
      exit(1);
    }
    printf("Reader %d - %c\n", getpid(), *storage);
    if (semop(semfd, stop_read, 1) == -1) {
      perror("semop");
      exit(1);
    }
  }
}

void writer(int semfd, char *storage)
{
  while(flag) {
    if (semop(semfd, start_write, 5) == -1) {
      perror("semop");
      exit(1);
    }
    (*storage)++;
    if (*storage > 'z')
      *storage = 'a';
    printf("Writer %d - %c\n", getpid(), *storage);
    if (semop(semfd, stop_write, 1) == -1) {
      perror("semop");
      exit(1);
    }
  }
}

int main()
{
  int shmfd, semfd, status;
  char *addr;
  pid_t pids[6];
  pid_t w_pid;
  key_t semkey, shmkey;
  int perms = S_IRWXU | S_IRWXG | S_IRWXO;
  if (signal(SIGINT, sig_handler) == SIG_ERR) {
    perror("signal");
    exit(1);
  }
  if (signal(SIGALRM, sig_handler) == SIG_ERR) {
    perror("signal");
    exit(1);
  }
  shmkey = ftok("./key.txt", 1);
  if (shmkey == -1) {
    perror("ftok");
    exit(1);
  }
  shmfd = shmget(shmkey, sizeof(char), IPC_CREAT | perms);
  if (shmfd == -1) {
    perror("shmget");
    exit(1);
  }
  addr = (char *)shmat(shmfd, 0, 0);
  if (addr == (char *)-1) {
    perror("shmat");
    exit(1);
  }
  *addr = 'a';
  semkey = ftok("./key.txt", 1);
  if (semkey == -1) {
    perror("semkey");
    exit(1);
  }
  semfd = semget(semkey, 4, IPC_CREAT | perms);
  if (semfd == -1) {
    perror("semget");
    exit(1);
  }
  if (semctl(semfd, SEM_ACTIVE_READERS, SETVAL, 0) == -1) {
    perror("semctl");
    exit(1);
  }
  if (semctl(semfd, SEM_ACTIVE_WRITER, SETVAL, 0) == -1) {
    perror("semctl");
    exit(1);
  }
  if (semctl(semfd, SEM_READERS_QUEUE, SETVAL, 0) == -1) {
    perror("semctl");
    exit(1);
  }
  if (semctl(semfd, SEM_WRITERS_QUEUE, SETVAL, 0) == -1) {
    perror("semctl");
    exit(1);
  }
  for (int i = 0; i < 6; i++) {
    if ((pids[i] = fork()) == -1) {
      perror("fork");
      exit(1);
    }
    else if (pids[i] == 0) {
      ualarm(5000, 0);
      if (i % 2)
        writer(semfd, addr);
      else
        reader(semfd, addr);
      exit(0);
    }
  }
  for (int i = 0; i < 6; i++) {
    if ((w_pid = wait(&status)) == -1) {
      perror("wait");
      exit(1);
    }
    if (WIFEXITED(status))
      printf("Child (PID: %d) exited with status = %d\n", w_pid, WEXITSTATUS(status));
    else if (WIFSIGNALED(status))
      printf("Child (PID: %d) with (signal %d) killed\n", w_pid, WTERMSIG(status));
    else if (WIFSTOPPED(status))
      printf("Child (PID: %d) with (signal %d) stopped\n", w_pid, WSTOPSIG(status));
  }
  if (shmdt(addr) == -1) {
    perror("shmdt");
    exit(1);
  }
  if (shmctl(shmfd, IPC_RMID, 0) == -1) {
    perror("shmctl");
    exit(1);
  }
  return 0;
}
