/*
*     uarray2.h
*     by Carter Ng-Yu and Priyanka Onta 9/25/25
*     iii
*
*     Holds functions declarations for UArray2 and acts as the interface. This 
*     interface allows for the client to map through the 2D UArray by 
*     either iterating through columns or iterating through rows.
*/

#include "uarray.h"
#include<stdio.h>
#include<stdlib.h>
#include<assert.h>
#ifndef UArray2_INCLUDED
#define UArray2_INCLUDED

struct UArray2_T;
typedef struct UArray2_T *UArray2_T;

UArray2_T UArray2_new(int width, int height, int size);
void *UArray2_at(UArray2_T UArray2, int col, int row);
void UArray2_map_row_major(UArray2_T UArray2, void (*apply)(int i, int j,
                           UArray2_T a, void *p1, void*p2), void *cl);
void UArray2_map_col_major(UArray2_T UArray2, void (*apply)(int i, int j,
                           UArray2_T a, void *p1, void *p2), void *cl);
int UArray2_width(UArray2_T UArray2);
int UArray2_height(UArray2_T UArray2);
int UArray2_size(UArray2_T UArray2);
void UArray2_free(UArray2_T *UArray2);

#undef typedef
#endif
