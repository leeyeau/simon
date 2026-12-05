#include <stdio.h>
#include "search.h"

int calculateScore(int frequencies[], int count)
{
    int score = 0;
    for (int i = 0; i < count; i++)
    {
        score += frequencies[i];
    }
    return score;
}

void sortResults(int scores[], int docIDs[], int count)
{
    for (int i = 0; i < count - 1; i++)
    {
        for (int j = 0; j < count - 1 - i; j++)
        {
            if (scores[j] < scores[j + 1] ||
                (scores[j] == scores[j + 1] &&
                 docIDs[j] > docIDs[j + 1]))
            {
                int temp = scores[j];
                scores[j] = scores[j + 1];
                scores[j + 1] = temp;

                temp = docIDs[j];
                docIDs[j] = docIDs[j + 1];
                docIDs[j + 1] = temp;
            }
        }
    }
}

void displayResults(int scores[], int docIDs[], int count, int topN)
{
    if (count <= 0)
    {
        printf("No matching documents found.\n");
        return;
    }

    if (topN <= 0)
    {
        printf("Top N must be greater than 0.\n");
        return;
    }

    if (topN > count)
    {
        topN = count;
    }

    printf("\nTop %d Search Results:\n", topN);

    for (int i = 0; i < topN; i++)
    {
        printf("%d. Doc %d - Score: %d\n",
               i + 1, docIDs[i], scores[i]);
    }
}

int searchDocuments(int frequencies[][2], int scores[], int docIDs[], int docCount, int termCount)
{
    int count = 0;

    if (termCount <= 0 || termCount > 2)
    {
        return 0;
    }

    for (int i = 0; i < docCount; i++)
    {
        int score = calculateScore(frequencies[i], termCount);

        if (score > 0)
        {
            scores[count] = score;
            docIDs[count] = i + 1;
            count++;
        }
    }

    return count;
}
