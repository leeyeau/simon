#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(p) _mkdir(p)
#define REMOVE_DIR(p) _rmdir(p)
#else
#include <sys/stat.h>
#include <unistd.h>
#define MAKE_DIR(p) mkdir(p, 0700)
#define REMOVE_DIR(p) rmdir(p)
#endif

#include "app.h"
#include "persist.h"
#include "tokenizer.h"
#include "ui.h"

#define TMP "tests_tmp"

static int passed = 0;
static int total = 0;

static void check(const char *id, const char *name,
                  const char *expected, const char *actual)
{
    int ok = strcmp(expected, actual) == 0;

    total++;
    passed += ok;
    printf("%s %s | %s\n    expected: %s\n    actual:   %s\n",
           id, ok ? "PASS" : "FAIL", name, expected, actual);
}

static void writeFile(const char *path, const char *text)
{
    FILE *fp = fopen(path, "wb");

    if (fp == NULL) {
        printf("Cannot create %s\n", path);
        exit(1);
    }
    fputs(text, fp);
    fclose(fp);
}

static void buildIndex(const DocumentCollection *docs)
{
    freeIndex();
    for (size_t i = 0; i < docs->count; i++) {
        const char *text = docs->items[i].content;
        char word[WORD_LEN];

        while (nextTextWord(&text, word)) {
            addWord(word, docs->items[i].id);
        }
    }
}

static void runSearch(const DocumentCollection *docs, RankingMethod method,
                      const char *query, int maxResults, int showScores,
                      char out[], size_t size)
{
    char text[256];
    char words[MAX_WORDS][WORD_LEN];
    double scores[MAX_RESULTS];
    int ids[MAX_RESULTS];
    size_t used = 0;

    snprintf(text, sizeof text, "%s", query);
    int terms = tokenizeText(text, words);
    int count = searchDocuments(docs, method, 1, searchIndex, words, terms,
                                scores, ids, maxResults);
    sortResults(scores, ids, count);

    snprintf(out, size, "none");
    for (int i = 0; i < count && used < size; i++) {
        if (showScores) {
            used += snprintf(out + used, size - used, "%sD%d:%.0f",
                             i ? " " : "", ids[i], scores[i]);
        } else {
            used += snprintf(out + used, size - used, "%sD%d",
                             i ? " " : "", ids[i]);
        }
    }
}

static void loadingTests(void)
{
    DocumentCollection docs;
    char out[256];
    int ok;

    ok = loadDocuments("bbcsport", "bbcsport_document_list.txt", &docs);
    snprintf(out, sizeof out, "ok=%d docs=%d words=%d", ok,
             (int)docs.count, (int)docs.total_words);
    check("T01", "Load BBC Sport", "ok=1 docs=737 words=260080", out);
    freeDocuments(&docs);

    ok = loadDocuments("bbcsport", TMP "/missing_list.txt", &docs);
    snprintf(out, sizeof out, "ok=%d docs=%d", ok, (int)docs.count);
    check("T02", "Missing list file", "ok=0 docs=0", out);

    writeFile(TMP "/a.txt", "one, two three four five");
    writeFile(TMP "/sub/b.txt", "six seven");
    writeFile(TMP "/empty.txt", "");
    writeFile(TMP "/list.txt",
              "a.txt\r\n\r\nmissing.txt\r\nempty.txt\r\nsub\\b.txt\r\na.txt\r\n");

    ok = loadDocuments(TMP, TMP "/list.txt", &docs);
    snprintf(out, sizeof out, "ok=%d docs=%d", ok, (int)docs.count);
    check("T03", "Blank line, missing and empty files, CRLF, duplicate",
          "ok=1 docs=3", out);

    if (docs.count == 3) {
        snprintf(out, sizeof out, "a.txt=%d %.40s=%d",
                 (int)docs.items[0].word_count, docs.items[1].filename,
                 (int)docs.items[1].word_count);
        check("T04", "Word count and path conversion",
              "a.txt=5 sub/b.txt=2", out);
        snprintf(out, sizeof out, "id1=%d id2=%d id3=%d", docs.items[0].id,
                 docs.items[1].id, docs.items[2].id);
        check("T05", "Sequential document IDs", "id1=1 id2=2 id3=3", out);
    }

    freeDocuments(&docs);
    snprintf(out, sizeof out, "items=%s count=%d",
             docs.items == NULL ? "NULL" : "set", (int)docs.count);
    check("T06", "freeDocuments resets", "items=NULL count=0", out);
}

