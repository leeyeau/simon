#include <stdio.h>
#include "search.h"
#include "index.h"
#include "tokenizer.h"

int main(void)
{
    int scores[10];
    int docIDs[10];
    char query[] = "Apple apple banana";
    char words[MAX_WORDS][WORD_LEN];
    int frequencies[5][2] = {{1, 1}, {1, 0}, {2, 2}, {3, 2}, {2, 2}};
    int limits[] = {3, 5, 10};

    for (int i = 0; i < 5; i++)
    {
        for (int j = 0; j < frequencies[i][0]; j++)
        {
            addWord("apple", i + 1);
        }
        for (int j = 0; j < frequencies[i][1]; j++)
        {
            addWord("banana", i + 1);
        }
    }

    int termCount = tokenizeText(query, words);

    for (int i = 0; i < 3; i++)
    {
        int count = searchDocuments(words, termCount, scores, docIDs, limits[i]);
        sortResults(scores, docIDs, count);
        printf("Requested Top %d\n", limits[i]);
        displayResults(scores, docIDs, count, limits[i]);
    }

    freeIndex();
    return 0;
}
