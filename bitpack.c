/*
*     bitpack.c
*     by Carter Ng-Yu and Carlos Schober 10/21/25
*     arith
*
*       Acts as the implementation of bitpack.h, which provides various
*     functions for interacting with an int64_t and uint64_t. 
*       These functions include getting and inserting smaller segments of bits
*     existing within a larger int64_t so that the said 64 bits can hold many
*     different peices of information than just an integer.
*
*/

#include "bitpack.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <inttypes.h>
#include <math.h>
#include "assert.h"
#include "except.h"

Except_T Bitpack_Overflow = { "Overflow packing bits" };

/* Helper Functions */
void print_s(int64_t bits);
void print_u(int64_t bits);
uint64_t ushift_l(uint64_t bits, unsigned shift);
uint64_t ushift_r(uint64_t bits, unsigned shift);
int64_t sshift_l(int64_t bits, unsigned shift);
int64_t sshift_r(int64_t bits, unsigned shift);

/********** print_s ********
* print_s() prints the Big-Endian binary representation of a given int64_t
*
* Parameters:
*      int64_t bits: copy of 64 bits to be printed to stdout
*
* Return: 
*       Output in stdout
*
* Expects:
*       None
*
* Notes:
*       Will also print a new line.
************************/
void print_s(int64_t bits)
{
        /* Create buffer to hold values before printing */
        int buffer[64];

        /* Iterate over bits (right-to-left) to place values in buffer */
        for(int i = 63; i >= 0; i--){
                buffer[i] = abs((int)(bits % 2));
                bits = bits >> 1;
        }

        /* Iterate over buffer (left-to-right) to print binary */
        for (int i = 0; i < 64; i++)
        {
                printf("%i", buffer[i]);
        }
    
        printf("\n");
}

/********** print_u ********
* print_u() prints the Big-Endian binary representation of a given uint64_t
*
* Parameters:
*      uint64_t bits: copy of 64 bits to be printed to stdout
*
* Return: 
*       Output in stdout
*
* Expects:
*       None
*
* Notes:
*       Will also print a new line.
************************/
void print_u(int64_t bits)
{
        /* Create buffer to hold values before printing */
        int buffer[64];

        /* Iterate over bits (right-to-left) to place values in buffer */
        for(int i = 63; i >= 0; i--){
                buffer[i] = abs((int)(bits % 2));
                bits = bits >> 1;
        }

        /* Iterate over buffer (left-to-right) to print binary */
        for (int i = 0; i < 64; i++)
        {
                printf("%i", buffer[i]);
        }
    
        printf("\n");

}

/********** ushift_l ********
* ushift_l() returns a given uint64_t after being shifted left a 
*            provided amount.
*
* Parameters:
*      uint64_t bits: copy of a uint64_t
*      unsigned shift: the requested amount to shift the bits left
*
* Return: 
*       A new uint64_t, which is a copy of bits, only now shifted 
*       left shift times.
*
* Expects:
*       None
*
* Notes:
*       If shifts is greater than 63, this will return 0
************************/
uint64_t ushift_l(uint64_t bits, unsigned shift)
{
        for (unsigned i = 0; i < shift; i++) {
                /* Shift bits left one bit, leaving a zero at the 
                   leftmost spot */
                bits *= 2;
        }
        return bits;
}

/********** ushift_r ********
* ushift_r() returns a given uint64_t after being shifted right a 
*            provided amount.
*
* Parameters:
*      uint64_t bits: copy of a uint64_t
*      unsigned shift: the requested amount to shift the bits right
*
* Return: 
*       A new uint64_t, which is a copy of bits, only now shifted 
*       right shift times.
*
* Expects:
*       None
*
* Notes:
*       If shifts is greater than 63, this will return 0
************************/
uint64_t ushift_r(uint64_t bits, unsigned shift)
{
        for (unsigned i = 0; i < shift; i++) {
                /* Shift bits right one bit, leaving a zero at the 
                   rightmost spot */
                bits /= 2;
        }
        return bits;
}

