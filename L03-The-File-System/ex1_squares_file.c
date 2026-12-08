/*
 * Lecture 3 — Exercise 1: Write It, Read It Back
 *
 * GOAL
 *   Practice fopen/fclose, fprintf and fscanf.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   1. write_squares() creates "results.dat" containing one line per
 *      number from 1 to 10, the number and its square separated by a comma:
 *        1,1
 *        2,4
 *        ...
 *        10,100
 *   2. read_squares() reads that file back and prints each line as
 *        i: 1, squared: 1
 *
 * THINGS TO FIGURE OUT
 *   - Which fopen mode creates/overwrites a file? Which one reads?
 *   - fscanf returns how many values it matched. How can you use that
 *     to know when to stop?
 *   - The format you write with fprintf must match the format you read
 *     with fscanf exactly.
 *   - What if fopen fails?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_squares_file.c -o ex1
 *   ./ex1
 *   cat results.dat
 */

#include <stdio.h>

#define FILENAME "results.dat"

void write_squares( void );
void read_squares( void );

int main( void ) {
    write_squares();
    read_squares();
    return 0;
}

void write_squares( void ) {
    FILE *fp = fopen( FILENAME, "w" );
    if (fp == NULL) {
        return;
    }
    for( int i = 1; i <= 10; i++ ) {
        fprintf(fp, "%d,%d\n", i, i*i);
    }
    fclose(fp);
}

void read_squares( void ) {
    FILE *fp = fopen( FILENAME, "r");
    if (fp == NULL) {
        return;
    }
    int i;
    int isquared;
    while ( fscanf( fp, "%d,%d", &i, &isquared ) == 2 ) {
        printf( "i: %d, squared: %d\n", i, isquared );
    }
    fclose(fp);
}
