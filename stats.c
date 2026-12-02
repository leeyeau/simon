#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stats.h"
#include "ui.h"

#define ROWS_PER_PAGE 20
#define MAX_TOP_TERMS 50

typedef struct {
    const char *word;
    int totalFreq;     
    int docFreq;       
} TermStat;

const Document *findDocumentById(const DocumentCollection *docs, int id)
{
    if (docs->items == NULL || id < 1 || (size_t)id > docs->count) {
        return NULL;
    }
    return &docs->items[id - 1];
}

int countTerms(const Term *head)
{
    int n = 0;

    while (head != NULL) {
        n++;
        head = head->next;
    }
    return n;
}

void writeCollectionStats(FILE *out, const AppState *app)
{
    const DocumentCollection *c = &app->documents;
    const Document *shortest = NULL;
    const Document *longest = NULL;
    size_t totalBytes = 0;
    size_t i;

    fprintf(out, "=== COLLECTION STATISTICS ===\n");
    if (!app->documentsLoaded) {
        fprintf(out, "No documents loaded yet (use option 1).\n\n");
        return;
    }

    for (i = 0; i < c->count; i++) {
        const Document *d = &c->items[i];

        totalBytes += d->content_length;
        if (shortest == NULL || d->word_count < shortest->word_count) {
            shortest = d;
        }
        if (longest == NULL || d->word_count > longest->word_count) {
            longest = d;
        }
    }

    fprintf(out, "Documents loaded        : %zu\n", c->count);
    fprintf(out, "Total words             : %zu\n", c->total_words);
    fprintf(out, "Total size              : %zu bytes\n", totalBytes);
    if (c->count > 0) {
        fprintf(out, "Average words per doc   : %.2f\n",
                (double)c->total_words / (double)c->count);
        fprintf(out, "Shortest document       : %s (%zu words)\n",
                shortest->filename, shortest->word_count);
        fprintf(out, "Longest document        : %s (%zu words)\n",
                longest->filename, longest->word_count);
    }
    if (app->indexBuilt) {
        fprintf(out, "Unique terms            : %d\n", countTerms(app->index));
    } else {
        fprintf(out, "Unique terms            : (build the index first)\n");
    }
    fprintf(out, "\n");
}

void writeDocumentStats(FILE *out, const AppState *app, int pause)
{
    const DocumentCollection *c = &app->documents;
    int *unique = NULL;
    const Term *t;
    const Posting *p;
    size_t i;
    char buf[8];

    fprintf(out, "=== PER-DOCUMENT STATISTICS ===\n");
    if (!app->documentsLoaded) {
        fprintf(out, "No documents loaded yet (use option 1).\n\n");
        return;
    }

    if (app->indexBuilt && c->count > 0) {
        unique = malloc(c->count * sizeof(int));
        if (unique != NULL) {
            for (i = 0; i < c->count; i++) {
                unique[i] = 0;
            }
            for (t = app->index; t != NULL; t = t->next) {
                for (p = t->postings; p != NULL; p = p->next) {
                    if (p->docID >= 1 && (size_t)p->docID <= c->count) {
                        unique[p->docID - 1]++;
                    }
                }
            }
        }
    }

    fprintf(out, "%-6s %8s %8s %10s  %s\n", "ID", "Words", "Unique", "Bytes", "File");
    for (i = 0; i < c->count; i++) {
        const Document *d = &c->items[i];

        if (unique != NULL) {
            fprintf(out, "%-6d %8zu %8d %10zu  %s\n",
                    d->id, d->word_count, unique[i], d->content_length, d->filename);
        } else {
            fprintf(out, "%-6d %8zu %8s %10zu  %s\n",
                    d->id, d->word_count, "-", d->content_length, d->filename);
        }

        if (pause && (i + 1) % ROWS_PER_PAGE == 0 && i + 1 < c->count) {
            if (readLine("-- Enter for more, q to stop -- ", buf, sizeof buf) != INPUT_OK
                || buf[0] == 'q' || buf[0] == 'Q') {
                break;
            }
        }
    }
    if (unique == NULL) {
        fprintf(out, "(The Unique column is filled in after the index is built.)\n");
    }
    free(unique);                       /* free(NULL) is safe */
    fprintf(out, "\n");
}

TermStat computeTermStat(const Term *t)
{
    TermStat s;
    const Posting *p;

    s.word = t->word;
    s.totalFreq = 0;
    s.docFreq = 0;
    for (p = t->postings; p != NULL; p = p->next) {
        s.totalFreq += p->frequency;
        s.docFreq++;
    }
    return s;
}