/********** sshift_l ********
* sshift_l() returns a given int64_t after being shifted left a 
*            provided amount.
*
* Parameters:
*      int64_t bits: copy of a int64_t
*      unsigned shift: the requested amount to shift the bits left
*
* Return: 
*       A new int64_t, which is a copy of bits, only now shifted 
*       left shift times.
*
* Expects:
*       None
*
* Notes:
*       If shifts is greater than 63, this will return 0
************************/
int64_t sshift_l(int64_t bits, unsigned shift)
{
        for (unsigned i = 0; i < shift; i++) {
                /* Use shift operator incrementally to avoid large 
                   shift errors */
                bits = bits << 1;
        }
        return bits;
}

/********** sshift_r ********
* sshift_r() returns a given int64_t after being shifted right a 
*            provided amount.
*
* Parameters:
*      int64_t bits: copy of a int64_t
*      unsigned shift: the requested amount to shift the bits right
*
* Return: 
*       A new int64_t, which is a copy of bits, only now shifted 
*       right shift times.
*
* Expects:
*       None
*
* Notes:
*       Right-side behavior of the returned int64_t will vary depending 
*       on the negativity of bits. If bits is positive, the right spaces
*       created by the shift function will be 0. If bits is negative, the
*       right spaces created by the shift functions will be 1.
*       This applyes to shifts greater than 63. In this case either 0 
*       (for bits >= 0) or -1 (for bits < 0) will be returned.
************************/
int64_t sshift_r(int64_t bits, unsigned shift)
{
        for (unsigned i = 0; i < shift; i++) {
                /* Use shift operator incrementally to avoid large 
                   shift errors */
                bits = bits >> 1;
        }
        return bits;
}

/********** Bitpack_fitsu ********
* Bitpack_fitsu() Checks if a provided uint64_t can be recorded in a provided
*       number of bits.
*
* Parameters:
*      uint64_t n: A uint64_t to be checked
*      unsigned width: The number of bits to check if n can be stored in
*
* Return: 
*       A bool answering if the recorded information in the provided uint64_t 
*       can be recorded in width many bits.
*
* Expects:
*       width <= 64
*
* Notes:
*       None
************************/
bool Bitpack_fitsu(uint64_t n, unsigned width)
{
        assert(width <= 64);
        long unsigned numb = 0;
        assert(n >= numb);
        
        /* Check if n is less that the first uint64_t that doesn't fit 
           in width */
        unsigned maxVal = (sshift_l((uint64_t)1, width));
        return n < maxVal;
}

/********** Bitpack_fitss ********
* Bitpack_fitss() Checks if a provided int64_t can be recorded in a provided
*       number of bits.
*
* Parameters:
*      int64_t n: A int64_t to be checked
*      unsigned width: The number of bits to check if n can be stored in
*
* Return: 
*       A bool answering if the recorded information in the provided int64_t 
*       can be recorded in width many signed bits.
*
* Expects:
*       width <= 64
*
* Notes:
*       None
************************/
bool Bitpack_fitss(int64_t n, unsigned width)
{
        assert(width <= 64);

        /* Get smallest possible positive value that cannot be stored 
           in width */
        int maxVal = (sshift_l((uint64_t)1, width - 1));

        /* Check that n is less than maxVal and, if negative, it can fit 
           width so that the leftmost bit is 1 */
        return n < maxVal && n >= -maxVal;
}

/********** Bitpack_getu ********
* Bitpack_getu() Retreives an unsigned value from a given uint64_t 
*       at the given width and least significant bit.
*
* Parameters:
*      uint64_t word: A uint64_t from which a value will be extracted
*      unsigned width: The size in bits of the value to be extracted
*      unsigned lsb: The index of the least significant bit of the 
*               value to be extracted within the uint64_t
*
* Return: 
*       An int64_t representing the signed value represented in the 
*       width and lsb of the original word.
*       
*
* Expects:
*       (width + lsb) <= 64
*
* Notes:
*       None
************************/
uint64_t Bitpack_getu(uint64_t word, unsigned width, unsigned lsb)
{
        
        assert((width + lsb) <= 64);
        if (width == 0) {
                return 0;
        }
        
        /* Make mask of ones for width leftmost bits */
        uint64_t mask = (sshift_l((uint64_t)1, width)) - 1;

        /* Line up the word with the mask */
        word = ushift_r(word, lsb);

        word &= mask;
        return word;
        
}

