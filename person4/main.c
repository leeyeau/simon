#include <stdio.h>
#include "search.h"
#include "index.h"
#include "tokenizer.h"

int main(void)
{
    int scores[10];
    int docIDs[10];
    char query[] = "Apple banana";
    char words[100][32];

    addWord("apple", 1);
    addWord("apple", 1);
    addWord("banana", 1);
    addWord("banana", 2);
    addWord("apple", 3);

    int termCount = tokenizeText(query, words);
    int count = searchDocuments(words, termCount, scores, docIDs, 10);
    sortResults(scores, docIDs, count);
    displayResults(scores, docIDs, count, 3);

    freeIndex();
    return 0;
}
