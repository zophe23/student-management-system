/*
 * students.h - linked list of student records
 * Author: Marie Ophélie Collet
 *
 * Every student lives in its own heap-allocated node. The list is just
 * a pointer to the first node (NULL means the list is empty).
 */

#ifndef STUDENTS_H
#define STUDENTS_H

#define NAME_LEN 50

typedef struct {
    char surname[NAME_LEN];
    char givenname[NAME_LEN];
    int number; /* matriculation number, unique within a list */
} Student;

typedef struct Node {
    Student data;
    struct Node *next;
} Node;

/* Possible results of adding a student. */
typedef enum {
    ADD_OK,
    ADD_DUPLICATE,  /* a student with that number already exists */
    ADD_NO_MEMORY
} AddResult;

/* Add a student to the end of the list. Rejects duplicate numbers. */
AddResult list_append(Node **list, const Student *s);

/* Find a student by matriculation number. Returns NULL if not found. */
Node *list_find_by_number(Node *list, int number);

/*
 * Find the first student whose surname matches (ignoring upper/lower
 * case), starting at `start`. Call again with result->next to find
 * the next match. Returns NULL when there are no more.
 */
Node *list_find_by_surname(Node *start, const char *surname);

/* Remove and free the student with this number. Returns 1 if removed. */
int list_remove_by_number(Node **list, int number);

/* Sort the list by matriculation number, smallest first. */
void list_sort_by_number(Node **list);

/* Number of students in the list. */
int list_count(const Node *list);

/* Print the list as a table. */
void list_print(const Node *list);

/* Print one student as a table row. */
void student_print(const Student *s);

/* Free every node. Sets *list to NULL. */
void list_clear(Node **list);

/*
 * Load students from a CSV file (surname,givenname,number per line)
 * and add them to the list. Lines that are broken or whose number is
 * already taken are skipped. Returns how many students were added, or
 * -1 if the file couldn't be opened. `skipped` gets the skipped count.
 */
int csv_load(Node **list, const char *path, int *skipped);

/* Write the list to a CSV file. Returns 0 on success, -1 on error. */
int csv_save(const Node *list, const char *path);

#endif /* STUDENTS_H */