/* 1 if a should come before b in a "most frequent" list. */
int ranksHigher(const TermStat *a, const TermStat *b)
{
    if (a->totalFreq != b->totalFreq) {
        return a->totalFreq > b->totalFreq;
    }
    return strcmp(a->word, b->word) < 0;      /* tie: alphabetical */
}

void writeIndexStats(FILE *out, const AppState *app)
{
    const Term *t;
    int terms = 0;
    long postings = 0;
    int singleDocTerms = 0;
    long memoryBytes;
    TermStat widest;

    fprintf(out, "=== INDEX STATISTICS ===\n");
    if (!app->indexBuilt) {
        fprintf(out, "Index not built yet (use option 2).\n\n");
        return;
    }

    widest.word = "-";
    widest.totalFreq = 0;
    widest.docFreq = 0;

    for (t = app->index; t != NULL; t = t->next) {   /* every term */
        TermStat s = computeTermStat(t);              /* every posting */

        terms++;
        postings += s.docFreq;
        if (s.docFreq == 1) {
            singleDocTerms++;
        }
        if (s.docFreq > widest.docFreq ||
            (s.docFreq == widest.docFreq && strcmp(s.word, widest.word) < 0)) {
            widest = s;
        }
    }

    memoryBytes = (long)terms * (long)sizeof(Term)
                + postings * (long)sizeof(Posting);

    fprintf(out, "Unique terms            : %d\n", terms);
    fprintf(out, "Posting entries         : %ld (term-document pairs)\n", postings);
    if (terms > 0) {
        fprintf(out, "Avg documents per term  : %.2f\n", (double)postings / terms);
        fprintf(out, "Terms in only 1 document: %d (%.1f percent)\n",
                singleDocTerms, 100.0 * singleDocTerms / terms);
        fprintf(out, "Longest posting list    : \"%s\" (%d documents)\n",
                widest.word, widest.docFreq);
    }
    fprintf(out, "Approx. index memory    : %ld bytes\n\n", memoryBytes);
}

void writeTopTerms(FILE *out, const AppState *app, int n)
{
    TermStat top[MAX_TOP_TERMS];
    int filled = 0;
    int i, j;
    const Term *t;

    if (n > MAX_TOP_TERMS) {
        n = MAX_TOP_TERMS;
    }
    fprintf(out, "=== TOP %d MOST FREQUENT TERMS ===\n", n);
    if (!app->indexBuilt) {
        fprintf(out, "Index not built yet (use option 2).\n\n");
        return;
    }

    for (t = app->index; t != NULL; t = t->next) {
        TermStat s = computeTermStat(t);

        /* find where s belongs in the sorted top[] array */
        i = filled;
        while (i > 0 && ranksHigher(&s, &top[i - 1])) {
            i--;
        }
        if (i >= n) {
            continue;                         /* not in the top n */
        }
        /* shift lower entries down one place (the last drops off if full) */
        j = (filled < n) ? filled : n - 1;
        for (; j > i; j--) {
            top[j] = top[j - 1];
        }
        top[i] = s;
        if (filled < n) {
            filled++;
        }
    }

    fprintf(out, "%-5s %-25s %12s %8s\n", "Rank", "Term", "Total freq", "Docs");
    for (i = 0; i < filled; i++) {
        fprintf(out, "%-5d %-25s %12d %8d\n",
                i + 1, top[i].word, top[i].totalFreq, top[i].docFreq);
    }
    fprintf(out, "\n");
}

void showStatistics(const AppState *app)
{
    int choice;

    for (;;) {
        printf("\n--- SHOW STATISTICS ---\n");
        printf(" 1. Collection statistics\n");
        printf(" 2. Per-document statistics\n");
        printf(" 3. Index statistics\n");
        printf(" 4. Most frequent terms\n");
        printf(" 5. Summary (1 + 3 + 4)\n");
        printf(" 0. Back to main menu\n");
        if (!readIntInRange("Choice: ", 0, 5, &choice) || choice == 0) {
            return;
        }
        printf("\n");
        switch (choice) {
        case 1:
            writeCollectionStats(stdout, app);
            break;
        case 2:
            writeDocumentStats(stdout, app, 1);
            break;
        case 3:
            writeIndexStats(stdout, app);
            break;
        case 4:
            writeTopTerms(stdout, app, app->topN);
            break;
        case 5:
            writeCollectionStats(stdout, app);
            writeIndexStats(stdout, app);
            writeTopTerms(stdout, app, app->topN);
            break;
        default:
            break;
        }
        pauseForEnter();
        if (inputClosed()) {
            return;
        }
    }
}
