#include <sys/resource.h>
#include <fcntl.h>
#include <syslog.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <sys/stat.h>
#include <syslog.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <syslog.h>

#define DAEMONCONF "/etc/daemon.conf"
#define DAEMONPID "/var/run/daemon.pid"
#define LOCKMODE (S_IRUSR|S_IWUSR|S_IRGRP|S_IROTH)

sigset_t mask;
int conf = 0;

void daemonize(const char *cmd) {
  int i, fd0, fd1, fd2;
  pid_t pid;
  struct rlimit rl;
  struct sigaction sa;
  // Сбросить маску режима создания файла.
  if (umask(0) == -1) {
    perror("umask");
    exit(1);
  }
  // Получить максимально возможный номер дескриптора файла.
  if (getrlimit(RLIMIT_NOFILE, &rl) == -1) {
    perror("getrlimit");
    exit(1);
  }
  // Стать лидером нового сеанса, чтобы утратить управляющий терминал.
  if ((pid = fork()) == -1) {
    perror("fork");
    exit(1);
  }
  else if (pid > 0)
    exit(0);
  if (setsid() == -1) {
    perror("setsid");
    exit(1);
  }
  // Обеспечить невозможность обретения управляющего терминала в будущем.
  sa.sa_handler = SIG_IGN;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  if (sigaction(SIGHUP, &sa, NULL) == -1) {
    perror("sigaction");
    exit(1);
  }
  // Назначить корневой каталог текущим рабочим каталогом, чтобы впоследствии можно было отмонтировать файловую систему.
  if (chdir("/") == -1) {
    perror("chdir");
    exit(1);
  }
  // Закрыть все открытые файловые дескрипторы.
  if (rl.rlim_max == RLIM_INFINITY)
    rl.rlim_max = 1024;
  for (i = 0; i < rl.rlim_max; i++)
    close(i);
  // Присоединить файловые дескрипторы 0, 1 и 2 к /dev/null.
  fd0 = open("/dev/null", O_RDWR);
  fd1 = dup(0);
  fd2 = dup(0);
  // Инициализировать файл журнала.
  openlog(cmd, LOG_CONS, LOG_DAEMON);
  if (fd0 != 0) {
    syslog(LOG_ERR, "не удалось получить файловый дескриптор 0");
    exit(1);
  }
  if (fd1 != 1) {
    syslog(LOG_ERR, "не удалось получить файловый дескриптор 1");
    exit(1);
  }
  if (fd2 != 2) {
    syslog(LOG_ERR, "не удалось получить файловый дескриптор 2");
    exit(1);
  }
}

int already_running(void)
{
  int fd;
  char buf[16];
  struct flock fl;
  fd = open(DAEMONPID, O_CREAT|O_EXCL|O_RDWR, LOCKMODE);
  if (fd == -1) {
    syslog(LOG_ERR, "демон уже выполняется, невозможен повторный запуск");
    exit(1);
  }
  fl.l_type = F_WRLCK;
  fl.l_start = 0;
  fl.l_whence = SEEK_SET;
  fl.l_len = 0;
  if (fcntl(fd, F_SETLK, &fl) == -1) {
    if (errno == EACCES || errno == EAGAIN) {
      close(fd);
      exit(1);
    }
    syslog(LOG_ERR, "невозможно установить блокировку на %s", DAEMONPID);
    exit(1);
  }
  ftruncate(fd, 0);
  sprintf(buf, "%ld", (long)getpid());
  write(fd, buf, strlen(buf) + 1);
  return(0);
}

void reread(void) {
  FILE *fd;
  if ((fd = fopen(DAEMONCONF, "r")) == NULL) {
    syslog(LOG_ERR, "fopen");
    exit(1);
  }
  if (fscanf(fd, "%d", &conf) != 1) {
    syslog(LOG_ERR, "fscanf");
    exit(1);
  }
  if (fclose(fd) == -1) {
    syslog(LOG_ERR, "fclose");
    exit(1);
  }
}

void *thr_fn(void *arg) {
  int err, signo;
  while (1) {
    err = sigwait(&mask, &signo);
    if (err > 0) {
      syslog(LOG_ERR, "sigwait");
      exit(1);
    }
    switch (signo) {
      case SIGHUP:
        syslog(LOG_INFO, "чтение конфигурационного файла");
        reread();
        break;
      case SIGTERM:
        syslog(LOG_INFO, "получен сигнал SIGTERM; выход");
        pthread_exit(0);
      default:
        syslog(LOG_INFO, "получен сигнал %d", signo);
    }
  }
  return(0);
}

int main(int argc, char *argv[]) {
  int err;
  pthread_t tid;
  char *cmd;
  struct sigaction sa;
  long int c_time;
  if ((cmd = strrchr(argv[0], '/')) == NULL)
    cmd = argv[0];
  else
    cmd++;
  // Перейти в режим демона.
  daemonize(cmd);
  // Убедиться, что ранее не была запущена другая копия демона.
  if (already_running()) {
    syslog(LOG_ERR, "демон уже запущен");
    exit(1);
  }
  // Восстановить действие по умолчанию для сигнала SIGHUP и заблокировать все сигналы.
  sa.sa_handler = SIG_DFL;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  if (sigaction(SIGHUP, &sa, NULL) < 0) {
    syslog(LOG_ERR, "sigaction");
    exit(1);
  }
  sigfillset(&mask);
  if ((err = pthread_sigmask(SIG_BLOCK, &mask, NULL)) != 0) { 
    syslog(LOG_ERR, "pthread_sigmask");
    exit(err);
  }
  // Создать поток для обработки SIGHUP и SIGTERM.
  err = pthread_create(&tid, NULL, thr_fn, 0);
  if (err != 0) {
    syslog(LOG_ERR, "pthread_create");
    exit(err);
  }
  // Остальная часть программы-демона.
  while (1) {
    c_time = time(NULL);
    syslog(LOG_INFO, "время: %s", ctime(&c_time));
    sleep(4);
  }
  exit(0);
}
