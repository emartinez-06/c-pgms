/*
 * author: erick martinez
 *
 *
 *
 * Date Modified: 12/3/2026:
 *  - created file
 */
#include <fcntl.h> /* open(), O_MACROS */
#include <semaphore.h>
#include <stdio.h>    /* sscanf() */
#include <stdlib.h>   /* EXIT_MACROS */
#include <sys/stat.h> /* stat() */
#include <unistd.h>   /* pipe(), read(), close(), lseek(), write() */

typedef struct args {
  sem_t *semaphore;
  int *sum;
} args;

int main(int argc, char *argv[]) {
  char *filename;
  int num_children, count, base, extra, next, i, j, tsum;
  struct stat file_info;

  filename = argv[1];
  sscanf(argv[2], "%d", &num_children);
  stat(filename, &file_info);

  count = file_info.st_size / sizeof(int);
  base = count / num_children;
  extra = count % num_children;
  next = 0, tsum = 0;

  pid_t cpids[num_children], w;
  int fds[num_children][2];

  for (i = 0; i < num_children; ++i) {
    int id, n, m;
    pipe(fds[i]);

    n = next;
    m = n + base;
    if (i < extra) {
      m++;
    }
    next = m;

    switch (cpids[i] = fork()) {
    case -1:
      perror("fork()");
      exit(EXIT_FAILURE);
    case 0:
      close(fds[i][0]);
      int subtotal, k, fd;
      subtotal = 0;

      fd = open(filename, O_RDONLY);
      lseek(fd, n * sizeof(int), SEEK_SET);

      for (k = n; k < m; ++k) {
        int val;
      }
      close(fd);
      write(fds[i][1], &subtotal, sizeof(subtotal));
      close(fds[i][1]);
      exit(EXIT_SUCCESS);
    default:
      close(fds[i][1]);
      break;
    }
  }

  printf("filename: %s\nnumber: %d\n", filename, num_children);
  exit(EXIT_SUCCESS);
}
