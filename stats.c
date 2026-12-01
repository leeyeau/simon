
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stats.h"
#include "ui.h"

#define ROWS_PER_PAGE 20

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
    free(unique);                    
    fprintf(out, "\n");
}

void showStatistics(const AppState *app)
{
    int choice;

    for (;;) {
        printf("\n--- SHOW STATISTICS ---\n");
        printf(" 1. Collection statistics\n");
        printf(" 2. Per-document statistics\n");
        printf(" 0. Back to main menu\n");
        if (!readIntInRange("Choice: ", 0, 2, &choice) || choice == 0) {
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
        default:
            break;
        }
        pauseForEnter();
        if (inputClosed()) {
            return;
        }
    }
}
