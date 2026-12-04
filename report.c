
#include <stdio.h>
#include <string.h>

#include "report.h"
#include "stats.h"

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

    fprintf(out, "%-5s %-7s %7s  %s\n", "Rank", "DocID", "Score", "File");
    for (i = 0; i < shown; i++) {
        fprintf(out, "%-5d %-7d %7d  %s\n",
                i + 1,
                app->results[i].docID,
                app->results[i].score,
                docName(app, app->results[i].docID));
    }
}
