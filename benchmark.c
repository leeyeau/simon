#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "benchmark.h"
#include "stats.h"

#define LINE_LENGTH 4096
#define METHODS 3
#define MAX_ANSWERS 1024
#define ENTRY_LENGTH 64
#define CONFIGS 4
#define MIN_TICKS (CLOCKS_PER_SEC / 50)

static const char *METHOD_NAMES[METHODS] = {
    "A: linear scan of documents",
    "B: index, linear term lookup",
    "C: index, hash table lookup"
};

static const struct {
    const char *name;
    RankingMethod method;
    int ignoreStopwords;
} CONFIG[CONFIGS] = {
    { "Frequency, all words", RANK_FREQUENCY, 0 },
    { "Frequency, no stopwords", RANK_FREQUENCY, 1 },
    { "TF-IDF, no stopwords", RANK_TFIDF, 1 },
    { "BM25, no stopwords", RANK_BM25, 1 }
};

typedef struct {
    int id;
    char words[MAX_WORDS][WORD_LEN];
    int wordCount;
} Query;

typedef struct {
    double scores[MAX_RESULTS];
    int docIDs[MAX_RESULTS];
    int count;
} Ranking;

typedef struct {
    double p5, p10, r10, r20, rr;
} Quality;

static Query *readQueries(const char *path, int *total)
{
    FILE *fp = fopen(path, "r");
    Query *queries = NULL;
    char line[LINE_LENGTH];
    int count = 0;
    int capacity = 0;

    *total = 0;
    if (fp == NULL) {
        return NULL;
    }
    while (fgets(line, sizeof line, fp) != NULL) {
        char *text;
        long id = strtol(line, &text, 10);

        if (text == line) {
            continue;
        }
        if (count == capacity) {
            int newCapacity = capacity == 0 ? 64 : capacity * 2;
            Query *bigger = realloc(queries, (size_t)newCapacity * sizeof *bigger);

            if (bigger == NULL) {
                break;
            }
            queries = bigger;
            capacity = newCapacity;
        }
        queries[count].id = (int)id;
        queries[count].wordCount = tokenizeText(text, queries[count].words);
        if (queries[count].wordCount > 0) {
            count++;
        }
    }
    fclose(fp);
    *total = count;
    return queries;
}

static int linearScan(const DocumentCollection *docs, RankingMethod method,
                      Query *q, double scores[], int docIDs[])
{
    int maxDocID = (int)docs->count;
    size_t width = (size_t)maxDocID + 1;
    int selected[MAX_WORDS];
    int selectedCount = selectQueryWords(q->words, q->wordCount, 1, selected);
    int *counts = calloc((size_t)selectedCount * width, sizeof *counts);
    double *totals = malloc(width * sizeof *totals);
    int count = 0;

    if (counts != NULL && totals != NULL) {
        for (size_t d = 0; d < docs->count; d++) {
            const char *text = docs->items[d].content;
            char word[WORD_LEN];

            while (nextTextWord(&text, word)) {
                for (int i = 0; i < selectedCount; i++) {
                    if (strcmp(word, q->words[selected[i]]) == 0) {
                        counts[(size_t)i * width + (size_t)docs->items[d].id]++;
                        break;
                    }
                }
            }
        }

        for (int docID = 0; docID <= maxDocID; docID++) {
            totals[docID] = -1.0;
        }
        for (int i = 0; i < selectedCount; i++) {
            const int *row = counts + (size_t)i * width;
            int documentFrequency = 0;

            for (int docID = 1; docID <= maxDocID; docID++) {
                documentFrequency += row[docID] > 0;
            }
            for (int docID = 1; docID <= maxDocID; docID++) {
                if (row[docID] > 0) {
                    addScore(totals, docID,
                             wordScore(method, row[docID], documentFrequency,
                                       docs, docID));
                }
            }
        }
        count = pickTopResults(totals, maxDocID, scores, docIDs, MAX_RESULTS);
    }
    free(counts);
    free(totals);
    return count;
}

static void runMethod(int method, const AppState *app, Query *q, Ranking *out)
{
    if (method == 0) {
        out->count = linearScan(&app->documents, app->ranking, q,
                                out->scores, out->docIDs);
    } else {
        out->count = searchDocuments(
            &app->documents, app->ranking, 1,
            method == 1 ? searchIndexLinear : searchIndex,
            q->words, q->wordCount, out->scores, out->docIDs, MAX_RESULTS);
    }
    sortResults(out->scores, out->docIDs, out->count);
}

static double timeQuery(int method, const AppState *app, Query *q, Ranking *out)
{
    clock_t start = clock();
    clock_t elapsed;
    int runs = 0;

    do {
        runMethod(method, app, q, out);
        runs++;
        elapsed = clock() - start;
    } while (elapsed < MIN_TICKS);

    return 1000.0 * (double)elapsed / CLOCKS_PER_SEC / runs;
}

