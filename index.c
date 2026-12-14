#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "index.h"

static struct Term *terms = NULL;
static int termCount = 0;
static int termCapacity = 0;
static int *table = NULL;
static size_t tableSize = 0;
static long postingCount = 0;

static unsigned long hashWord(const char *word)
{
    unsigned long hash = 2166136261UL;

    while (*word != '\0') {
        hash ^= (unsigned char)*word++;
        hash *= 16777619UL;
    }
    return hash;
}

static size_t findSlot(const char *word)
{
    size_t slot = hashWord(word) & (tableSize - 1);

    while (table[slot] != 0 && strcmp(terms[table[slot] - 1].word, word) != 0) {
        slot = (slot + 1) & (tableSize - 1);
    }
    return slot;
}

static int growTable(void)
{
    size_t newSize = tableSize == 0 ? 1024 : tableSize * 2;
    int *newTable = calloc(newSize, sizeof *newTable);

    if (newTable == NULL) {
        return 0;
    }
    free(table);
    table = newTable;
    tableSize = newSize;
    for (int i = 0; i < termCount; i++) {
        table[findSlot(terms[i].word)] = i + 1;
    }
    return 1;
}

static int findOrAddTerm(const char *word)
{
    size_t slot;

    if ((size_t)(termCount + 1) * 2 > tableSize && !growTable()) {
        return -1;
    }
    slot = findSlot(word);
    if (table[slot] != 0) {
        return table[slot] - 1;
    }

    if (termCount == termCapacity) {
        int newCapacity = termCapacity == 0 ? 1024 : termCapacity * 2;
        struct Term *newTerms = realloc(terms, (size_t)newCapacity * sizeof *terms);

        if (newTerms == NULL) {
            return -1;
        }
        terms = newTerms;
        termCapacity = newCapacity;
    }
    strcpy(terms[termCount].word, word);
    terms[termCount].head = NULL;
    table[slot] = termCount + 1;
    return termCount++;
}

int addPosting(const char word[], int docID, int frequency)
{
    struct Posting *posting;
    int position;

    if (word == NULL || word[0] == '\0' || strlen(word) >= MAX_WORD_LENGTH
        || docID < 0 || frequency <= 0) {
        return 0;
    }
    posting = malloc(sizeof *posting);
    if (posting == NULL) {
        return 0;
    }
    position = findOrAddTerm(word);
    if (position < 0) {
        free(posting);
        return 0;
    }

    posting->docID = docID;
    posting->frequency = frequency;
    // 把新记录接到链表开头。
    posting->next = terms[position].head;
    terms[position].head = posting;

    postingCount++;
    return 1;
}

int addWord(char word[], int docID)
{
    // 在索引里找这个单词。
    struct Posting *head = searchIndex(word);

    // 同一个单词在同一篇文档里再次出现，次数加 1。
    if (head != NULL && head->docID == docID) {
        if (head->frequency == INT_MAX) {
            return 0;
        }
        head->frequency++;
        return 1;
    }
    return addPosting(word, docID, 1);
}

struct Posting *searchIndex(char word[])
{
    size_t slot;

    if (word == NULL || word[0] == '\0' || tableSize == 0) {
        return NULL;
    }
    slot = findSlot(word);
    return table[slot] == 0 ? NULL : terms[table[slot] - 1].head;
}

struct Posting *searchIndexLinear(char word[])
{
    for (int i = 0; i < termCount; i++) {
        if (strcmp(terms[i].word, word) == 0) {
            return terms[i].head;
        }
    }
    return NULL;
}

void freeIndex(void)
{
    for (int i = 0; i < termCount; i++) {
        struct Posting *current = terms[i].head;

        while (current != NULL) {
            struct Posting *next = current->next;
            free(current);
            current = next;
        }
    }
    free(terms);
    free(table);
    terms = NULL;
    table = NULL;
    termCount = 0;
    termCapacity = 0;
    tableSize = 0;
    postingCount = 0;
}

int indexTermCount(void)
{
    return termCount;
}

long indexPostingCount(void)
{
    return postingCount;
}

size_t indexMemoryBytes(void)
{
    return (size_t)termCapacity * sizeof *terms
         + tableSize * sizeof *table
         + (size_t)postingCount * sizeof(struct Posting);
}

const struct Term *indexTermAt(int position)
{
    if (position < 0 || position >= termCount) {
        return NULL;
    }
    return &terms[position];
}
