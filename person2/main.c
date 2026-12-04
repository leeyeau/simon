#include <stdio.h>
#include "tokenizer.h"

int main(void) {
    char text[] = "Renewable Energy is IMPORTANT!";
    char words[MAX_WORDS][WORD_LEN];
    int counts[MAX_WORDS];
    int total;
    int unique;
    int i;

    printf("Original text: %s\n\n", text);

    total = countTerms(text);
    printf("Total number of terms: %d\n", total);

    total = tokenizeText(text, words);
    printf("Tokens (%d):\n", total);
    for (i = 0; i < total; i++) {
        printf("%d. %s\n", i + 1, words[i]);
    }

    unique = wordFrequency(text, words, counts);
    printf("\nWord frequency (%d unique terms):\n", unique);
    for (i = 0; i < unique; i++) {
        printf("%s: %d\n", words[i], counts[i]);
    }

    return 0;
}
