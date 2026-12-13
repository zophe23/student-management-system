/*
 * students.c - linked list operations and CSV file handling
 * Author: Marie Ophélie Collet
 */

#include "students.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Linked list                                                         */
/* ------------------------------------------------------------------ */

AddResult list_append(Node **list, const Student *s)
{
    /* Matriculation numbers identify a student, so no duplicates. */
    if (list_find_by_number(*list, s->number) != NULL)
        return ADD_DUPLICATE;

    Node *node = malloc(sizeof(Node));
    if (node == NULL)
        return ADD_NO_MEMORY;

    node->data = *s; /* copy the whole struct into the node */
    node->next = NULL;

    /* Empty list: the new node becomes the first (and only) node. */
    if (*list == NULL) {
        *list = node;
        return ADD_OK;
    }

    /* Otherwise walk to the last node (the one whose next is NULL)
     * and attach the new node after it. */
    Node *cur = *list;
    while (cur->next != NULL)
        cur = cur->next;
    cur->next = node;

    return ADD_OK;
}

Node *list_find_by_number(Node *list, int number)
{
    for (Node *n = list; n != NULL; n = n->next)
        if (n->data.number == number)
            return n;
    return NULL;
}

/* strcmp, but 'Müller' and 'müller' count as the same (ASCII letters only). */
static int equals_ignore_case(const char *a, const char *b)
{
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == *b; /* both strings must end at the same time */
}

Node *list_find_by_surname(Node *start, const char *surname)
{
    for (Node *n = start; n != NULL; n = n->next)
        if (equals_ignore_case(n->data.surname, surname))
            return n;
    return NULL;
}

int list_remove_by_number(Node **list, int number)
{
    /*
     * Walk with two pointers: cur is the node we're looking at,
     * prev stays one node behind it. Each node only knows the next
     * one, so prev is how we get back to the node before cur.
     */
    Node *cur = *list;
    Node *prev = NULL;

    while (cur != NULL && cur->data.number != number) {
        prev = cur;
        cur = cur->next;
    }

    if (cur == NULL)
        return 0;                 /* reached the end: not found */

    if (prev == NULL)
        *list = cur->next;        /* deleting the first node: move the head */
    else
        prev->next = cur->next;   /* link the previous node past cur */

    free(cur);                    /* only free once nothing points to it */
    return 1;
}

void list_sort_by_number(Node **list)
{
    /*
     * Insertion sort: take the nodes off the old list one by one and
     * insert each at the right place in a new, sorted list. The nodes
     * are only relinked, never copied, allocated or freed.
     */
    Node *sorted = NULL;
    Node *cur = *list;

    while (cur != NULL) {
        Node *next = cur->next;   /* remember the rest of the old list */

        if (sorted == NULL || cur->data.number < sorted->data.number) {
            /* Smallest so far: put it at the front. */
            cur->next = sorted;
            sorted = cur;
        } else {
            /* Find the node after which cur belongs. */
            Node *pos = sorted;
            while (pos->next != NULL && pos->next->data.number < cur->data.number)
                pos = pos->next;
            cur->next = pos->next;  /* first connect cur to the rest */
            pos->next = cur;        /* then connect pos to cur */
        }

        cur = next;
    }

    *list = sorted;
}

int list_count(const Node *list)
{
    int count = 0;
    for (const Node *n = list; n != NULL; n = n->next)
        count++;
    return count;
}

static void print_line(void)
{
    printf("+----------------------+----------------------+------------+\n");
}

void student_print(const Student *s)
{
    printf("| %-20s | %-20s | %10d |\n", s->surname, s->givenname, s->number);
}

void list_print(const Node *list)
{
    if (list == NULL) {
        printf("The list is empty.\n");
        return;
    }

    print_line();
    printf("| %-20s | %-20s | %10s |\n", "Surname", "Given name", "Matr. no.");
    print_line();
    for (const Node *n = list; n != NULL; n = n->next)
        student_print(&n->data);
    print_line();
    printf("%d student(s)\n", list_count(list));
}

void list_clear(Node **list)
{
    Node *current = *list;
    while (current != NULL) {
        Node *next = current->next; /* grab it before freeing */
        free(current);
        current = next;
    }
    *list = NULL;
}

/* ------------------------------------------------------------------ */
/* CSV files                                                           */
/* ------------------------------------------------------------------ */

/* Remove spaces, tabs and line endings from both ends of a string, in place. */
static char *trim(char *str)
{
    while (isspace((unsigned char)*str))
        str++;

    char *end = str + strlen(str);
    while (end > str && isspace((unsigned char)end[-1]))
        end--;
    *end = '\0';

    return str;
}

/* Copy a name safely into a fixed-size field. Returns 0 if it was empty or too long. */
static int copy_name(char *dest, const char *src)
{
    size_t len = strlen(src);
    if (len == 0 || len >= NAME_LEN)
        return 0;
    memcpy(dest, src, len + 1);
    return 1;
}

/* Turn "12345" into 12345. Rejects anything that isn't a positive whole number. */
static int parse_number(const char *str, int *out)
{
    char *end;
    long value = strtol(str, &end, 10);

    if (*str == '\0' || *end != '\0' || value <= 0 || value > 99999999)
        return 0;

    *out = (int)value;
    return 1;
}

int csv_load(Node **list, const char *path, int *skipped)
{
    FILE *in = fopen(path, "r");
    if (in == NULL)
        return -1;

    char line[256];
    int added = 0;
    *skipped = 0;

    while (fgets(line, sizeof line, in) != NULL) {
        char *text = trim(line);

        /* Ignore blank lines and an optional header row. */
        if (*text == '\0' || strncmp(text, "surname,", 8) == 0)
            continue;

        /*
         * Split into exactly three fields at the commas.
         * strchr finds the next comma; we overwrite it with '\0' so each
         * piece becomes its own string.
         */
        char *first = strchr(text, ',');
        char *second = first ? strchr(first + 1, ',') : NULL;
        if (second == NULL || strchr(second + 1, ',') != NULL) {
            (*skipped)++;
            continue;
        }
        *first = '\0';
        *second = '\0';

        Student s;
        if (!copy_name(s.surname, trim(text)) ||
            !copy_name(s.givenname, trim(first + 1)) ||
            !parse_number(trim(second + 1), &s.number)) {
            (*skipped)++;
            continue;
        }

        AddResult result = list_append(list, &s);
        if (result == ADD_OK) {
            added++;
        } else if (result == ADD_DUPLICATE) {
            (*skipped)++;
        } else {
            fclose(in);
            return added; /* out of memory: keep what we have */
        }
    }

    fclose(in);
    return added;
}

int csv_save(const Node *list, const char *path)
{
    FILE *out = fopen(path, "w");
    if (out == NULL)
        return -1;

    fprintf(out, "surname,givenname,number\n");
    for (const Node *n = list; n != NULL; n = n->next)
        fprintf(out, "%s,%s,%d\n", n->data.surname, n->data.givenname, n->data.number);

    /* fclose can fail too (e.g. disk full), so check it. */
    return fclose(out) == 0 ? 0 : -1;
}
