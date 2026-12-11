#ifndef INDEX_H
#define INDEX_H

#define MAX_TERMS 20000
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
struct Posting *searchIndex(char word[]);
void displayPostings(struct Posting *head);
void freeIndex(void);
int indexTermCount(void);
const struct Term *indexTermAt(int position);
#endif
