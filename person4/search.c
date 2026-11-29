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
