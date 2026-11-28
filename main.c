/*
 * main.c - The menu program the user runs.
 * Person 5 (User Interface, Statistics & Integration)
 *
 * main() owns one AppState and loops: show the menu, read a choice,
 * call one function for that choice. Each option first checks the
 * earlier steps were done (you cannot search before building the index)
 * and prints a clear message instead of crashing.
 *
 * Who provides what:
 *   loadDocuments, freeDocuments ......... Person 1 (document.c)
 *   cleaning up words (inside index/search)  Person 2
 *   buildIndex, freeIndex ................. Person 3 (index.c)
 *   searchDocuments ....................... Person 4 (search.c)
 *   main.c, ui.c, stats.c, report.c ....... Person 5
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "app.h"
#include "ui.h"

#define MIN_DOCS_REQUIRED   50        /* coursework brief, section 4.1 */
#define MIN_WORDS_REQUIRED  100000

void initApp(AppState *app)
{
    app->documents.items = NULL;
    app->documents.count = 0;
    app->documents.total_words = 0;
    app->documentsLoaded = 0;
    app->topN = DEFAULT_TOP_N;
}

/* Free everything before the program ends or a new collection is loaded. */
void cleanupApp(AppState *app)
{
    freeDocuments(&app->documents);
    app->documentsLoaded = 0;
}

void displayMenu(const AppState *app)
{
    printf("\n===== DOCUMENT SEARCH SYSTEM =====\n");
    if (app->documentsLoaded) {
        printf("Documents : %zu loaded\n", app->documents.count);
    } else {
        printf("Documents : not loaded\n");
    }
    printLine();
    printf("1. Load Document Collection\n");
    printf("2. Build Inverted Index\n");
    printf("3. Show Statistics\n");
    printf("4. Search Documents\n");
    printf("5. View Document\n");
    printf("6. Save Report\n");
    printf("7. Exit\n");
    printLine();
}

/* For menu options that are not written yet. */
void notReadyYet(void)
{
    printf("This option is not ready yet.\n");
}

int main(void)
{
    AppState app;
    int choice;
    int running = 1;

    initApp(&app);
    printf("Welcome to the Document Search System (COMP1028).\n");
    printf("Start with option 1 to load documents, then option 2 to build the index.\n");

    while (running) {
        displayMenu(&app);
        if (!readIntInRange("Enter choice: ", 1, 7, &choice)) {
            break;                              /* input has ended */
        }
        printf("\n");

        switch (choice) {
        case 1:
            notReadyYet();
            break;
        case 2:
            notReadyYet();
            break;
        case 3:
            notReadyYet();
            break;
        case 4:
            notReadyYet();
            break;
        case 5:
            notReadyYet();
            break;
        case 6:
            notReadyYet();
            break;
        case 7:
            running = 0;
            break;
        default:
            break;                              /* cannot happen: range checked */
        }

        if (inputClosed()) {
            break;
        }
        /* Options 3 and 4 have their own loops, so no pause after them. */
        if (running && choice != 3 && choice != 4) {
            pauseForEnter();
        }
    }

    cleanupApp(&app);
    printf("\nGoodbye.\n");
    return 0;
}