static double timeLookups(LookupFunction lookup, Query *queries, int count)
{
    clock_t start = clock();
    clock_t elapsed;
    long lookups = 0;
    volatile int found = 0;

    do {
        for (int i = 0; i < count; i++) {
            for (int w = 0; w < queries[i].wordCount; w++) {
                found += lookup(queries[i].words[w]) != NULL;
                lookups++;
            }
        }
        elapsed = clock() - start;
    } while (elapsed < MIN_TICKS * 10);

    return 1000000.0 * (double)elapsed / CLOCKS_PER_SEC / (double)lookups;
}

static int documentNumber(const char *filename)
{
    char *end;
    long number;

    if (!isdigit((unsigned char)filename[0])) {
        return 0;
    }
    number = strtol(filename, &end, 10);
    return strcmp(end, ".txt") == 0 ? (int)number : 0;
}

static int matchesAnswer(const char *entry, const char *filename)
{
    size_t length = strlen(entry);

    if (length > 0 && entry[length - 1] == '/') {
        return strncmp(filename, entry, length) == 0;
    }
    return documentNumber(filename) != 0
        && documentNumber(filename) == atoi(entry);
}

static int isRelevant(char entries[][ENTRY_LENGTH], int count, const char *filename)
{
    for (int i = 0; i < count; i++) {
        if (matchesAnswer(entries[i], filename)) {
            return 1;
        }
    }
    return 0;
}

static int measureQuality(const AppState *app, const char *folder, int queryID,
                          const Ranking *r, Quality *q)
{
    static char entries[MAX_ANSWERS][ENTRY_LENGTH];
    char path[1024];
    char line[128];
    int count = 0;
    int total = 0;
    int folders = 0;
    int hits5 = 0, hits10 = 0, hits20 = 0;

    snprintf(path, sizeof path, "%s/%d.txt", folder, queryID);
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return 0;
    }
    while (fgets(line, sizeof line, fp) != NULL && count < MAX_ANSWERS) {
        int query, rating;
        char entry[ENTRY_LENGTH];

        if (sscanf(line, "%d %63s %d", &query, entry, &rating) == 3
            && rating >= 1) {
            folders += entry[strlen(entry) - 1] == '/';
            strcpy(entries[count++], entry);
        }
    }
    fclose(fp);

    if (folders == 0) {
        total = count;
    } else {
        for (size_t d = 0; d < app->documents.count; d++) {
            total += isRelevant(entries, count, app->documents.items[d].filename);
        }
    }
    if (total == 0) {
        return 0;
    }

    q->rr = 0.0;
    for (int rank = 0; rank < r->count; rank++) {
        const Document *d = findDocumentById(&app->documents, r->docIDs[rank]);

        if (d != NULL && isRelevant(entries, count, d->filename)) {
            hits5 += rank < 5;
            hits10 += rank < 10;
            hits20 += rank < 20;
            if (q->rr == 0.0) {
                q->rr = 1.0 / (rank + 1);
            }
        }
    }
    q->p5 = hits5 / 5.0;
    q->p10 = hits10 / 10.0;
    q->r10 = (double)hits10 / total;
    q->r20 = (double)hits20 / total;
    return 1;
}

static int sameRanking(const Ranking *a, const Ranking *b)
{
    if (a->count != b->count) {
        return 0;
    }
    for (int i = 0; i < a->count; i++) {
        if (a->docIDs[i] != b->docIDs[i] || a->scores[i] != b->scores[i]) {
            return 0;
        }
    }
    return 1;
}

typedef struct {
    double totalMs[METHODS];
    double worstMs[METHODS];
    int worstQuery[METHODS];
    double lookupLinear, lookupHash;
    Quality sum[CONFIGS];
    int judged;
    int mismatches;
    int queries;
} Summary;

