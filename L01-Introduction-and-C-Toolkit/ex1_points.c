/*
 * Lecture 1 — Exercise 1: Points on the Heap
 *
 * GOAL
 *   Practice structs, typedef, malloc/free and the -> operator.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   Create two points on the heap, (1, 2) and (3, 4), print them, and
 *   free them so nothing leaks.
 *
 * THINGS TO FIGURE OUT
 *   - point_t needs an x and a y that can hold decimals.
 *   - point_new() allocates one point, fills it in and returns it.
 *     What should it return if the allocation fails?
 *   - When you have a POINTER to a struct, which operator reaches a field?
 *   - Every malloc needs a matching free.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_points.c -o ex1
 *   valgrind --leak-check=full ./ex1      (should report no leaks)
 *
 * EXPECTED OUTPUT
 *   a = (1.0, 2.0)
 *   b = (3.0, 4.0)
 */

#include <stdio.h>
#include <stdlib.h>

typedef struct {
    /* TODO: fields */
} point_t;

point_t *point_new( double x, double y );
void point_print( const char *label, const point_t *p );

int main( int argc, char **argv ) {
    /* TODO: create a and b, print them, free them */
    return 0;
}

point_t *point_new( double x, double y ) {
    /* TODO */
    return NULL;
}

void point_print( const char *label, const point_t *p ) {
    /* TODO: print "<label> = (x, y)" with 1 decimal place */
}
