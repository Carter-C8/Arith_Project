/*
*     uarray2.c
*     by Carter Ng-Yu and Priyanka Onta 9/25/25
*     iii
*
*     Acts as the implementation of an unboxed 2D array. Uses a 1D UArray under
*     the hood to represent a 2D array. Accesses elements using [x, y] in the
*     1D Uarray with the formula (x * UArray2.Width + y)
*/

#include "uarray2.h"

/* Struct definition for our UArray2 implementation */
struct UArray2_T {
       int width;
       int height;
       char size;
       UArray_T hansonUArray;
};

/**********UArray2_new********
*
* Allocates, initalizes, and returns a new UArray2
*
* Parameters:
*     int width: How many rows are in the UArray
*     int height: How many columns are in the UArray
*     int size: How many bytes each element/index occupies
*
* Return: A new UArray2
*
* Expects:
*       int width and height can't be negative integers
*       int size should be positive int of the size of the element we're storing
* Notes:
*       May CRE if malloc fails
*       May CRE if width, height, or size are negative integers
************************/
UArray2_T UArray2_new(int width, int height, int size)
{
        assert(width >= 0 && height >= 0 && size >= 0);

        /* Create a 1D-UArray and allocate our 2D-UArray Struct*/
        UArray_T myArray = UArray_new(width * height, size);
        UArray2_T myStruct = (struct UArray2_T *)
                            (malloc(sizeof(struct UArray2_T)));
        assert(myStruct != NULL);

        myStruct->hansonUArray = myArray;
        myStruct->width = width;
        myStruct->height = height;
        myStruct->size = size;

        return myStruct;
}

/**********UArray2_map_row_major********
*
* Iterates through the UArray2 calling apply() on every element, with column
* indicies varying more rapidly than row indicies
*
* Parameters:
*     T UArray2: The UArray2 to iterate through
*
*     void apply(int i, int j, UArray2_T a, void *p1, void *p2): A pointer to 
*               the function to call on every element, where i is the column, 
*               j is the row, a is the UArray2 that we're iterating through, 
*               *p1 is a void pointer to what's stored in [i, j], and *p2 is a 
*               void pointer to the extra data the client wants to pass 
*     
*     void *cl: a void pointer that allows the client to pass along any data 
*               that is required for their apply() function
*
* Return: nothing
*
* Expects:
*       UArray2 is a valid UArray2 and does not point to NULL
*       apply() to be a valid function pointer and does not point to NULL
* Notes:
*       May CRE if T UArray2 is NULL
*       May CRE if apply is NULL
*      
************************/
void UArray2_map_row_major(UArray2_T UArray2, void (*apply)(int i, int j,
                          UArray2_T a, void *p1, void *p2), void *cl)
{
        assert(UArray2 != NULL);
        assert(apply != NULL);
      
        /* j represents the row index and i represents the column index */
        for(int j = 0; j < UArray2->height; j++) {
                for(int i = 0; i < UArray2->width; i++){
                        void *p1 = UArray2_at(UArray2, i, j);
                        apply(i, j, UArray2, p1, cl);
                }
        }
}

/**********UArray2_map_col_major********
*
* Iterates through the UArray2 calling apply() on every element, with row
* indicies varying more rapidly than column indicies
*
* Parameters:
*     T UArray2: The UArray2 to iterate through
*
*     void apply(int i, int j, UArray2_T a, void *p1, void *p2): A pointer to 
*               the function to call on every element, where i is the column, 
*               j is the row, a is the UArray2 that we're iterating through, 
*               *p1 is a void pointer to what's stored in [i, j], and *p2 is a 
*               void pointer to the extra data the client wants to pass 
*     
*     void *cl: a void pointer that allows the client to pass along any data 
*               that is required for their apply() function
*
* Return: nothing
*
* Expects:
*       UArray2 is a valid UArray2 and does not point to NULL
*       apply() to be a valid function pointer and does not point to NULL
* Notes:
*       May CRE if T UArray2 is NULL
*       May CRE if apply() is NULL
*      
************************/
void UArray2_map_col_major(UArray2_T UArray2, void (*apply)(int i, int j,
                      UArray2_T a, void *p1, void *p2), void *cl)
{
        assert(UArray2 != NULL);
        assert(apply != NULL);

        /* i represents the column index and j represents the row index */
        for(int i = 0; i < UArray2->width; i++) {
                for(int j = 0; j < UArray2->height; j++) {
                        void *p1 = UArray2_at(UArray2, i, j);
                        apply(i, j, UArray2, p1, cl);
                }
        }
}

/**********UArray2_at********
*
* Identify and return the element at a specific index
*
* Parameters:
*     T UArray2: The UArray2 to retrieve the element from
*     int col: The column of the desired index in the UArray2
*     int row: The row of the desired index in the UArray2
*
* Return: A void pointer to the element at the specific index
*
* Expects:
*       UArray2 is a valid UArray2 and does not point to NULL
*       int col and int row are both greater than or equal to 0
*       int col and int row correspond to a valid index
* Notes:
*       May return NULL if there is nothing stored in the desired index
*       May CRE if provided index does not exist in the UArray2
*       May CRE if T UArray2 is NULL
*      
************************/
void *UArray2_at(UArray2_T UArray2, int width, int height)
{
        assert(UArray2 != NULL);
        assert(width < UArray2->width && height < UArray2->height);
        assert(width >= 0 && height >= 0);

        int index = height * (UArray2->width) + width;
        return UArray_at(UArray2->hansonUArray, index);
}

/**********UArray2_width********
*
* Return the width of the UArray 
*
* Parameters:
*        T UArray2: the UArray we want to get the width of
*    
*
* Return: The width of the UArray
*
* Expects:
*       UArray2 is a valid UArray2 and does not point to NULL
*  
* Notes:
*       May CRE if UArray2 is NULL
*   
************************/
int UArray2_width(UArray2_T UArray2)
{
        assert(UArray2 != NULL);
        return UArray2->width;
}

/**********UArray2_height*******
*
* Return the height of the UArray 
*
* Parameters:
*        T UArray2: the UArray we want to get the height of
*    
*
* Return: The height of the UArray
*
* Expects:
*       UArray2 is a valid UArray2 and does not point to NULL
*
* Notes:
*       May CRE if UArray2 is NULL
*
************************/
int UArray2_height(UArray2_T UArray2)
{
        assert(UArray2 != NULL);
        return UArray2->height;
}

/**********UArray2_size********
*
* Return the number of bytes allocated to be stored in one slot of the UArray2
*
* Parameters:
*       T UArray2: the UArray2 we want to get the size of a slot of
*    
* Return: The number of bytes allocated to be stored in one slot of the UArray2
*
* Expects:
*       T UArray2 should have memory allocated for each slot
* Notes:
*       May CRE if T UArray2 is NULL
*
************************/
int UArray2_size(UArray2_T UArray2)
{
        assert(UArray2 != NULL);
        return UArray2->size;
}




/**********UArray2_free********
*
* Frees the memory allocated in the UArray2
*
* Parameters: T
*        *UArray2: A pointer to the UArray2 that we want to free
*    
* Return: nothing
*
* Expects:
*        Pointer to a valid UArray2
*        Pointer to a pointer to a valid UArray2
*  
* Notes:
*       CRE if UArray or *UArray is NULL
************************/
void UArray2_free(UArray2_T *UArray2)
{   
        assert(UArray2 != NULL);
        assert(*UArray2 != NULL);
        UArray_T addressP = (*UArray2)->hansonUArray;
        UArray_free(&addressP);
        free(*UArray2);
}