static void writeSummary(FILE *out, const AppState *app, const char *queryPath,
                         const Summary *s)
{
    size_t textBytes = 0;

    for (size_t i = 0; i < app->documents.count; i++) {
        textBytes += app->documents.items[i].content_length + 1;
    }

    fprintf(out, "=== BENCHMARK ===\n");
    fprintf(out, "Query file              : %s (%d queries)\n", queryPath, s->queries);
    fprintf(out, "Ranking used for timing : %s\n", rankingName(app->ranking));
    fprintf(out, "Documents               : %lu\n", (unsigned long)app->documents.count);
    fprintf(out, "Total words             : %lu\n", (unsigned long)app->documents.total_words);
    fprintf(out, "Indexed terms           : %d\n", indexTermCount());
    fprintf(out, "Posting entries         : %ld\n", indexPostingCount());
    fprintf(out, "Index memory            : %lu bytes\n", (unsigned long)indexMemoryBytes());
    fprintf(out, "Document text in memory : %lu bytes\n", (unsigned long)textBytes);
    fprintf(out, "Document load time      : %.3f s\n", app->loadSeconds);
    if (app->buildSeconds >= 0) {
        fprintf(out, "Index build time        : %.3f s\n", app->buildSeconds);
        fprintf(out, "Load + build time       : %.3f s\n\n",
                app->loadSeconds + app->buildSeconds);
    } else {
        fprintf(out, "Index build time        : not measured (index read from file)\n\n");
    }

    fprintf(out, "%-30s %12s %12s %10s %12s\n",
            "Method", "Avg ms", "Worst ms", "Query", "Queries/s");
    for (int m = 0; m < METHODS; m++) {
        double average = s->totalMs[m] / s->queries;

        fprintf(out, "%-30s %12.4f %12.4f %10d %12.0f\n", METHOD_NAMES[m],
                average, s->worstMs[m], s->worstQuery[m],
                average > 0 ? 1000.0 / average : 0.0);
    }
    fprintf(out, "Queries where the three rankings differ: %d\n\n", s->mismatches);
    fprintf(out, "Term lookup only: linear %.3f us, hash %.3f us per word\n\n",
            s->lookupLinear, s->lookupHash);

    if (s->judged == 0) {
        fprintf(out, "Quality: not measured (no answer files that match this\n"
                     "collection).\n");
        return;
    }
    fprintf(out, "Quality over %d judged queries (top %d results)\n",
            s->judged, MAX_RESULTS);
    fprintf(out, "%-26s %8s %8s %8s %8s %8s\n",
            "Ranking", "P@5", "P@10", "R@10", "R@20", "MRR");
    for (int c = 0; c < CONFIGS; c++) {
        fprintf(out, "%-26s %8.4f %8.4f %8.4f %8.4f %8.4f\n", CONFIG[c].name,
                s->sum[c].p5 / s->judged, s->sum[c].p10 / s->judged,
                s->sum[c].r10 / s->judged, s->sum[c].r20 / s->judged,
                s->sum[c].rr / s->judged);
    }
}

void runBenchmark(const AppState *app, const char *queryPath,
                  const char *answerFolder)
{
    Summary s = {0};
    int count;
    Query *queries = readQueries(queryPath, &count);

    if (count == 0) {
        printf("Could not read any queries from %s.\n", queryPath);
        free(queries);
        return;
    }
    FILE *csv = fopen("benchmark_queries.csv", "w");
    if (csv != NULL) {
        fprintf(csv, "query,linear_scan_ms,index_linear_ms,index_hash_ms,"
                     "p5,p10,r10,r20,reciprocal_rank\n");
    }

    printf("Running %d queries with %d methods, please wait...\n", count, METHODS);
    s.queries = count;
    for (int i = 0; i < count; i++) {
        Ranking ranking[METHODS];
        double ms[METHODS];

        for (int m = 0; m < METHODS; m++) {
            ms[m] = timeQuery(m, app, &queries[i], &ranking[m]);
            s.totalMs[m] += ms[m];
            if (ms[m] > s.worstMs[m]) {
                s.worstMs[m] = ms[m];
                s.worstQuery[m] = queries[i].id;
            }
        }
        if (!sameRanking(&ranking[0], &ranking[2]) ||
            !sameRanking(&ranking[1], &ranking[2])) {
            s.mismatches++;
        }

        if (csv != NULL) {
            fprintf(csv, "%d,%.4f,%.4f,%.4f", queries[i].id, ms[0], ms[1], ms[2]);
        }
        int judged = 0;
        Quality chosen = {0};
        for (int c = 0; c < CONFIGS; c++) {
            Ranking r;
            Quality quality;

            r.count = searchDocuments(&app->documents, CONFIG[c].method,
                                      CONFIG[c].ignoreStopwords, searchIndex,
                                      queries[i].words, queries[i].wordCount,
                                      r.scores, r.docIDs, MAX_RESULTS);
            sortResults(r.scores, r.docIDs, r.count);
            if (!measureQuality(app, answerFolder, queries[i].id, &r, &quality)) {
                break;
            }
            judged = 1;
            s.sum[c].p5 += quality.p5;
            s.sum[c].p10 += quality.p10;
            s.sum[c].r10 += quality.r10;
            s.sum[c].r20 += quality.r20;
            s.sum[c].rr += quality.rr;
        }
        s.judged += judged;

        if (judged && measureQuality(app, answerFolder, queries[i].id,
                                     &ranking[2], &chosen) && csv != NULL) {
            fprintf(csv, ",%.2f,%.2f,%.4f,%.4f,%.4f\n", chosen.p5,
                    chosen.p10, chosen.r10, chosen.r20, chosen.rr);
        } else if (csv != NULL) {
            fprintf(csv, ",,,,,\n");
        }
    }
    if (csv != NULL) {
        fclose(csv);
    }
    s.lookupLinear = timeLookups(searchIndexLinear, queries, count);
    s.lookupHash = timeLookups(searchIndex, queries, count);

    writeSummary(stdout, app, queryPath, &s);
    FILE *report = fopen("benchmark_results.txt", "w");
    if (report != NULL) {
        writeSummary(report, app, queryPath, &s);
        fclose(report);
        printf("\nSaved benchmark_results.txt and benchmark_queries.csv.\n");
    } else {
        printf("Could not write benchmark_results.txt.\n");
    }
    free(queries);
}
