/*
 * File: pSum.c
 * Author: Erick Martinez
 * Instructor: Prof. Aars
 * Course: CSI 3336
 * Assignment: Project 8
 * Due date: 11/22/2026
 *
 * Sum binary integers in parallel using one pipe per child.
 */

#include <stdio.h>     /* fprintf(), fopen(), fseek() */
#include <stdlib.h>    /* EXIT_MACROS */
#include <sys/stat.h>  /* stat() */
#include <sys/types.h> /* pid_t */
#include <sys/wait.h>  /* waitpid() */
#include <unistd.h>    /* pipe(), read(), write() */

/*
 * main reads the filename and child count from the command line.
 * Prints the total and returns EXIT_SUCCESS or EXIT_FAILURE.
 */
int main(int argc, char *argv[]) {
  if (argc != 3) {
    fprintf(stderr, "Usage: %s [filename] [num_children]\n", argv[0]);
    exit(EXIT_FAILURE);
  }
  char *filename;
  int base, extra, next, count, i, j, num_children, psum;
  struct stat file_info;

  filename = argv[1];
  sscanf(argv[2], "%d", &num_children);
  stat(filename, &file_info);
  /* Convert the file size in bytes to the number of binary integers. */
  count = file_info.st_size / sizeof(int);

  pid_t c_pids[num_children], w;
  int fds[num_children][2];

  /* Each child must have at least one integer to sum. */
  if (num_children > count) {
    fprintf(stderr,
            "Use a smaller num_children: %s [filename] [num_children]\n",
            argv[0]);
    exit(EXIT_FAILURE);
  }

  base = count / num_children;
  extra = count % num_children;
  next = 0, psum = 0;

  for (i = 0; i < num_children; i++) {
    int id, n, m;
    if (pipe(fds[i]) == -1) {
      perror("pipe()");
      exit(EXIT_FAILURE);
    }
    /* The first extra children each get one more integer. */
    n = next;
    m = n + base;
    if (i < extra) {
      m++;
    }
    next = m;

    id = c_pids[i] = fork();
    if (id == -1) {
      perror("fork");
      exit(EXIT_FAILURE);
    }
    if (id == 0) {
      close(fds[i][0]);
      FILE *fp;
      int subtotal, k;
      subtotal = 0;
      /* Open the file in the child so it has its own file position. */
      fp = fopen(filename, "rb");
      fseek(fp, n * sizeof(int), SEEK_SET);
      for (k = n; k < m; k++) {
        int val;
        fread(&val, sizeof(val), 1, fp);
        subtotal += val;
      }
      fclose(fp);
      write(fds[i][1], &subtotal, sizeof(subtotal));
      close(fds[i][1]);
      exit(EXIT_SUCCESS);
    }
    close(fds[i][1]);
  }

  /* Collect each subtotal and verify that its child exited successfully. */
  for (j = 0; j < num_children; j++) {
    int status, subtotal;
    ssize_t read_bytes;
    subtotal = 0;
    read_bytes = read(fds[j][0], &subtotal, sizeof(subtotal));
    close(fds[j][0]);
    w = waitpid(c_pids[j], &status, 0);

    if (w == -1) {
      perror("waitpid");
      exit(EXIT_FAILURE);
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS ||
        read_bytes != sizeof(subtotal)) {
      fprintf(stderr, "Could not get subtotal from child %d\n", j);
      exit(EXIT_FAILURE);
    }

    psum += subtotal;
  }

  printf("%d\n", psum);
  return (EXIT_SUCCESS);
}
