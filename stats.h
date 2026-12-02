
#ifndef STATS_H
#define STATS_H

#include <stdio.h>
#include "app.h"


const Document *findDocumentById(const DocumentCollection *docs, int id);

int countTerms(const Term *head);

void writeCollectionStats(FILE *out, const AppState *app);

void writeDocumentStats(FILE *out, const AppState *app, int pause);

void writeIndexStats(FILE *out, const AppState *app);

void writeTopTerms(FILE *out, const AppState *app, int n);

void showStatistics(const AppState *app);

#endif
