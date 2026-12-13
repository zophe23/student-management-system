/*
 * main.c - menu-driven student management system
 * Author: Marie Ophélie Collet
 *
 * All input is read one line at a time with fgets instead of scanf.
 * That way a typo like "abc" in the menu just gives an error message
 * instead of getting stuck in an endless loop.
 */

#include "students.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Show a prompt and read one line from the keyboard into `buf`.
 * The newline at the end is removed. Returns 0 at end of input
 * (Ctrl+D / Ctrl+Z, or the end of a piped file).
 */
static int read_line(const char *prompt, char *buf, size_t size)
{
    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buf, (int)size, stdin) == NULL)
        return 0;

    size_t len = strcspn(buf, "\r\n");
    if (buf[len] == '\0' && len == size - 1) {
        /* Line was longer than the buffer: throw away the rest of it. */
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;
    }
    buf[len] = '\0';
    return 1;
}

/* Ask for a whole number until the user types a valid one. Returns 0 at end of input. */
static int read_int(const char *prompt, int *out)
{
    char buf[64];

    while (read_line(prompt, buf, sizeof buf)) {
        char *end;
        long value = strtol(buf, &end, 10);

        if (buf[0] != '\0' && *end == '\0' && value > 0 && value <= 99999999) {
            *out = (int)value;
            return 1;
        }
        printf("Please enter a positive whole number.\n");
    }
    return 0;
}

/* Ask for a name. It can't be empty, too long, or contain a comma (that would break the CSV). */
static int read_name(const char *prompt, char *out)
{
    char buf[128];

    while (read_line(prompt, buf, sizeof buf)) {
        size_t len = strlen(buf);

        if (len == 0)
            printf("The name can't be empty.\n");
        else if (len >= NAME_LEN)
            printf("That's too long (max %d characters).\n", NAME_LEN - 1);
        else if (strchr(buf, ',') != NULL)
            printf("Names can't contain commas.\n");
        else {
            strcpy(out, buf);
            return 1;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Menu actions                                                        */
/* ------------------------------------------------------------------ */

static void add_student(Node **list, int *unsaved)
{
    Student s;

    if (!read_name("Surname: ", s.surname) ||
        !read_name("Given name: ", s.givenname) ||
        !read_int("Matriculation number: ", &s.number))
        return;

    switch (list_append(list, &s)) {
    case ADD_OK:
        printf("Added %s %s.\n", s.givenname, s.surname);
        *unsaved = 1;
        break;
    case ADD_DUPLICATE:
        printf("There is already a student with number %d.\n", s.number);
        break;
    case ADD_NO_MEMORY:
        printf("Out of memory, student not added.\n");
        break;
    }
}

static void delete_student(Node **list, int *unsaved)
{
    int number;
    if (!read_int("Matriculation number to delete: ", &number))
        return;

    if (list_remove_by_number(list, number)) {
        printf("Student %d deleted.\n", number);
        *unsaved = 1;
    } else {
        printf("No student with number %d.\n", number);
    }
}

static void search_by_number(Node *list)
{
    int number;
    if (!read_int("Matriculation number: ", &number))
        return;

    Node *found = list_find_by_number(list, number);
    if (found != NULL)
        student_print(&found->data);
    else
        printf("No student with number %d.\n", number);
}

static void search_by_surname(Node *list)
{
    char surname[NAME_LEN];
    if (!read_name("Surname: ", surname))
        return;

    /* Several students can share a surname, so show all of them. */
    int matches = 0;
    for (Node *n = list_find_by_surname(list, surname); n != NULL;
         n = list_find_by_surname(n->next, surname)) {
        student_print(&n->data);
        matches++;
    }

    if (matches == 0)
        printf("No student with surname '%s'.\n", surname);
}

static void load_file(Node **list, int *unsaved)
{
    char path[256];
    if (!read_line("CSV file to load: ", path, sizeof path))
        return;

    int skipped;
    int added = csv_load(list, path, &skipped);

    if (added < 0) {
        printf("Couldn't open '%s'.\n", path);
        return;
    }

    printf("Loaded %d student(s)", added);
    if (skipped > 0)
        printf(", skipped %d line(s) (invalid or duplicate number)", skipped);
    printf(".\n");

    if (added > 0)
        *unsaved = 1;
}

static void save_file(Node *list, int *unsaved)
{
    char path[256];
    if (!read_line("Save as (e.g. students.csv): ", path, sizeof path))
        return;

    if (csv_save(list, path) == 0) {
        printf("Saved %d student(s) to %s.\n", list_count(list), path);
        *unsaved = 0;
    } else {
        printf("Couldn't write to '%s'.\n", path);
    }
}

static void print_menu(void)
{
    printf("\n===== Student Management System =====\n"
           " 1  Show all students\n"
           " 2  Add a student\n"
           " 3  Delete a student\n"
           " 4  Search by matriculation number\n"
           " 5  Search by surname\n"
           " 6  Sort by matriculation number\n"
           " 7  Load from CSV file\n"
           " 8  Save to CSV file\n"
           " 0  Quit\n");
}

int main(void)
{
    Node *list = NULL;
    int unsaved = 0; /* set when the list changed since the last save */
    int running = 1;

    while (running) {
        print_menu();

        char choice[16];
        if (!read_line("Choose an option: ", choice, sizeof choice))
            break; /* end of input */

        if (strlen(choice) != 1) {
            printf("Please type a number from 0 to 8.\n");
            continue;
        }

        switch (choice[0]) {
        case '1': list_print(list); break;
        case '2': add_student(&list, &unsaved); break;
        case '3': delete_student(&list, &unsaved); break;
        case '4': search_by_number(list); break;
        case '5': search_by_surname(list); break;
        case '6':
            list_sort_by_number(&list);
            printf("Sorted.\n");
            list_print(list);
            unsaved = 1;
            break;
        case '7': load_file(&list, &unsaved); break;
        case '8': save_file(list, &unsaved); break;
        case '0':
            if (unsaved) {
                /* Small safety net so changes don't get lost by accident. */
                char answer[8];
                if (read_line("You have unsaved changes. Quit anyway? (y/n): ",
                              answer, sizeof answer) &&
                    answer[0] != 'y' && answer[0] != 'Y')
                    break;
            }
            running = 0;
            break;
        default:
            printf("Please type a number from 0 to 8.\n");
        }
    }

    list_clear(&list); /* give all memory back before exiting */
    printf("Goodbye!\n");
    return 0;
}
