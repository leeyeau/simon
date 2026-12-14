
#include <stdio.h>
#include <string.h>

#include "report.h"
#include "stats.h"

//file name or unknown
const char *docName(const AppState *app, int docID)
{
    const Document *d = findDocumentById(&app->documents, docID);

    if (d == NULL) {
        return "(unknown)";
    }
    return d->filename;
}

void writeResultsTable(FILE *out, const AppState *app, int limit)
{
    int i;
    int shown = (app->resultCount < limit) ? app->resultCount : limit;

    fprintf(out, "%-5s %-7s %10s  %s\n", "Rank", "DocID", "Score", "File");
    for (i = 0; i < shown; i++) {
        fprintf(out, "%-5d %-7d %10.4f  %s\n",
                i + 1,
                app->results[i].docID,
                app->results[i].score,
                docName(app, app->results[i].docID));
    }
}


void writeCsvField(FILE *out, const char *s)
{
    fputc('"', out);
    while (*s != '\0') {
        if (*s == '"') {
            fputc('"', out);
        }
        fputc(*s, out);
        s++;
    }
    fputc('"', out);
}

int writeTextReport(const AppState *app, const char *path)
{
    FILE *fp = fopen(path, "w");

    if (fp == NULL) {
        return -1;                       
    }

    fprintf(fp, "DOCUMENT SEARCH SYSTEM - REPORT\n\n");
    writeCollectionStats(fp, app);
    writeIndexStats(fp, app);
    writeTopTerms(fp, app, app->topN);

    fprintf(fp, "=== LAST SEARCH ===\n");
    if (app->lastQuery[0] == '\0') {
        fprintf(fp, "No search has been run yet.\n");
    } else {
        fprintf(fp, "Query            : %s\n", app->lastQuery);
        fprintf(fp, "Ranking method   : %s\n", rankingName(app->ranking));
        fprintf(fp, "Results retained : %d\n\n", app->resultCount);
        if (app->resultCount == 0) {
            fprintf(fp, "No documents matched this query.\n");
        } else {
            writeResultsTable(fp, app, app->topN);
        }
    }
    fprintf(fp, "\n");
    writeDocumentStats(fp, app, 0);       

    if (fclose(fp) != 0) {
        return -1;
    }
    return 0;
}

int writeCsvReport(const AppState *app, const char *path)
{
    FILE *fp = fopen(path, "w");
    int i;
    int shown = (app->resultCount < app->topN) ? app->resultCount : app->topN;

    if (fp == NULL) {
        return -1;
    }

    fprintf(fp, "query,rank,doc_id,filename,score\n");
    for (i = 0; i < shown; i++) {
        writeCsvField(fp, app->lastQuery);
        fprintf(fp, ",%d,%d,", i + 1, app->results[i].docID);
        writeCsvField(fp, docName(app, app->results[i].docID));
        fprintf(fp, ",%.4f\n", app->results[i].score);
    }

    if (fclose(fp) != 0) {
        return -1;
    }
    return 0;
}

int saveReport(const AppState *app, const char *txtPath, const char *csvPath)
{
    int result = 0;

    if (writeTextReport(app, txtPath) != 0) {
        printf("  Error: could not write '%s'.\n", txtPath);
        result = -1;
    }
    if (writeCsvReport(app, csvPath) != 0) {
        printf("  Error: could not write '%s'.\n", csvPath);
        result = -1;
    }
    return result;
}
