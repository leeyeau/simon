#ifndef INDEX_H
#define INDEX_H

#include <stddef.h>

#define MAX_WORD_LENGTH 100

struct Posting
{
    int docID;
    int frequency;
    struct Posting *next;
};

struct Term
{
    char word[MAX_WORD_LENGTH];
    struct Posting *head;
};

int addWord(char word[], int docID);

int addPosting(const char word[], int docID, int frequency);

struct Posting *searchIndex(char word[]);

struct Posting *searchIndexLinear(char word[]);

void freeIndex(void);
int indexTermCount(void);
long indexPostingCount(void);
size_t indexMemoryBytes(void);
const struct Term *indexTermAt(int position);
#endif
