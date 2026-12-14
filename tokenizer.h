#ifndef TOKENIZER_H
#define TOKENIZER_H

#define MAX_WORDS 100
#define WORD_LEN 32

int nextTextWord(const char **text, char word[WORD_LEN]);
int tokenizeText(char *str, char words[][WORD_LEN]);

#endif // TOKENIZER_H
