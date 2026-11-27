enum TokenType {
  EXE_T,
  ARG_T,
  OP_T,
  QUOTE_T,
};

typedef struct {
  enum TokenType type;
  char *literal;
} Token;

int tokenize(char *input, Token *out);
