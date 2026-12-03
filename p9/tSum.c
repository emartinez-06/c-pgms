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
  char **filename;
  sem_t *semaphore;
  int *sum, n, m;
} args;

void *worker(void *params) {
  /* calculates [n, m) sum */
  args *job = params;
  int fd, i, val;
  *job->sum = 0;

  fd = open(*job->filename, O_RDONLY);
  lseek(fd, job->n * sizeof(int), SEEK_SET);
  for (i = job->n; i < job->m; ++i) {
    read(fd, &val, sizeof(int));
    *job->sum += val;
  }

  close(fd);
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
  int sums[num_children];
  sem_t semaphore;

  sem_init(&semaphore, 0, 1);

  for (i = 0; i < num_children; i++) {
    int ret;
    jobs[i] = (args){
        .filename = &filename,
        .semaphore = &semaphore,
        .sum = &sums[i],
        .n = next,
        .m = next + base + (i < extra),
    };
    next = jobs[i].m;

    ret = pthread_create(&cids[i], NULL, worker, &jobs[i]);
  }

  for (j = 0; j < num_children; j++) {
    pthread_join(cids[j], NULL);
    sem_wait(jobs[j].semaphore);
    tsum += *jobs[j].sum;
    sem_post(jobs[j].semaphore);
  }

  printf("tsum: %d\n", tsum);

  exit(EXIT_SUCCESS);
}
