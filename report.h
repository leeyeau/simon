
#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include "app.h"


void writeResultsTable(FILE *out, const AppState *app, int limit);


int saveReport(const AppState *app, const char *txtPath, const char *csvPath);

#endif
