# Manual Testing Record – Simon Document Search

- **Tester:** Zoe Lee Yeau
- **Date:** 14/12/2026
- **Program tested:** `simon.exe` (committed as `a0049519`, "Add tested exe file")
- **Dataset:** BBC Sport (`bbcsport/`, 737 documents, list: `bbcsport_document_list.txt`)
- **Method:** Ran the program from a fresh clone and entered each input by hand, recording the output.

## Test results

| # | What was tested | Input | Expected | Actual | Result |
|---|---|---|---|---|---|
| 1 | Load documents | Option 1 | Collection loads | `Loaded 737 documents.` (matches the 737 entries in the list file) | Pass |
| 2 | Build index | Option 2 | Index is built | `Index built with 13359 unique terms.` | Pass |
| 3 | Search before building the index | Option 3 on a fresh start | Clear message, no crash | `Build the index first (option 2).` | Pass |
| 4 | Single-word search | `football` | Ranked list, highest score first | Top result `football/224.txt` (score 7); scores 7,6,6,6,5,5,5,4,4,4; ties ordered by document ID | Pass |
| 5 | Case and punctuation | `FOOTBALL!!` | Same results as `football` | Identical result list | Pass |
| 6 | Word not in the collection | `zzzzz` | No results, no crash | `No matching documents found.` | Pass |
| 7 | Multi-word search | `football game` | Scores combine both words | Top results `football/141.txt` (18), `tennis/071.txt` (18), `rugby/088.txt` (16); see Finding 2 | Pass |
| 8 | Empty search query | Press Enter at "Search query:" | Rejected with a message | `Enter at least one search word.` | Pass |
| 9 | Letters at the main menu | `zzzzz`, `football game`, `abc` | Rejected, asked again | `'...' is not a valid whole number. Please try again.` | Pass |
| 10 | Empty input at the main menu | Press Enter | Rejected, asked again | `Nothing entered. Please enter a number from 0 to 6.` | Pass |
| 11 | Menu number out of range | `101` | Rejected, asked again | `101 is out of range. Please enter 0 to 6.` | Pass |
| 12 | Number of results = 0 | Option 6, then `0` | Rejected, asked again | `0 is out of range. Please enter 1 to 100.` then `6` accepted | Pass |
| 13 | Number of results = 101 | Option 6, then `101` | Rejected, asked again | `101 is out of range. Please enter 1 to 100.` then `10` accepted | Pass |
| 14 | Letters for number of results | Option 6, then `abc` | Rejected, asked again | `'abc' is not a valid whole number. Please try again.` then `6` accepted | Pass |
| 15 | Statistics | Option 4, then summary and index statistics | Consistent figures | 737 documents, 251,456 words, 13,359 unique terms, 140,875 postings; the same figures appear in `report.txt` | Pass |
| 16 | Save report | Option 5 (results set to 6, query `football`) | `report.txt` and `report.csv` created | Both created; CSV header `query,rank,doc_id,filename,score` and 6 rows matching the on-screen results; `report.txt` has per-document statistics for all 737 documents | Pass |
| 17 | Exit | Option 0 | Program closes cleanly | Program closed with no error | Pass |

## Findings

1. **No stop-word handling.** The most frequent terms are `the`, `to`, `a`, `and`, `in`, `of`. The token `s` ranks 7th (3,107 occurrences) because the tokenizer treats every punctuation mark, including apostrophes, as a separator, so `team's` becomes `team` and `s`. A stop-word list and apostrophe handling would improve the index.
2. **Raw frequency favours long documents.** The score is the sum of word frequencies, so very long documents rank high for multi-word queries. For `football game`, the top three include `tennis/071.txt` (1,383 words) and `rugby/088.txt` (1,662 words), against a collection average of about 341 words. Normalising by document length would give fairer rankings.
3. **One setting controls two things.** The "number of results" setting (option 6) also sets how many top terms the statistics and report show, so setting results to 6 cut the top-terms list from 10 to 6. Separate settings would avoid this.
