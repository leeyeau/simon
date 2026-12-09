#ifndef SEARCH_H
#define SEARCH_H

int calculateScore(int frequencies[], int count);
void sortResults(int scores[], int docIDs[], int count);
void displayResults(int scores[], int docIDs[], int count, int topN);
int searchDocuments(char words[][32],
                    int termCount,
                    int scores[],
                    int docIDs[],
                    int maxResults);
                    
#endif // SEARCH_H