/********** Bitpack_gets ********
* Bitpack_gets() Retreives a signed value from a given uint64_t at the 
*       given width and least significant bit.
*
* Parameters:
*      uint64_t word: A uint64_t from which a value will be extracted
*      unsigned width: The size in bits of the value to be extracted
*      unsigned lsb: The index of the least significant bit of the 
*               value to be extracted within the uint64_t
*
* Return: 
*       A uint64_t representing the unsigned value represented in the 
*       width and lsb of the original word.
*       
*
* Expects:
*       (width + lsb) <= 64
*
* Notes:
*       None
************************/
int64_t Bitpack_gets(uint64_t word, unsigned width, unsigned lsb)
{
        assert((width + lsb) <= 64);
        if (width == 0) {
                return 0;
        }

        /* Make mask of ones for width leftmost bits */
        uint64_t mask = ((uint64_t)1 << width) - 1;

        /* Line up the word with the mask */
        word = sshift_r(word, lsb);

        word &= mask;

        /* Use int64_t shift functionality to fill left side with 1s
           if the the word is negative */
        int64_t output = (int64_t)word;
        output = sshift_l(output, 64 - width);
        output = sshift_r(output, 64 - width);

        return output;
}

/********** Bitpack_newu ********
* Bitpack_newu() Inserts a provided uint64_t held in width many bits
*       into another uint64_t at the given least signficant bit.
*
* Parameters:
*      uint64_t word: A uint64_t into which we will insert bits
*      unsigned width: The size in bits used to represent the inserted value
*      unsigned lsb: The index in word that the least significant bit of 
*               value will reside in.
*      uint64_t value: The unsigned bit representation of the value that will
*               be inserteted in word.
*
* Return: 
*       A uint64_t representing the result of inserting value into word at the
*       given lsb and width.
*       
* Expects:
*       (width + lsb) <= 64
*       If the bit representation for the given value does not fit into width
*       many bits, a Bitpack_Overflow error will be raised.
*
* Notes:
*       None
************************/
uint64_t Bitpack_newu(uint64_t word, unsigned width, unsigned lsb, 
                      uint64_t value)
{
        if (!Bitpack_fitsu(value, width)) {
                RAISE(Bitpack_Overflow);
        }
        assert(width <= 64);
        assert((width + lsb) <= 64);
        if (width == 0) {
                return 0;
        } 

        /* Create mask covering assigned lsb and width */
        uint64_t widthValue = ((uint64_t)1 << width) - 1;
        uint64_t mask = ushift_l(widthValue, lsb);

        /* Shift value so that it lines up with mask and word */
        value = ushift_l(value, lsb);

        /* Isolate value bits in area */
        value &= mask;

        /* Invalidate word bits in area */
        word &= ~mask;

        /* Merge */
        word |= value;
        return word;
}

/********** Bitpack_news ********
* Bitpack_news() Inserts a provided int64_t held in width many bits
*       into a uint64_t at the given least signficant bit.
*
* Parameters:
*      uint64_t word: A uint64_t into which we will insert bits
*      unsigned width: The size in bits used to represent the inserted value
*      unsigned lsb: The index in word that the least significant bit of 
*               value will reside in.
*      int64_t value: The signed bit representation of the value that will
*               be inserteted in word.
*
* Return: 
*       A uint64_t representing the result of inserting value into word at the
*       given lsb and width.
*       
* Expects:
*       (width + lsb) <= 64
*       If the signed bit representation for the given value does not fit into 
*       width many bits, a Bitpack_Overflow error will be raised.
*
* Notes:
*       None
************************/
uint64_t Bitpack_news(uint64_t word, unsigned width, unsigned lsb, 
                      int64_t value)
{
        if (!Bitpack_fitss(value, width)) {
                RAISE(Bitpack_Overflow);
        }
        assert(width <= 64);
        assert((width + lsb) <= 64);
        if (width == 0) {
                return 0;
        } 

        /* Convert value to a uint64_t to avoid errors in merging
           uint64_t with int64_t */
        uint64_t newValue = value;

        /* Create mask covering assigned lsb and width */
        uint64_t widthValue = ((uint64_t)1 << width) - 1;
        uint64_t mask = ushift_l(widthValue, lsb);

        /* Shift value so that it lines up with mask and word */
        newValue = ushift_l(newValue, lsb);

        /* Isolate value bits in area */
        newValue &= mask;

        /* Invalidate word bits in area */
        word &= ~mask;

        /* Merge */
        word |= newValue;
        return word;
}