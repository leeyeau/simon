#include <stdio.h>
#include "search.h"
#include "index.h"

int main(void)
{
    int scores[10];
    int docIDs[10];
    char word[] = "apple";

    addWord("apple", 1);
    addWord("apple", 1);
    addWord("banana", 2);
    addWord("apple", 3);

    int count = searchDocuments(word, scores, docIDs, 10);
    sortResults(scores, docIDs, count);
    displayResults(scores, docIDs, count, 3);

    freeIndex();
    return 0;
}
