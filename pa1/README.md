# PA1

## Overview

**Purpose**
- Learn Unix File I/O and data structures

**Goal**
- Write a program that can perform basic search operations on a text file with an arbitrary size/
- The name of the file is passed as a command-line argument.
- When the program starts running, it waits for the user to enter a query, and the program then performs a search operation based on the query.

## Search Operations

1. Find all occurrences of a single word
  - Query: Contains only a single word
  - Action: Search for all occurrences of the word in the given file
  - Format: `[line number]:[start index of the word]`
2. Find lines that contain multiple words
  - Query: Contains multiple words separated with a single space (no quotation marks, asterisks)
  - Action: Search for lines containing the word in the given file, ignoring word order
  - Format: `[line number]`
3. Find all occurences of phrases
  - Query: Contains multiple owrds wrapped in quotation marks
  - Action: Search for all occurrences of the phrase in the given file while considering word order
  - Format: `[line number]:[start index of the word]`
4. Find lines that match a basic pattern
  - Query: A query where two words are separated by an asterisk (*) and no spaces in between
  - Action: Search for lines that match the pattern in the given file (i.e., should contain the two words and there may be zero or more words in between)
  - Format: `[line number]`

## Definitions

- Word: strings separated by spaces; case-insensitive
- Phrase: one or more words arranged in a specific order
- Pattern: a sequence of multiple words containing an asterisk
- Line number: index of the line that contains the keyword (Empty lines are counted, starts from 1)
- Start index of the word: the index of the first character of the word on the line (Whitespace except `\n` and non-alphanumeric characters are counted, starts from 0)
- Query: the search term(s) passed by the user

## Note on input

- There are no inputs with both an asterisk and quotation mark.
- Inputs with * are handled with [4].
- Inputs with " are handled with [3].
- Inputs with no * and " but have multiple words are handled with [2].
- Inputs with only one word and no * and " are handled with [1].
- The maximum length of the input is 4,096 characters.
- Punctuation is part of the word.
- The characters in the input are ASCII characters.
- Program waits for input indefinitely and exits when the input is `PA1EXIT`.

## Printing Output

- Always print to standard output.
- If the requested input occurs multiple times in the file,
  - [1], [3]: print **all locations** sequentially even if they are in the same line.
  - [2], [4]: print the line number **only once** even if there are multiple instances.
  - Locations/Line numbers should be separated by a single space, and each search output should be separated by a new line.
  - Note that there is a space between the last occurrence and newline for simplicity.
  - The locations/line numbers should be printed sequentially.
- An output is always associated with an input query, even when there are no occurences found for the query.
  - If there is no result, the output should be empty.
  - This means the first line of stdout should be the answer to the first query and so on.

## Notes on the input text file

- The filename of the input text file is passed as a command line argument.
- Characters in the text files are ASCII characters.
- The file has an arbitary length that is much larger than the system memory.
  - This means that the file cannot be loaded into memory.
- However, the lines and the words in the lines have an arbitary length that is smaller than system memory.
