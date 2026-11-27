#include "tokenizer.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>

// The idiomatic way to write this would be
// int tokenize(struct Token* out, size_t out_len)
// and then let the caller provide a buffer
// that the tokenize function fills
// the int returned will be signaling an error
//
// Length of array returned if successful, -1 if not

typedef struct {
  bool in_token;
  bool is_exe;
  bool in_singleq;
  bool in_doubleq;
} Status;

int tokenize(char input[], Token tokens[]) {
  Status status = {0};
  int token_count = 0;
  int input_len = 0;

  for (; input[input_len]; input_len++)
    ;

  for (int i = 0; i < input_len; i++) {

    if (input[i] == '\"') {
      if (status.in_singleq) {
        continue;
      }
      if (status.in_doubleq) {
        status.in_doubleq = 0;
        input[i] = 0;
        continue;
      }
      status.in_doubleq = 1;
      input[i] = 0;
      tokens[token_count++] =
          (Token){.type = QUOTE_T, .literal = &input[i + 1]};
      continue;
    }

    if (input[i] == '\'') {
      if (status.in_doubleq) {
        continue;
      }
      if (status.in_singleq) {
        status.in_singleq = 0;
        input[i] = 0;
        continue;
      }
      status.in_singleq = 1;
      input[i] = 0;
      tokens[token_count++] =
          (Token){.type = QUOTE_T, .literal = &input[i + 1]};
      continue;
    }

    if (status.in_doubleq || status.in_singleq) {
      continue;
    }

    if (input[i] == ' ') {
      input[i] = 0;
      status.is_exe = 0;
      status.in_token = 0;
      continue;
    }

    if (input[i] == '|') {
      input[i] = 0;
      status.is_exe = 1;
      if ((i + 1 < input_len) && (input[i + 1] == ' ')) {
        i++;
      }
      tokens[token_count++] = (Token){.type = OP_T, .literal = "|"};
      continue;
    }

    if (input[i] == '>') {
      if ((i + 1 < input_len) && (input[i + 1] == '>')) {
        input[i] = 0;
        tokens[token_count++] = (Token){.type = OP_T, .literal = ">>"};
        i++;
        continue;
      }

      input[i] = 0;
      tokens[token_count++] = (Token){.type = OP_T, .literal = ">"};
      continue;
    }

    if (input[i] == '2') {
      if ((i + 1 < input_len) && (input[i + 1] == '>')) {
        input[i] = 0;
        tokens[token_count++] = (Token){.type = OP_T, .literal = "2>"};
        i++;
      }
      continue;
    }

    if (input[i] == '<') {
      if ((i + 1 < input_len) && (input[i + 1] == '<')) {
        input[i] = 0;
        tokens[token_count++] = (Token){.type = OP_T, .literal = "<<"};
        i++;
      }
      continue;
    }

    if (!status.in_token) {
      status.in_token = 1;
      if (status.is_exe || token_count == 0) {
        tokens[token_count++] = (Token){.type = EXE_T, .literal = &input[i]};
        continue;
      }
      tokens[token_count++] = (Token){.type = ARG_T, .literal = &input[i]};
    }
  }
  input[input_len - 1] = 0;

  // ls -al | wc -l
  // ls

  return token_count;
}

// int main() {
//   char input[] = "ls -al | wc -l";
//   Token t_buffer[32] = {0};
//   int length_of_tokens = tokenize(input, t_buffer);
//
//   for (int i = 0; i < length_of_tokens; i++) {
//     char *type = 0;
//     switch (t_buffer[i].type) {
//     case EXE_T:
//       type = "exe";
//       break;
//     case ARG_T:
//       type = "arg";
//       break;
//     case OP_T:
//       type = "op";
//       break;
//     case QUOTE_T:
//       break;
//     }
//     printf("Token %d: t- %s, l- %s\n", i, type, t_buffer[i].literal);
//   }
//   return 0;
// }
