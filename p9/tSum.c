/*
 * File: tSum.c
 * Author: Erick Martinez
 * Instructor: Prof. Aars
 * Course: CSI 3336
 * Assignment: Project 9
 *
 * Sum binary integers in parallel using worker threads.
 */

#include <errno.h>  /* errno */
#include <fcntl.h>  /* open(), O_MACROS */
#include <limits.h> /* INT_MAX */
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>    /* sscanf() */
#include <stdlib.h>   /* EXIT_MACROS, strtol() */
#include <sys/stat.h> /* stat() */
#include <unistd.h>   /* pipe(), read(), close(), lseek(), write() */

typedef struct args {
  char **filename;
  sem_t *semaphore;
  int *sum, n, m;
} args;

/*
 * worker sums the integers in its assigned range [n, m).
 * Stores the subtotal in the job's result slot and returns NULL.
 */
void *worker(void *params) {
  args *job = params;
  int fd, i, val;
  int local_sum;
  local_sum = 0;

  fd = open(*job->filename, O_RDONLY);
  if (fd == -1) {
    perror("open");
    exit(EXIT_FAILURE);
  }
  if (lseek(fd, job->n * sizeof(int), SEEK_SET) == -1) {
    perror("lseek");
    exit(EXIT_FAILURE);
  }
  for (i = job->n; i < job->m; ++i) {
    if (read(fd, &val, sizeof(int)) != sizeof(int)) {
      const char msg[] = "Could not read an integer\n";
      write(STDERR_FILENO, msg, sizeof(msg) - 1);
      exit(EXIT_FAILURE);
    }
    local_sum += val;
  }

  while (sem_wait(job->semaphore) == -1) {
    if (errno != EINTR) {
      perror("sem_wait");
      exit(EXIT_FAILURE);
    }
  }
  *job->sum += local_sum;
  if (sem_post(job->semaphore) == -1) {
    perror("sem_post");
    exit(EXIT_FAILURE);
  }

  if (close(fd) == -1) {
    perror("close");
    exit(EXIT_FAILURE);
  }
  return NULL;
}

/*
 * main reads the filename and thread count from the command line.
 * Divides the file among the threads, joins them, and prints the total.
 * Exits with EXIT_SUCCESS or EXIT_FAILURE.
 */
int main(int argc, char *argv[]) {
  if (argc != 3) {
    const char msg[] = "Usage: tSum <filename> <threads>\n";
    write(STDERR_FILENO, msg, sizeof(msg) - 1);
    exit(EXIT_FAILURE);
  }
  char *filename;
  int num_children, count, base, extra, next, i, j, tsum;
  struct stat file_info;

  filename = argv[1];
  char *end;
  long val;
  errno = 0;
  val = strtol(argv[2], &end, 10);
  if (errno == ERANGE || val < 1 || val > INT_MAX) {
    const char msg[] = "Invalid thread count\n";
    write(STDERR_FILENO, msg, sizeof(msg) - 1);
    exit(EXIT_FAILURE);
  }
  num_children = (int)val;
  if (stat(filename, &file_info) == -1) {
    perror("stat()");
    exit(EXIT_FAILURE);
  }

  count = file_info.st_size / sizeof(int);
  base = count / num_children;
  extra = count % num_children;
  next = 0, tsum = 0;

  if (num_children > count) {
    char msg[] =
        "User a smaller num_children: tsum [filename] [ num_children]\n";
    write(STDERR_FILENO, msg, sizeof(msg) - 1);
    exit(EXIT_FAILURE);
  }

  pthread_t *cids = malloc((size_t)num_children * sizeof(*cids));
  args *jobs = malloc((size_t)num_children * sizeof(*jobs));
  int *total = malloc(sizeof(*total));
  sem_t *semaphore = malloc(sizeof(*semaphore));

  if (cids == NULL || jobs == NULL || total == NULL || semaphore == NULL) {
    perror("malloc");
    exit(EXIT_FAILURE);
  }
  if (sem_init(semaphore, 0, 1) == -1) {
    perror("sem_init");
    exit(EXIT_FAILURE);
  }
  *total = 0;

  for (i = 0; i < num_children; i++) {
    jobs[i] = (args){
        .filename = &filename,
        .semaphore = semaphore,
        .sum = total,
        .n = next,
        .m = next + base + (i < extra),
    };
    next = jobs[i].m;

    if (pthread_create(&cids[i], NULL, worker, &jobs[i]) != 0) {
      const char msg[] = "pthread_create failed\n";
      write(STDERR_FILENO, msg, sizeof(msg) - 1);
      exit(EXIT_FAILURE);
    }
  }

  for (j = 0; j < num_children; j++) {
    if (pthread_join(cids[j], NULL) != 0) {
      const char msg[] = "pthread_join failed\n";
      write(STDERR_FILENO, msg, sizeof(msg) - 1);
      exit(EXIT_FAILURE);
    }
  }
  tsum = *total;
  if (sem_destroy(semaphore) == -1) {
    perror("sem_destroy");
    exit(EXIT_FAILURE);
  }
  free(semaphore);
  free(total);
  free(jobs);
  free(cids);

  char digits[32];
  int start = 32;
  long long value = tsum;

  if (value < 0) {
    value = -value;
  }

  digits[--start] = '\n';
  do {
    digits[--start] = '0' + value % 10;
    value /= 10;
  } while (value > 0);

  if (tsum < 0) {
    digits[--start] = '-';
  }

  write(STDOUT_FILENO, "tSum: ", 6);
  write(STDOUT_FILENO, digits + start, 32 - start);

  exit(EXIT_SUCCESS);
}
