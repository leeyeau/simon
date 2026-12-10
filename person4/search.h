#ifndef SEARCH_H
#define SEARCH_H

#include "tokenizer.h"

int calculateScore(int frequencies[], int count);
void sortResults(int scores[], int docIDs[], int count);
void displayResults(int scores[], int docIDs[], int count, int topN);
int searchDocuments(char words[][WORD_LEN],
                    int termCount,
                    int scores[],
                    int docIDs[],
                    int maxResults);
                    
#endif // SEARCH_H
