#include "tokenizer.h"
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

// Name Ideas
// ----
// Gabes Shell
// GaSh
// GSH
// GShell
// Gabastardeemonkey

#define PROMPT "G>> "
#define PROMPT_LEN 4

// ls -al | wc
int prev_read = -1;

int branch(char *input[], char *before_op, char *after_op) {
  printf("branch function call - input: %s, before: %s, after: %s\n", input[0],
         before_op, after_op);

  int p_fd[2];
  int first = (!before_op && after_op);
  int last = (before_op && !after_op);
  int middle = (before_op && after_op);
  int orphan = (!before_op && !after_op);

  if (!last) {
    if (pipe(p_fd)) {
      perror("pipe failed\n");
      return -1;
    };
    // printf("creating pipes\n");
  }

  pid_t pid;
  switch (pid = fork()) {
  case -1:
    perror("fork failed bro\n");
    return -1;
  case 0:
    // printf("from child.\n");
    if (orphan) {
      if (execvp(input[0], input)) {
        perror("exec failed.\n");

        _exit(127);
        return -1;
      };
    }

    if (first) {
      // printf("before dup2 in first exe\n");

      if (p_fd[1] != STDOUT_FILENO) {
        if (dup2(p_fd[1], STDOUT_FILENO) != STDOUT_FILENO) {
          perror("dup failed\n");
          return -1;
        }
        close(p_fd[0]);
        close(p_fd[1]);
      }

      // perror("execing first exe (in standard error)\n");

      if (execvp(input[0], input)) {
        perror("exec failed.\n");

        _exit(127);
        return -1;
      };

      _exit(1);
    }

    if (middle) {
      if (dup2(prev_read, STDIN_FILENO) != STDIN_FILENO) {
        perror("dup failed\n");
        return -1;
      }
      close(prev_read);

      if (dup2(p_fd[1], STDOUT_FILENO) != STDOUT_FILENO) {
        perror("dup failed\n");
        return -1;
      }

      close(p_fd[0]);
      close(p_fd[1]);

      if (execvp(input[0], input)) {
        perror("exec failed.\n");

        _exit(127);
        return -1;
      };

      _exit(1);
    }

    if (last) {
      // printf("p_fd[0] (read end): %d\n", p_fd[0]);

      if (p_fd[0] != STDIN_FILENO) {
        if (dup2(prev_read, STDIN_FILENO) != STDIN_FILENO) {
          perror("dup failed\n");
          return -1;
        }
        close(prev_read);
      }

      // printf("execing second exe\n");

      if (execvp(input[0], input)) {
        perror("exec failed.\n");

        _exit(127);
        return -1;
      };

      _exit(1);
    }
  default:
    // printf("from parent, child pid: %d\n", pid);
    if (orphan) {
      return pid;
    }

    if (prev_read != -1) {
      close(prev_read);
    }

    if (!last) {
      close(p_fd[1]);
      prev_read = p_fd[0];
    }

    return pid;
  }
}

