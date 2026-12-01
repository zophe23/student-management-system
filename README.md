# student-management-system

A menu-driven program in C for managing student records. Students are stored in a linked list that grows and shrinks as you add or remove them, and the whole list can be saved to and loaded from a CSV file.

I built it during my first semester of Information Engineering at HAW Hamburg. The course labs covered the basic list functions. I then extended them into a complete program with searching, sorting, CSV loading and input that doesn't break when you type something unexpected.

```
===== Student Management System =====
 1  Show all students
 2  Add a student
 3  Delete a student
 4  Search by matriculation number
 5  Search by surname
 6  Sort by matriculation number
 7  Load from CSV file
 8  Save to CSV file
 0  Quit
Choose an option: 6
Sorted.
+----------------------+----------------------+------------+
| Surname              | Given name           |  Matr. no. |
+----------------------+----------------------+------------+
| Fischer              | Jonas                |    2475561 |
| Okafor               | David                |    2479912 |
| Moreau               | Camille              |    2480174 |
| Schneider            | Lena                 |    2481035 |
+----------------------+----------------------+------------+
```

## Features

- **Add, delete and display** students
- **Search** by matriculation number, or by surname (ignores upper/lower case, and shows everyone who shares the surname)
- **Sort** by matriculation number
- **Load and save CSV files.** Broken lines are skipped and counted instead of crashing the program.
- **No duplicate matriculation numbers**, whether you type them in or load them from a file
- **Input that doesn't break:** typing letters where a number is expected just shows a message and asks again
- **A warning before quitting** if you have unsaved changes

## Build and run

You need a C compiler (gcc or clang) and `make`.

```sh
make            # builds ./students
./students      # start the program
make test       # run the test suite
```

Without `make`:

```sh
gcc -std=c99 -Wall -Wextra -o students src/main.c src/students.c
```

To try it with some data, choose option `7` and enter `data/students.csv`.

## CSV format

One student per line, with a header row:

```
surname,givenname,number
Schneider,Lena,2481035
Okafor,David,2479912
```

## How it works

Each student is stored in its own node, allocated with `malloc`. Every node points to the next one, and the program only keeps a pointer to the first node.

- **Adding** walks to the end of the list and attaches the new node there.
- **Deleting** points the previous node past the one being removed, then frees it.
- **Sorting** uses insertion sort and moves the existing nodes into the right order instead of copying them, so no extra memory is needed.
- **Quitting** frees every node before the program ends.

Several functions use a pointer to a pointer (`Node **`), so adding to or removing from the front of the list doesn't need a separate case.

## Project layout

```
src/
  students.h    the Student struct and list functions
  students.c    linked list operations and CSV reading/writing
  main.c        the menu and keyboard input
data/
  students.csv  sample data to try it out
tests/
  run_tests.sh  automated tests (make test)
```

## What I learned

- Building and changing a linked list by hand with pointers and `malloc`/`free`
- Finding memory leaks. My first sorting function copied every student and never freed the old list.
- Why `scanf("%d")` gets stuck forever when someone types a letter, and how reading whole lines with `fgets` fixes that
- Reading and writing files, and coping with input files that aren't perfectly formatted

## Author

Marie Ophélie Collet, Information Engineering student at HAW Hamburg
