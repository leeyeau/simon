#ifndef PERSIST_H
#define PERSIST_H

#include "app.h"

int saveIndex(const AppState *app, const char *path);
int loadIndex(const AppState *app, const char *path);

#endif
