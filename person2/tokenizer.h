#ifndef TOKENIZER_H
#define TOKENIZER_H

#define MAX_TEXT 2048
#define MAX_WORDS 100
#define WORD_LEN 32

void normalizeText(char input[], char output[]);
void removePunctuation(char *str);
int nextTextWord(const char **text, char word[WORD_LEN]);
int tokenizeText(char *str, char words[][WORD_LEN]);
int countTerms(char *str);
int wordFrequency(char *str, char words[][WORD_LEN], int counts[]);

#endif // TOKENIZER_H
