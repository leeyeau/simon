
#ifndef SEARCH_H
#define SEARCH_H

#include "index.h"

#define MAX_RESULTS 100      

typedef struct {
    int docID;
    int score;              
} SearchResult;

int searchDocuments(Term *index, const char *query,
                    SearchResult results[], int maxResults);

#endif