static void joinWords(const char *text, char out[], size_t size)
{
    char word[WORD_LEN];
    size_t used = 0;

    snprintf(out, size, "(no words)");
    while (nextTextWord(&text, word) && used < size) {
        used += snprintf(out + used, size - used, "%s%s",
                         used ? "," : "", word);
    }
}

static void tokenizerTests(void)
{
    char out[256];
    char many[1024] = "";
    char words[MAX_WORDS][WORD_LEN];

    joinWords("Hello, World! It's 2026", out, sizeof out);
    check("T07", "Lower-case and split", "hello,world,it,s,2026", out);

    joinWords("  ... !!! ,, ", out, sizeof out);
    check("T08", "Only separators", "(no words)", out);

    joinWords("abcdefghijklmnopqrstuvwxyzabcdefghij end", out, sizeof out);
    check("T09", "Long word is cut", "abcdefghijklmnopqrstuvwxyzabcde,end", out);

    for (int i = 0; i < 150; i++) {
        strcat(many, "w ");
    }
    snprintf(out, sizeof out, "%d", tokenizeText(many, words));
    check("T10", "Query capped at MAX_WORDS", "100", out);
}

static void indexTests(void)
{
    char out[256];
    char apple[] = "apple";
    char unknown[] = "unknown";
    char empty[] = "";
    char x[] = "x";
    char word[32];

    freeIndex();
    addWord(apple, 1);
    addWord(apple, 1);
    addWord(apple, 2);
    int freq = 0;
    for (struct Posting *p = searchIndex(apple); p != NULL; p = p->next) {
        if (p->docID == 1) {
            freq = p->frequency;
        }
    }
    snprintf(out, sizeof out, "postings=%d freq(doc1)=%d",
             (int)indexPostingCount(), freq);
    check("T11", "Repeated word raises frequency",
          "postings=2 freq(doc1)=2", out);

    check("T12", "Word not in index", "NULL",
          searchIndex(unknown) == NULL ? "NULL" : "found");

    int first = addWord(empty, 1);
    int second = addWord(x, -1);
    snprintf(out, sizeof out, "%d %d", first, second);
    check("T13", "Reject empty word and negative ID", "0 0", out);

    freeIndex();
    snprintf(out, sizeof out, "terms=%d postings=%d", indexTermCount(),
             (int)indexPostingCount());
    check("T14", "freeIndex empties", "terms=0 postings=0", out);

    for (int i = 0; i < 50000; i++) {
        snprintf(word, sizeof word, "w%d", i);
        addWord(word, 1);
    }
    int same = 1;
    for (int i = 0; i < 50000; i++) {
        snprintf(word, sizeof word, "w%d", i);
        struct Posting *hashed = searchIndex(word);
        if (hashed == NULL || hashed != searchIndexLinear(word)) {
            same = 0;
        }
    }
    snprintf(out, sizeof out, "terms=%d hash=linear:%s", indexTermCount(),
             same ? "yes" : "no");
    check("T15", "50,000 distinct words", "terms=50000 hash=linear:yes", out);
    freeIndex();
}

static void persistTests(void)
{
    static AppState app;
    static AppState other;
    char before[4096];
    char after[4096];
    char out[256];

    loadDocuments("bbcsport", "bbcsport_document_list.txt", &app.documents);
    buildIndex(&app.documents);
    runSearch(&app.documents, RANK_BM25, "england cricket", 10, 0,
              before, sizeof before);
    saveIndex(&app, TMP "/index.dat");
    freeIndex();
    int ok = loadIndex(&app, TMP "/index.dat");
    runSearch(&app.documents, RANK_BM25, "england cricket", 10, 0,
              after, sizeof after);
    snprintf(out, sizeof out, "ok=%d terms=%d postings=%d match=%d", ok,
             indexTermCount(), (int)indexPostingCount(),
             strcmp(before, after) == 0);
    check("T16", "Save then load index",
          "ok=1 terms=13359 postings=140875 match=1", out);

    other.documents.count = 3;
    other.documents.total_words = 9;
    snprintf(out, sizeof out, "ok=%d", loadIndex(&other, TMP "/index.dat"));
    check("T17", "Index from a different collection", "ok=0", out);

    writeFile(TMP "/bad.dat", "this is not an index");
    snprintf(out, sizeof out, "ok=%d", loadIndex(&app, TMP "/bad.dat"));
    check("T18", "Not a saved index", "ok=0", out);

    freeIndex();
    freeDocuments(&app.documents);
}

