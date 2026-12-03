/*
 * author: erick martinez
 *
 *
 *
 * Date Modified: 12/3/2026:
 *  - created file
 */
#include <fcntl.h> /* open(), O_MACROS */
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>    /* sscanf() */
#include <stdlib.h>   /* EXIT_MACROS */
#include <sys/stat.h> /* stat() */
#include <unistd.h>   /* pipe(), read(), close(), lseek(), write() */

typedef struct args {
  char *filename;
  sem_t *semaphore;
  int *sum, n, m;
} args;

void *worker(void *params) {
  args *job = params;
  return NULL;
}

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

  pthread_t cids[num_children];
  args jobs[num_children];
  sem_t semaphore;

  sem_init(&semaphore, 0, 1);
  for (i = 0; i < num_children; i++) {
    int sum, rc;
    jobs[i] = (args){
        .filename = filename,
        .semaphore = &semaphore,
        .sum = &sum,
        .n = next,
        .m = next + base + (i < extra),
    };
    next = jobs[i].m;

    rc = pthread_create(&cids[i], NULL, worker, &jobs[i]);
  }

  exit(EXIT_SUCCESS);
}
