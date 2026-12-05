#ifdef SD_PROC_IMPL
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#define _(x) ((void)(x))

typedef struct {
  int fd;
  int proc_id;
  int proc_count;
  void *user_data;
} SdContext;
typedef void (*sd_proc_work)(SdContext ctx);
typedef void (*sd_proc_join)(SdContext ctx, int read_fd, void *acc);

void sd_join_sum(SdContext ctx, int fd, void *acc) {
  _(ctx);
  int *t_acc = (int *)acc;
  int result;
  read(fd, &result, sizeof(int));
  (*t_acc) += result;
}

/// `work_fn` can write non uniformly sized messages.
/// A protocol must then be implemented by `work_fn` and `join_fn`
/// in order to handle variable length data.
///
/// For instance:
/// ```
/// typedef struct {
///     int len;
///     int elem_size;
///     void* data;
/// } Message;
/// ```
/// `join_fn` then reads two `int` (`len` and `elem_size`) and proceeds
/// to read the remaining data from the file descriptor (`len * elem_size`
/// bytes).
void *sd_proc_launch(sd_proc_work work_fn, int proc_count, void *user_data,
                     sd_proc_join join_fn, void *acc) {
  pid_t *pids = (int *)malloc(proc_count * sizeof(int));
  if (!pids) {
    return NULL;
  }

  int fds[2];
  if (pipe(fds) == -1) {
    free(pids);
    return NULL;
  }

  for (int i = 0; i < proc_count; i++) {
    pid_t pid;
    switch ((pid = fork())) {
    case -1:
      close(fds[0]);
      close(fds[1]);
      for (int j = 0; j < i; j++) {
        kill(pids[j], SIGTERM);
      }
      for (int j = 0; j < i; j++) {
        waitpid(pids[j], NULL, 0);
      }
      free(pids);
      return NULL;
    case 0: {
      // child
      close(fds[0]);
      SdContext ctx = {.fd = fds[1],
                       .proc_id = i,
                       .proc_count = proc_count,
                       .user_data = user_data};
      work_fn(ctx);
      close(fds[1]);
      _exit(0);
    }
    default:
      // parent
      pids[i] = pid;
    }
  }

  close(fds[1]);
  for (int i = 0; i < proc_count; i++) {
    SdContext ctx = {.fd = fds[0],
                     .proc_id = i,
                     .proc_count = proc_count,
                     .user_data = user_data};
    join_fn(ctx, fds[0], acc);
    waitpid(pids[i], NULL, 0);
  }
  close(fds[0]);
  free(pids);
  return acc;
}

#endif
