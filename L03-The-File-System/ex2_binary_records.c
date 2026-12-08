/*
 * Lecture 3 — Exercise 2: Binary Records
 *
 * GOAL
 *   Write structs to a binary file with fwrite, read them back with fread,
 *   and jump straight to one record with fseek.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   1. write_students() saves the whole students[] array to "students.bin".
 *   2. read_all() reads the records back one at a time and prints each.
 *   3. read_one(k) jumps directly to record k (no reading the ones before
 *      it) and prints just that one.
 *
 * THINGS TO FIGURE OUT
 *   - Binary files need the "b" fopen modes.
 *   - fwrite can write the whole array in a single call. How?
 *   - fread returns how many items it read. How do you know you hit EOF?
 *   - How many bytes into the file does record k start?
 *     Check the argument ORDER of fseek carefully.
 *   - Check fopen for NULL and fclose at the end of each function.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex2_binary_records.c -o ex2
 *   ./ex2
 *
 * EXPECTED OUTPUT
 *   id: 101, grade: 88.5
 *   id: 102, grade: 92.0
 *   id: 103, grade: 75.5
 *   id: 104, grade: 60.0
 *   record 2 -> id: 103, grade: 75.5
 *
 * QUESTIONS
 *   Try  cat students.bin  — why is it unreadable, unlike results.dat
 *   from ex1? Then try  ls -l students.bin  — it's 64 bytes, so each
 *   record is 16. But an int (4) + a double (8) is only 12. Where did
 *   the extra 4 bytes come from? (Look up "struct padding".)
 */

#include <stdio.h>

#define FILENAME "students.bin"
#define NUM_STUDENTS 4

typedef struct {
    int id;
    double grade;
} student_t;

void write_students( void );
void read_all( void );
void read_one( int k );

int main( void ) {
    write_students();
    read_all();
    read_one( 2 );
    return 0;
}

void write_students( void ) {
    student_t students[NUM_STUDENTS] = {
        { 101, 88.5 },
        { 102, 92.0 },
        { 103, 75.5 },
        { 104, 60.0 },
    };
    /* TODO */
    (void) students;

    FILE *fp = fopen(FILENAME, "wb");
    if (fp == NULL) {
        return;
    }
    fwrite(students, sizeof(students), 1, fp);
    fclose(fp);
}

void read_all( void ) {
    FILE *fp = fopen(FILENAME, "rb");
    if (fp == NULL) {
        return;
    }
    student_t s;
    while ( fread( &s, sizeof( student_t ), 1, fp ) == 1 ) {
        printf( "id: %d, grade: %.1f\n", s.id, s.grade );
    }

    fclose(fp);
}

void read_one( int k ) {
    FILE *fp = fopen( FILENAME, "rb" );
    if ( fp == NULL ) {
        return;
    }

    if ( fseek( fp, (long) k * (long) sizeof( student_t ), SEEK_SET ) == 0 ) {
        student_t s;
        if ( fread( &s, sizeof( student_t ), 1, fp ) == 1 ) {
            printf( "record %d -> id: %d, grade: %.1f\n", k, s.id, s.grade );
        }
    }

    fclose( fp );
}
