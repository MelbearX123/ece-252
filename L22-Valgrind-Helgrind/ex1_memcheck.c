/*
 * Lecture 22 — Exercise 1: Memcheck
 *
 * GOAL
 *   Learn to read Valgrind's memcheck output by using it to find and fix
 *   the memory bugs in this program.
 *
 * WHAT'S PROVIDED
 *   A small program that builds a list of squares, copies a name, and
 *   cleans up. It has FOUR memory bugs. It may well print the right
 *   answers anyway; that's what makes these bugs sneaky.
 *
 * STEPS
 *   1. Compile WITH -g and run it normally. Does anything look wrong?
 *   2. Run it under valgrind --leak-check=full. For every error Valgrind
 *      reports, write down:
 *        - the kind of error (in Valgrind's words),
 *        - the line in YOUR code it points to,
 *        - what the actual bug is.
 *   3. Fix the bugs one at a time, re-running Valgrind after each fix,
 *      until you get "All heap blocks were freed" and
 *      "ERROR SUMMARY: 0 errors".
 *
 * COMPILE / RUN
 *   sudo apt install valgrind         (once, if you don't have it)
 *   gcc -Wall -g ex1_memcheck.c -o ex1
 *   valgrind --leak-check=full ./ex1
 *
 * QUESTIONS
 *   1. Which leak category did the leaked block show up in?
 *   2. Valgrind told you where the leaked memory was ALLOCATED. Why
 *      can't it tell you where the free should go?
 *   3. Remove -g and run Valgrind again. What's missing from the report?
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N 5

int *make_squares( int n ) {
    int *squares = malloc(n * sizeof( int ) );
    for ( int i = 0; i < n; i++ ) { //FIX, out of bounds
        squares[i] = i * i;
    }
    return squares;
}

int sum( int *values, int n ) {
    int total = 0; //FIX, unitialized total
    for ( int i = 0; i < n; i++ ) {
        total += values[i];
    }
    return total;
}

char *copy_name( const char *name ) {
    char *copy = malloc( strlen( name ) + 1 );
    strcpy( copy, name );
    return copy;
}

int main( void ) {
    int *squares = make_squares( N );
    printf( "sum of squares: %d\n", sum( squares, N ) );

    char *name = copy_name( "Valgrind" );
    printf( "name: %s\n", name );
    free(name); //FIX, free name

    printf( "first square was %d\n", squares[0] );
    free( squares ); //FIX, using freed memeory
    return 0;
}
