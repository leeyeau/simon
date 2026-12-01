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