static void searchTests(void)
{
    static const char *texts[] = {
        "apple banana",
        "apple grape",
        "apple apple banana banana",
        "apple apple apple banana banana",
        "apple apple banana banana the the the the",
        "cherry melon"
    };
    DocumentCollection docs;
    char path[64];
    char list[256] = "";
    char out[256];

    for (int i = 0; i < 6; i++) {
        snprintf(path, sizeof path, TMP "/d%d.txt", i + 1);
        writeFile(path, texts[i]);
        snprintf(list + strlen(list), sizeof list - strlen(list),
                 "d%d.txt\n", i + 1);
    }
    writeFile(TMP "/search_list.txt", list);
    loadDocuments(TMP, TMP "/search_list.txt", &docs);
    buildIndex(&docs);

    runSearch(&docs, RANK_FREQUENCY, "apple", 10, 1, out, sizeof out);
    check("T19", "Frequency, one word", "D4:3 D3:2 D5:2 D1:1 D2:1", out);
    runSearch(&docs, RANK_FREQUENCY, "Apple BANANA", 10, 1, out, sizeof out);
    check("T20", "Frequency, two words", "D4:5 D3:4 D5:4 D1:2 D2:1", out);
    runSearch(&docs, RANK_FREQUENCY, "apple apple banana", 10, 1, out, sizeof out);
    check("T21", "Repeated query word", "D4:5 D3:4 D5:4 D1:2 D2:1", out);
    runSearch(&docs, RANK_FREQUENCY, "the apple", 10, 1, out, sizeof out);
    check("T22", "Stop-word ignored", "D4:3 D3:2 D5:2 D1:1 D2:1", out);
    runSearch(&docs, RANK_FREQUENCY, "the", 10, 1, out, sizeof out);
    check("T23", "Only stop-words", "D5:4", out);
    runSearch(&docs, RANK_FREQUENCY, "zebra", 10, 1, out, sizeof out);
    check("T24", "Word in no document", "none", out);
    runSearch(&docs, RANK_FREQUENCY, "apple banana", 3, 1, out, sizeof out);
    check("T25", "Top-N limit", "D4:5 D3:4 D5:4", out);
    runSearch(&docs, RANK_TFIDF, "apple cherry", 10, 0, out, sizeof out);
    check("T26", "TF-IDF rare word first", "D6 D4 D3 D5 D1 D2", out);
    runSearch(&docs, RANK_BM25, "banana", 10, 0, out, sizeof out);
    check("T27", "BM25 shorter document higher", "D3 D4 D1 D5", out);

    freeIndex();
    freeDocuments(&docs);

    for (int i = 0; i < 6; i++) {
        snprintf(path, sizeof path, TMP "/d%d.txt", i + 1);
        remove(path);
    }
}

static void inputTests(void)
{
    char out[256];
    char text[] = "   hello world \t ";
    int value = 0;
    int a = parseInt("12abc", &value);
    int b = parseInt("", &value);
    int c = parseInt("99999999", &value);
    int d = parseInt("-3", &value);

    snprintf(out, sizeof out, "%d %d %d %d", a, b, c, d);
    check("T28", "parseInt rejects bad input", "0 0 0 1", out);

    trim(text);
    snprintf(out, sizeof out, "[%s]", text);
    check("T29", "trim removes outer spaces", "[hello world]", out);
}

int main(void)
{
    static const char *files[] = {
        TMP "/a.txt", TMP "/sub/b.txt", TMP "/empty.txt", TMP "/list.txt",
        TMP "/search_list.txt", TMP "/index.dat", TMP "/bad.dat"
    };

    MAKE_DIR(TMP);
    MAKE_DIR(TMP "/sub");

    loadingTests();
    tokenizerTests();
    indexTests();
    persistTests();
    searchTests();
    inputTests();

    for (size_t i = 0; i < sizeof files / sizeof files[0]; i++) {
        remove(files[i]);
    }
    REMOVE_DIR(TMP "/sub");
    REMOVE_DIR(TMP);

    printf("\n%d of %d tests passed.\n", passed, total);
    return passed == total ? 0 : 1;
}
