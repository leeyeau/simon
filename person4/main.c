#include <stdio.h>
#include "search.h"

int main(void)
{
    int frequencies[3][2] = {{2, 1}, {0, 0}, {1, 2}};
    int scores[3];
    int docIDs[3];
    int termCount = 2;

    int count = searchDocuments(frequencies, scores, docIDs, 3, termCount);

    sortResults(scores, docIDs, count);
    displayResults(scores, docIDs, count, 5);

    return 0;
}
