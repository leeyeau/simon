#include <stdio.h>

#include "persist.h"

int saveIndex(const AppState *app, const char *path)
{
    FILE *fp = fopen(path, "wb");

    if (fp == NULL) {
        return 0;
    }
    fprintf(fp, "SIMONIDX 1 %lu %lu %d\n",
            (unsigned long)app->documents.count,
            (unsigned long)app->documents.total_words,
            indexTermCount());

    for (int i = 0; i < indexTermCount(); i++) {
        const struct Term *t = indexTermAt(i);
        int postings = 0;

        for (const struct Posting *p = t->head; p != NULL; p = p->next) {
            postings++;
        }
        fprintf(fp, "%s %d", t->word, postings);
        for (const struct Posting *p = t->head; p != NULL; p = p->next) {
            fprintf(fp, " %d %d", p->docID, p->frequency);
        }
        fputc('\n', fp);
    }

    int failed = ferror(fp);
    if (fclose(fp) != 0) {
        failed = 1;
    }
    return !failed;
}

static int loadTerm(FILE *fp, unsigned long documents)
{
    char word[MAX_WORD_LENGTH];
    int postings;

    if (fscanf(fp, "%99s %d", word, &postings) != 2
        || postings < 1 || (unsigned long)postings > documents) {
        return 0;
    }
    for (int i = 0; i < postings; i++) {
        int docID;
        int frequency;

        if (fscanf(fp, "%d %d", &docID, &frequency) != 2
            || docID < 1 || (unsigned long)docID > documents
            || !addPosting(word, docID, frequency)) {
            return 0;
        }
    }
    return 1;
}

int loadIndex(const AppState *app, const char *path)
{
    unsigned long documents;
    unsigned long words;
    int terms;
    FILE *fp = fopen(path, "rb");

    if (fp == NULL) {
        printf("Cannot open %s.\n", path);
        return 0;
    }
    if (fscanf(fp, "SIMONIDX 1 %lu %lu %d", &documents, &words, &terms) != 3
        || terms < 0) {
        printf("%s is not a saved index.\n", path);
        fclose(fp);
        return 0;
    }
    if (documents != (unsigned long)app->documents.count
        || words != (unsigned long)app->documents.total_words) {
        printf("This index was saved from a different document collection.\n");
        fclose(fp);
        return 0;
    }

    freeIndex();
    for (int i = 0; i < terms; i++) {
        if (!loadTerm(fp, documents)) {
            printf("%s is damaged or incomplete.\n", path);
            freeIndex();
            fclose(fp);
            return 0;
        }
    }
    fclose(fp);
    return 1;
}