int main() {

  // Goal
  // prompt, read tokens, parse tokens, run the programs requested
  // it will support pipes, i/o redirection, a few essential built in tokens

  while (1) {

    char buf[BUFSIZ];
    Token t_buffer[32] = {0};

    write(STDOUT_FILENO, PROMPT, PROMPT_LEN);

    int bytes_read = read(STDIN_FILENO, buf, BUFSIZ - 1);
    if (bytes_read < 0) {
      perror("Read failed\n");
      return 1;
    }
    buf[bytes_read] = 0;

    int token_count = tokenize(buf, t_buffer);

    // ls -al | wc
    char *strings[32] = {0};
    int ops[16] = {0};
    int ops_index = 0;
    for (int i = 0; i < token_count; i++) {
      if (t_buffer[i].type == OP_T) {
        ops[ops_index++] = i;
      }
      strings[i] = t_buffer[i].literal;
    }

    if (!ops_index) {
      waitpid(branch(strings, NULL, NULL), NULL, 0);
      continue;
    }

    // ls -al | wc
    for (int i = 0; i <= ops_index; i++) {

      char *temp[32] = {0};

      if (i == 0) {
        for (int j = 0; j < ops[i]; j++) {
          temp[j] = t_buffer[j].literal;
        }

        // printf("temp[j]: 1:%s, 2:%s, 3:%s, 4:%s\n", temp[0], temp[1],
        // temp[2], temp[3]);

        waitpid(branch(temp, NULL, t_buffer[ops[i]].literal), NULL, 0);

        // printf("ops[i] = %s\n", t_buffer[ops[i]].literal);

        continue;
      }

      if (!ops[i]) {
        for (int j = 0; j + ops[i - 1] < token_count; j++) {
          temp[j] = t_buffer[j + ops[i - 1] + 1].literal;
        }

        // printf("last loop temp: 1:%s, 2:%s, 3:%s, 4:%s\n", temp[0], temp[1],
        //        temp[2], temp[3]);

        waitpid(branch(temp, t_buffer[ops[i - 1]].literal, NULL), NULL, 0);

        continue;
      }

      for (int j = 0; j + ops[i - 1] < ops[i] - 1; j++) {
        temp[j] = t_buffer[j + ops[i - 1] + 1].literal;
      }

      // printf("loop temp: 1:%s, 2:%s, 3:%s, 4:%s\n", temp[0], temp[1],
      // temp[2],
      //        temp[3]);

      waitpid(
          branch(temp, t_buffer[ops[i - 1]].literal, t_buffer[ops[i]].literal),
          NULL, 0);

      // printf("ops[i-1] = %s and then ops[i] = %s\n",
      // t_buffer[ops[i - 1]].literal, t_buffer[ops[i]].literal);
    }
    wait(NULL);

    // int pipe_pos = 0;
    // for (int i = 0; i < token_count; i++) {
    //   pid_t f_pid = -1;
    //   if (t_buffer[i].type == EXE_T) {
    //     f_pid = fork();
    //   }
    //
    //   if (t_buffer[i].type == OP_T) {
    //     pipe_pos = i;
    //     continue;
    //   }
    //
    //   if (f_pid == 0) {
    //     if (pipe_pos) {
    //       char *strings[token_count - pipe_pos];
    //       for (int j = pipe_pos + 1; j < token_count; j++) {
    //         if (t_buffer[j].type == OP_T) {
    //           strings[j] = NULL;
    //           break;
    //         }
    //         strings[j] = t_buffer[j].literal;
    //       }
    //
    //       if (!execvp(strings[0], strings)) {
    //         perror("exec failed\n");
    //         return 1;
    //       }
    //     } else {
    //
    //       char *strings[token_count];
    //       for (int j = 0; j < token_count; j++) {
    //         if (t_buffer[j].type == OP_T) {
    //           strings[j] = NULL;
    //           break;
    //         }
    //         strings[j] = t_buffer[j].literal;
    //       }
    //
    //       if (!execvp(strings[0], strings)) {
    //         perror("exec failed\n");
    //         return 1;
    //       }
    //     }
    //   }
    //   wait(NULL);
    // }

    // int pipe_fd[2];
    // if (pipe != 0) {
    //   int pipe_status = pipe(pipe_fd);
    //   if (pipe_status == -1) {
    //     perror("pipe failed\n");
    //     return 1;
    //   }
    // }
    //
    // pid_t first_child_pid = fork();
    // if (first_child_pid < 0) {
    //   perror("first fork failed\n");
    //   return 1;
    // }
    //
    // if (first_child_pid == 0) {
    //   if (pipe != 0) {
    //     close(pipe_fd[0]);
    //
    //     if (pipe_fd[1] != STDOUT_FILENO) {
    //       if (dup2(pipe_fd[1], STDOUT_FILENO) != STDOUT_FILENO) {
    //         perror("dup failed on first child\n");
    //         return 1;
    //       }
    //       close(pipe_fd[1]);
    //     }
    //
    // int exec_status = execvp(tokens[0], tokens[0], NULL);
    //     if (exec_status == -1) {
    //       perror("exec failed\n");
    //       return 1;
    //     }
    //     _exit(127);
    //   } else {
    //     int exec_status = execlp(tokens[0], tokens[0], tokens[1], NULL);
    //     if (exec_status == -1) {
    //       perror("exec failed\n");
    //       return 1;
    //     }
    //   }
    // }
    //
    // pid_t second_child_pid = -1;
    // if (pipe != 0) {
    //   second_child_pid = fork();
    //   if (second_child_pid < 0) {
    //     perror("Second fork failed bro\n");
    //     return 1;
    //   }
    // }
    //
    // if (second_child_pid == 0) {
    //   close(pipe_fd[1]);
    //
    //   if (pipe_fd[0] != STDIN_FILENO) {
    //     int dup_fd = dup2(pipe_fd[0], STDIN_FILENO);
    //     if (dup_fd == -1) {
    //       perror("dup failed on first child\n");
    //       return 1;
    //     }
    //     close(pipe_fd[0]);
    //   }
    //
    //   int exec_status = execlp(tokens[2], tokens[2], tokens[3], NULL);
    //   if (exec_status == -1) {
    //     perror("exec failed");
    //     return 1;
    //   }
    //
    //   _exit(127);
    // }
    // if (pipe_fd[0] != 0) {
    //   close(pipe_fd[0]);
    //   close(pipe_fd[1]);
    // }
    //
    // waitpid(first_child_pid, NULL, 0);
    // waitpid(second_child_pid, NULL, 0);

    // for (int i = 0; i < token_count; i++) {
    //   char *type = 0;
    //   switch (t_buffer[i].type) {
    //   case EXE_T:
    //     type = "exe";
    //     break;
    //   case ARG_T:
    //     type = "arg";
    //     break;
    //   case OP_T:
    //     type = "op";
    //     break;
    //   case QUOTE_T:
    //     type = "quote";
    //     break;
    //   }
    //   printf("--Token %d--\nType: %s\nLiteral: %s\n\n", i, type,
    //          t_buffer[i].literal);
    // }
  }
  return 0;
}
