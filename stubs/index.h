
#ifndef INDEX_H
#define INDEX_H

#include "document.h"

typedef struct Posting {
    int docID;
    int frequency;
    struct Posting *next;
} Posting;

typedef struct Term {
    char word[100];
    Posting *postings;
    struct Term *next;
} Term;


Term *buildIndex(const DocumentCollection *documents);

void freeIndex(Term *head);

#endif
