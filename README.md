# SIMON Document Search

A document search engine in standard C (C11) that builds an inverted index and
ranks documents with BM25, TF-IDF or word frequency.

## Build

    gcc -std=c11 -Wall -Wextra -O2 *.c -o simon.exe -lm

## Run

Run from this folder.

    simon.exe                                                        (BBCSports)
    simon.exe archive/Cranfield cranfield_document_list.txt          (Cranfield)
    simon.exe 20_newsgroups document_list.txt                        (20 Newsgroups)

`run_cranfield.bat` starts the Cranfield version.

## Menu

1. Load documents
2. Build index
3. Search
4. Show statistics
5. Save report.txt and report.csv
6. Set number of results
7. View a document (by ID)
8. Save index to file (default index.dat)
9. Load index from file (load the same documents first)
10. Run benchmark (load documents and build or load the index first)
11. Set ranking method (default BM25)

## How it works

- Words are split at spaces and punctuation and changed to lowercase.
  Words longer than 31 characters are cut.
- Terms are stored in a growing array with a hash table (FNV-1a, linear
  probing). Each term has a linked list of (document ID, frequency).
- Common words such as "the" and "of" are ignored in queries. If a query has
  only common words, all of them are used. The list is in `search.c`.
- A document matches if it contains at least one of the query words used.
  Ties go to the smaller document ID.

## Ranking methods

tf = times the word is in the document, df = documents containing the word,
N = number of documents. Each score is added up over the query words.

- Frequency: `tf`
- TF-IDF: `tf * ln(N / df)`
- BM25: `ln(1 + (N - df + 0.5) / (df + 0.5)) * tf * (k1 + 1) /
  (tf + k1 * (1 - b + b * length / average length))`, k1 = 1.2, b = 0.75

## Saved index format

Plain text. First line: `SIMONIDX 1 <documents> <total words> <terms>`.
Then one line per term: `<word> <n>` followed by n pairs `<docID> <frequency>`.

## Benchmark

Compares (A) a linear scan of all documents, (B) the index with linear term
lookup and (C) the index with hash lookup. Results are written to
`benchmark_results.txt` and `benchmark_queries.csv`.

Quality measures:

- Cranfield (`archive/TEST`): the collection's own queries and relevance
  judgements. Ratings 1 to 4 count as relevant, -1 does not.
- BBCSports (`archive/BBC_TEST`): 20 queries written for this project, since
  none are supplied. A document counts as relevant if it is in the folder of
  the query's sport. This is a rough measure, and recall is low by design
  because each folder has many more documents than the top 10 or 20.

The `results` folder holds sample runs. Timings depend on the computer.
