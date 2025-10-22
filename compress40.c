/*
*     compress40.c
*     by Carter Ng-Yu and Carlos Schober 10/21/25
*     arith
*
*     Acts as the implementation of compress40.h which compresses or
*     decompresses a provided PPM image. Compression will print out the header 
*     and 32-bit code words to stdout or a provided output file. Decompression 
*     will write the PPM image to stdout or a provided output file.
*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "assert.h"
#include <stdbool.h>
#include <math.h>
#include "pnm.h"
#include "a2methods.h"
#include "arith40.h"
#include "a2plain.h"
#include "compress40.h"
#include "uarray.h"
#include "bitpack.h"

/* COMPRESSION */
void compress40(FILE *input);

/* HELPERS */
Pnm_ppm checkEdges(Pnm_ppm image);
void transferRGBData(int col, int row, A2Methods_UArray2 a, void *currPixel, 
                  void *pnm);
Pnm_ppm unsignedToFloats(Pnm_ppm image);
void unsignedToFloatsApply(int col, int row, A2Methods_UArray2 a, void 
                           *currPixel, void *pnm);
Pnm_ppm rgbFloatsToCvcs(Pnm_ppm image);
void rgbFloatsToCvcsApply(int col, int row, A2Methods_UArray2 a, 
                          void *currPixel, void *pnm);
Pnm_ppm cvcsToCvcsBlocks(Pnm_ppm image);
void cvcsToCvcsBlocksApply(int col, int row, A2Methods_UArray2 a, 
                       void *currPixel, void *pnm);
Pnm_ppm cvcsBlocksToBitpacks(Pnm_ppm cvcsBlocks);
void cvcsBlocksToBitpacksApply(int col, int row, A2Methods_UArray2 a, 
                       void *currPixel, void *pnm);
void bitpacksToOutput(Pnm_ppm image);
void bitpacksToOutputApply(int col, int row, A2Methods_UArray2 arr, 
                       void *currPixel, void *file);

/* DECOMPRESSION */
void decompress40(FILE *input);

/* HELPERS */
Pnm_ppm floatsToUnsigned(Pnm_ppm image);
void floatsToUnsignedApply(int col, int row, A2Methods_UArray2 a, 
                           void *currPixel, void *pnm);
Pnm_ppm cvcsToRgbFloats(Pnm_ppm image);
void cvcsToRgbFloatsApply(int col, int row, A2Methods_UArray2 a, 
                          void *currPixel, void *pnm);
Pnm_ppm cvcsBlocksToCvcs(Pnm_ppm image);
void cvcsBlocksToCvcsApply(int col, int row, A2Methods_UArray2 a, 
                           void *currPixel, void *pnm);
Pnm_ppm bitpacksToCvcsBlocks(Pnm_ppm image);
void bitpacksToCvcsBlocksApply(int col, int row, A2Methods_UArray2 a, 
                               void *currPixel, void *pnm);
Pnm_ppm inputToBitpacks(FILE *fp);
void inputToBitpacksApply(int col, int row, A2Methods_UArray2 arr, 
                          void *currPixel, void *file);

float ensureRange(float value, float min, float max);

/* Struct to represent the RGB values of a pixel as floats */
struct rgbFloatPixel {
        float r;
        float g;
        float b;
};

/* Struct to represent the RGB floats of a pixel as Component Video Color 
   Space Values */
struct cvcs {
        float pb;
        float pr;
        float y;
};

/* Struct to represent the CVCS values/averages of a 2x2 block of pixels */
struct cvcsBlock {
        float pb;
        float pr;
        float y1;
        float y2;
        float y3;
        float y4;
};

/********** compress40 ********
*
* Reads in a provided PPM file, compresses the PPM, then prints a header and
* the compressed image to stdout.
*
* Parameters:
*      FILE *input              file pointer to the provided PPM file
*
* Return: 
*       nothing
*
* Expects:
*       a valid PPM to be stored in the input file
*
* Notes:
*      WILL CRE if an invalid PPM or a non-PPM is provided
*    
************************/
void compress40(FILE *input)
{
        /* default to UArray2 methods */
        A2Methods_T methods = uarray2_methods_plain;
        assert(methods != NULL);

        Pnm_ppm image = Pnm_ppmread(input, methods);

        /* Compression */
        /* Take out extra odd edges */
        image = checkEdges(image);
        /* Convert unsigned RGB to Floats */
        image = unsignedToFloats(image);
        /* Convert Float RGB to CVCS (PR, PB, Y) */
        image = rgbFloatsToCvcs(image);
        /* Convert CVCS to CVCS 2x2 BLOCKS (Y1, Y2, Y3, Y4, PB, PR) */
        image = cvcsToCvcsBlocks(image);
        /* Convert CVCS BLOCKS to Bitpacks (a, b, c, d, Pr index, Pb index) */
        image = cvcsBlocksToBitpacks(image);
        /* Print header and raster of 32-bit code-words to stdout */
        bitpacksToOutput(image);

        Pnm_ppmfree(&image);
}

/********** checkEdges ********
*
* Checks the edges of the provided pnm_ppm image, trimming the image to ensure 
* there are an even amount of rows and even amount of columns
*
* Parameters:
*      pnm_ppm image:           image that we want to check/trim the edges of
*
* Return: 
*       Returns a Pnm_ppm that holds the newly trimmed image with an even
*       amount of rows and an even amount of columns
*
* Expects:
*       Expects Pnm_ppm image to not point to NULL and contain a valid image
*
* Notes:
*       Will return the original image if the # of rows and # of cols is 
*       already even
*       Will CRE if image points to NULL
*    
************************/
Pnm_ppm checkEdges(Pnm_ppm image)
{
        assert(image != NULL);

        /* If width and height are both even, we can just return the original
           ppm as we don't have to cut off any odd rows or columns */
        if ((image->width % 2 == 0) && (image->height % 2 == 0)) {
                return image;
        }

        /* Cut off odd row or column and create a new UArray2 with updated
           dimensions */
        image->width -= image->width % 2;
        image->height -= image->height % 2;
        A2Methods_UArray2 evenedImage = image->methods->new(image->width,
                                                            image->height, 
                                                       sizeof(struct Pnm_rgb));

        /* Map over the original Image and transfer data to the new UArray2,
           then return a pnm with the updated UArray2 */
        A2Methods_UArray2 ogImage = image->pixels;
        image->pixels = evenedImage;
        image->methods->map_default(ogImage, transferRGBData, &image);
        image->methods->free(&ogImage);

        return image;
}

/********** transferRGBData ********
*
* An apply function that maps through one UArray2, transfering the data into
* a separate UArray2. 
*
* Parameters:
*      int col:                 the curr col of the UArray2 we're mapping
*      int row:                 the curr row of the UArray2 we're mapping
*      A2Methods_UArray2 a:     the first UArray2 we are transfering from
*      void *currPixel:         the curr pixel of the Uarray2 we're mapping
*      void *pnm:               pnm_ppm containing the UArray2 we are 
*                               transferring data into
*
* Return: 
*       Nothing
*
* Expects:
*
* Notes:
*       Skips over rows or columns that do not exist in the new UArray2
*    
************************/
void transferRGBData(int col, int row, A2Methods_UArray2 a, void *currPixel, 
                  void *pnm)
{
        Pnm_ppm *image = pnm;
        /* Check the index bounds to ensure that they exist within the trimmed
           UArray2 */
        if (col < (*image)->methods->width((*image)->pixels) && 
            row < (*image)->methods->height((*image)->pixels)) {
                /* Transfer pixel data to new UArray2 */
                struct Pnm_rgb *curr = currPixel;
                struct Pnm_rgb *dest = (*image)->methods->at((*image)->pixels, 
                                                             col, row);
                *dest = *curr;
        }
        (void)a;
}

/********** unsignedToFloats ********
*
* Converts the unsigned RGB values of the image into RGB float values
*
* Parameters:
*      pnm_ppm image:           image to convert unsigned RGB to RGB floats
*
* Return: 
*       Returns a Pnm_ppm that holds a new UArray2 containing RGB floats
*       instead of unsigned RGB
*
* Expects:
*       Expects Pnm_ppm image to not point to NULL and contain a valid image
*
* Notes:
*       Will CRE if image points to NULL
*    
************************/
Pnm_ppm unsignedToFloats(Pnm_ppm image)
{
        assert(image != NULL);
        /* Create a new UArray2 that will store the RGBs as floats */
        A2Methods_UArray2 rgbFloats = image->methods->new(image->width, 
                                                          image->height, 
                                                 sizeof(struct rgbFloatPixel));

        /* Map through and convert RGB to floats storing in the new UArray2,
           then return an updated Pnm_ppm containing UArray2 storing floats */
        A2Methods_UArray2 unsignedRGB = image->pixels;
        image->pixels = rgbFloats;
        image->methods->map_default(unsignedRGB, unsignedToFloatsApply, &image);
        image->methods->free(&unsignedRGB);

        return image;
}

/********** unsignedToFloatsApply ********
*
* An apply function that maps through one UArray2, converting unsigned RGB
* pixels into RGB floats, storing in a separate UArray2
*
* Parameters:
*      int col:                 the curr col of the UArray2 we're mapping
*      int row:                 the curr row of the UArray2 we're mapping
*      A2Methods_UArray2 a:     the UArray2 storing unsigned RGB pixels
*      void *currPixel:         the curr unsigned RGB pixel of the Uarray2 
*                               we're mapping through (a)
*      void *pnm:               pnm_ppm containing the UArray2 we are 
*                               transferring converted float RGB pixels to
*
* Return: 
*       Nothing
*
* Expects:
*
* Notes:
*    
************************/
void unsignedToFloatsApply(int col, int row, A2Methods_UArray2 a, 
                           void *currPixel, void *pnm)
{
        /* Divide unsigned RGB by denominators to convert to floats */
        Pnm_ppm *image = pnm;
        Pnm_rgb currRGB = currPixel;
        float r1 = (float)currRGB->red / (*image)->denominator;
        float g1 = (float)currRGB->green / (*image)->denominator;
        float b1 = (float)currRGB->blue / (*image)->denominator;
        
        /* Initialize RGB Float Struct with new values and set RGBFloats UArray
           to point to it*/
        struct rgbFloatPixel newPixel;
        newPixel.r = r1;
        newPixel.g = g1;
        newPixel.b = b1;

        struct rgbFloatPixel *dest = (*image)->methods->at((*image)->pixels, 
                                                           col, row);
        *dest = newPixel;
        (void)a;
}

/********** rgbFloatsToCvcs ********
*
* Converts the RGB float values of the image into cvcs values (pr, pb, y)
*
* Parameters:
*      pnm_ppm image:           image to convert RGB floats to cvcs
*
* Return: 
*       Returns a Pnm_ppm that holds a new UArray2 containing cvcs (pr, pb, y)
*       instead of RGB floats
*
* Expects:
*       Expects Pnm_ppm image to not point to NULL and contain a valid image
*
* Notes:
*       Will CRE if image points to NULL
*    
************************/
Pnm_ppm rgbFloatsToCvcs(Pnm_ppm image)
{
        assert(image != NULL);
        /* Create a new UArray2 that will store the cvcs */
        A2Methods_UArray2 cvcs = image->methods->new(image->width, 
                                                          image->height, 
                                                   sizeof(struct cvcs));
        /* Map through and convert floats to cvcs storing in the new UArray2, 
           then return an updated Pnm_ppm containing UArray2 storing cvcs */ 
        A2Methods_UArray2 rgbFloats = image->pixels;
        image->pixels = cvcs;
        image->methods->map_default(rgbFloats, rgbFloatsToCvcsApply, &image);
        image->methods->free(&rgbFloats);

        return image;
}

/********** rgbFloatsToCvcsApply ********
*
* An apply function that maps through one UArray2, converting RGB float pixels
* into RGB cvcs (y, pb, pr), storing in a separate UArray2
*
* Parameters:
*      int col:                 the curr col of the UArray2 we're mapping
*      int row:                 the curr row of the UArray2 we're mapping
*      A2Methods_UArray2 a:     the UArray2 storing RGB float pixels
*      void *currPixel:         the curr RGB float pixel of the Uarray2 
*                               we're mapping through (a)
*      void *pnm:               pnm_ppm containing the UArray2 we are 
*                               transferring converted cvcs pixels to
*
* Return: 
*       Nothing
*
* Expects:
*
* Notes:
*    
************************/
void rgbFloatsToCvcsApply(int col, int row, A2Methods_UArray2 a, 
                          void *currPixel, void *pnm)
{
        Pnm_ppm *image = pnm;
        struct rgbFloatPixel *currRGB = currPixel;

        /* Convert RGB floats into cvcs (y, pb, pr) */
        float y = 0.299 * currRGB->r + 0.587 * currRGB->g + 0.114 * currRGB->b;
        float pb = -0.168736 * currRGB->r - 0.331264 * currRGB->g + 0.5 * 
                   currRGB->b;
        float pr = 0.5 * currRGB->r - 0.418688 * currRGB->g - 0.081312 * 
                   currRGB->b;
        
        /* Initialize cvcs Struct with new values and set CVCS UArray2
           to point to it */
        struct cvcs newPixel;
        newPixel.y = y;
        newPixel.pb = pb;
        newPixel.pr = pr;
        struct cvcs *dest = (*image)->methods->at((*image)->pixels, col, row);
        *dest = newPixel;
        (void)a;
}

/********** cvcsToCvcsBlocks ********
*
* Converts 2x2 blocks of cvcs pixels into average values of the 2x2 block
*
* Parameters:
*      pnm_ppm image:         image to convert 2x2 blocks of cvcs into averages
*
* Return: 
*       Returns a Pnm_ppm that holds a new UArray2 containing cvcsBlocks 
*       (pr, pb, y1, y2, y3, y4) instead of cvcs
*
* Expects:
*       Expects Pnm_ppm image to not point to NULL and contain a valid image
*
* Notes:
*       Will CRE if image points to NULL
*    
************************/
Pnm_ppm cvcsToCvcsBlocks(Pnm_ppm image)
{
        assert(image != NULL);
        /* Create a new UArray2 that will store the cvcs */
        A2Methods_UArray2 cvcsBlocks = image->methods->new(image->width / 2, 
                                                          image->height / 2, 
                                                   sizeof(struct cvcsBlock));

        /* Map through and convert cvcs to cvcsBlocks storing in the new 
           UArray2, return a Pnm_ppm containing a UArray2 storing cvcsBlocks */
        A2Methods_UArray2 cvcs_uarray2 = image->pixels;
        image->pixels = cvcsBlocks;
        image->width /= 2;
        image->height /= 2;
        image->methods->map_default(cvcs_uarray2, cvcsToCvcsBlocksApply, 
                                    &image);
        image->methods->free(&cvcs_uarray2);

        return image;
        
}

/********** cvcsToCvcsBlocksApply ********
*
* An apply function that maps through a UArray2, converting 2x2 blocks of cvcs
* values into averages of those values
*
* Parameters:
*      int col:                 the curr col of the UArray2 we're mapping
*      int row:                 the curr row of the UArray2 we're mapping
*      A2Methods_UArray2 a:     the UArray2 storing cvcs pixels values
*      void *currPixel:         the curr cvcs pixel value of the Uarray2 
*                               we're mapping through (a)
*      void *pnm:               Pnm_ppm image containing methods and the
*                               UArray2 where struct cvcsBlocks are stored
*
* Return: 
*       Nothing
*
* Expects:
*
* Notes:
*    
************************/
void cvcsToCvcsBlocksApply(int col, int row, A2Methods_UArray2 a, 
                       void *currPixel, void *pnm)
{
        Pnm_ppm *image = pnm;
        /* Checking for the 4th pixel of every 2x2 block */
        if (((col % 2) == 1) && ((row % 2) == 1)) {
                struct cvcsBlock averages;
                /* Store every pixel from the block */
                struct cvcs *topLeft = (*image)->methods->at(a, col - 1, 
                                                                row - 1);
                struct cvcs *topRight = (*image)->methods->at(a, col, row - 1);
                struct cvcs *botLeft = (*image)->methods->at(a, col - 1, row);
                struct cvcs *botRight = currPixel;

                /* Ensure that all values are clamped to the acceptable range */
                /* Store all y values in our new struct cvcsBlock */
                averages.y1 = ensureRange(topLeft->y, 0, 1);
                averages.y2 = ensureRange(topRight->y, 0, 1);
                averages.y3 = ensureRange(botLeft->y, 0, 1);
                averages.y4 = ensureRange(botRight->y, 0, 1);
                /* Average pb and pr for the 2x2 block and store in averages */
                averages.pb = topLeft->pb + topRight->pb + botLeft->pb + 
                              botRight->pb;
                averages.pr = topLeft->pr + topRight->pr + botLeft->pr + 
                              botRight->pr;
                averages.pb /= 4;
                averages.pr /= 4;
                averages.pb = ensureRange(averages.pb, -0.5, 0.5);
                averages.pr = ensureRange(averages.pr, -0.5, 0.5);

                /* Set the corresponding index in the halved UArray2 to point
                   to the cvcsBlock */
                int blockCol = col / 2;
                int blockRow = row / 2;
                struct cvcsBlock *dest = (*image)->methods->at((*image)->pixels,
                                                               blockCol, 
                                                               blockRow);
                *dest = averages;
        }
}

/********** cvcsBlocksToBitpacks ********
*
* Converts averaged cvcs values of 2x2 blocks (cvcsBlocks) into 32-bit bitpacks
*
* Parameters:
*      Pnm_ppm image:         image to convert cvcsBlocks into bitpacks
*
* Return: 
*       Returns a Pnm_ppm that holds a new UArray2 containing bitpacks 
*       (a, b, c, d, Pr, Pb) instead of cvcsBlocks
*
* Expects:
*       Expects Pnm_ppm image to not point to NULL and contain a valid image
*
* Notes:
*       Will CRE if image points to NULL
*    
************************/
Pnm_ppm cvcsBlocksToBitpacks(Pnm_ppm image)
{
        assert(image != NULL);
        /* Create a new UArray2 that will store the bitpacks */
        A2Methods_UArray2 bitPacks = image->methods->new(image->width, 
                                                         image->height, 
                                                         sizeof(uint64_t));

        /* Map through and convert cvcsBlocks to bitpacks storing in the new 
           UArray2, return a Pnm_ppm containing a UArray2 storing bitpacks */
        A2Methods_UArray2 cvcsBlocks = image->pixels;
        image->pixels = bitPacks;
        image->methods->map_default(cvcsBlocks, cvcsBlocksToBitpacksApply, 
                                    &image);
        image->methods->free(&cvcsBlocks);

        return image;
}

/********** cvcsBlocksToBitpacksApply ********
*
* An apply function that maps through a UArray2, converting cvcsBlocks into
* bitpacks (a, b, c, d, Pr, Pb)
*
* Parameters:
*      int col:                 the curr col of the UArray2 we're mapping
*      int row:                 the curr row of the UArray2 we're mapping
*      A2Methods_UArray2 a:     the UArray2 storing cvcsBlocks
*      void *currPixel:         the curr cvcsBlock of the Uarray2 we're mapping
*                               through (a)
*      void *pnm:               Pnm_ppm image containing methods and the
*                               UArray2 where bitpacks are stored
*
* Return: 
*       Nothing
*
* Expects:
*
* Notes:
*    
************************/
void cvcsBlocksToBitpacksApply(int col, int row, A2Methods_UArray2 arr, 
                               void *currPixel, void *pnm)
{
        struct cvcsBlock *curr = currPixel;

        /* Calculate a, b, c, d and scale and clamp for bitpacks */
        uint64_t a = (uint64_t)round((curr->y4 + curr->y3 + curr->y2 + curr->y1)
                                     / 4.0 * 511);
        int64_t b = round(ensureRange((curr->y4 + curr->y3 - curr->y2 - 
                                       curr->y1) / 4.0, -0.3, 0.3) / 0.3 * 15);
        int64_t c = round(ensureRange((curr->y4 - curr->y3 + curr->y2 - 
                                       curr->y1) / 4.0, -0.3, 0.3) / 0.3 * 15);
        int64_t d = round(ensureRange((curr->y4 - curr->y3 - curr->y2 + 
                                       curr->y1) / 4.0, -0.3, 0.3) / 0.3 * 15);

        /* Add all values to bitpack and store in the UArray2 */
        uint64_t bitPack = 0;
        bitPack = Bitpack_newu(bitPack, 4, 0, 
                               Arith40_index_of_chroma(curr->pr));
        bitPack = Bitpack_newu(bitPack, 4, 4, 
                               Arith40_index_of_chroma(curr->pb));
        bitPack = Bitpack_news(bitPack, 5, 8, d);
        bitPack = Bitpack_news(bitPack, 5, 13, c);
        bitPack = Bitpack_news(bitPack, 5, 18, b);
        bitPack = Bitpack_newu(bitPack, 9, 23, a);

        Pnm_ppm *image = pnm;
        uint64_t *dest = (*image)->methods->at((*image)->pixels, col, row);
        *dest = bitPack;
        (void) arr;
}

/********** bitpacksToOutput ********
*
* Prints out the header and raster of bitpacks to stdout
*
* Parameters:
*      Pnm_ppm image:         contains header values and bitpacks to output
*
* Return: 
*       nothing
*
* Expects:
*       Expects Pnm_ppm image to not point to NULL
*
* Notes:
*       Will CRE if image points to NULL
*    
************************/
void bitpacksToOutput(Pnm_ppm image)
{
        assert(image != NULL);
        /* Print out header with original height and width */
        printf("COMP40 Compressed image format 2\n%u %u\n", image->width * 2, 
               image->height * 2);
        /* Print out 32 bit codewords */
        image->methods->map_default(image->pixels, bitpacksToOutputApply, 
                                    stdout);
}

/********** bitpacksToOutputApply ********
*
* An apply function that maps through a UArray2, printing bitpacks to output
*
* Parameters:
*      int col:                 the curr col of the UArray2 we're mapping
*      int row:                 the curr row of the UArray2 we're mapping
*      A2Methods_UArray2 a:     the UArray2 storing bitpacks
*      void *currPixel:         the curr bitpack of the Uarray2 we're mapping 
*                               through (a)
*      void *file:              file pointer to stdout to print output
*
* Return: 
*       Nothing
*
* Expects:
*
* Notes:
*    
************************/
void bitpacksToOutputApply(int col, int row, A2Methods_UArray2 arr, 
                       void *currPixel, void *file)
{
        /* Get current bitpack and iterate from Big-Endian Order printing
           4 bytes */
        uint64_t *curr = currPixel;
        for(int i = 0; i < 4; i++) {
                putchar(Bitpack_getu(*curr, 8, 24 - 8 * i));
        }
        (void)col;
        (void)row;
        (void)file;
        (void)arr;
}

/********** decompress40 ********
*
* Reads in a provided compressed PPM file, decompresses the PPM, then prints a 
* the decompressed PPM to stdout.
*
* Parameters:
*      FILE *input              file pointer to the provided compressed PPM file
*
* Return: 
*       nothing
*
* Expects:
*       a valid compressed PPM file to be stored in file input
*
* Notes:
*      WILL CRE if an invalid PPM or a non-PPM is provided
*    
************************/
void decompress40(FILE *input)
{
        /* default to UArray2 methods */
        A2Methods_T methods = uarray2_methods_plain;
        assert(methods != NULL);

        /* Decompression */
        /* Read in the input and create a Pnm_ppm to store the input */
        Pnm_ppm image = inputToBitpacks(input);
        /* Convert from Bitpacks to CVCS BLOCKS (Y1, Y2, Y3, Y4, PB, PR) */
        image = bitpacksToCvcsBlocks(image);
        /* Convert from CVCS Blocks to CVCS 2x2 pixels (PR, PB, Y, pnm)*/
        image = cvcsBlocksToCvcs(image);
        /* Convert from CVCS to RGB Floats */
        image = cvcsToRgbFloats(image);
        /* Convert from RGB Floats to RGB unsigned */
        image = floatsToUnsigned(image);

        /* Print the decompressed image to output */
        Pnm_ppmwrite(stdout, image);
        Pnm_ppmfree(&image);
}

/********** floatsToUnsigned ********
*
* Converts RGB float values to Unsigned RGB values
*
* Parameters:
*      Pnm_ppm image:         image to convert RGB floats to Unsigned RGB
*
* Return: 
*       Returns a Pnm_ppm that holds a new UArray2 containing Unsigned RGB
*
* Expects:
*       Expects Pnm_ppm image to not point to NULL and contain a valid image
*
* Notes:
*       Will CRE if image points to NULL
*    
************************/
Pnm_ppm floatsToUnsigned(Pnm_ppm image)
{
        assert(image != NULL);
        /* Create a UArray2 to hold the unsigned RGB values */
        A2Methods_UArray2 rgbUnsigned = image->methods->new(image->width, 
                                                            image->height, 
                                                        sizeof(struct Pnm_rgb));
        A2Methods_UArray2 floatsRGB = image->pixels;
        image->pixels = rgbUnsigned;

        /* Map through the RGB floats and convert to unsigned RGB */
        image->methods->map_default(floatsRGB, floatsToUnsignedApply, &image);
        image->methods->free(&floatsRGB);

        return image;
}

/********** floatsToUnsignedApply ********
*
* An apply function that maps through a UArray2, converting RGB floats into
* Unsigned RGB values
*
* Parameters:
*      int col:                 the curr col of the UArray2 we're mapping
*      int row:                 the curr row of the UArray2 we're mapping
*      A2Methods_UArray2 a:     the UArray2 storing RGB Float values
*      void *currPixel:         the curr RGB float pixel of the Uarray2 we're 
*                               mapping through (a)
*      void *pnm:               Pnm_ppm containing the methods and the UArray2
*                               we are storing Unsigned RGB values in
*
* Return: 
*       Nothing
*
* Expects:
*
* Notes:
*    
************************/
void floatsToUnsignedApply(int col, int row, A2Methods_UArray2 a, 
                           void *currPixel, void *pnm)
{
        /* Multiply float RGB by denominators to convert to unsigned */
        Pnm_ppm *image = pnm;
        struct rgbFloatPixel *currRGB = currPixel;
        unsigned r1 = currRGB->r * (*image)->denominator;
        unsigned g1 = currRGB->g * (*image)->denominator;
        unsigned b1 = currRGB->b * (*image)->denominator;
        
        /* Initialize RGB Struct with new values and set rgbUnsigned UArray2
           to point to it */
        struct Pnm_rgb newPixel;
        newPixel.red = r1;
        newPixel.green = g1;
        newPixel.blue = b1;

        Pnm_rgb dest = (*image)->methods->at((*image)->pixels, col, row);
        *dest = newPixel;
        (void)a;
}

/********** cvcsToRgbFloats ********
*
* Converts CVCS values to RGB Float values
*
* Parameters:
*      Pnm_ppm image:         image to convert CVCS values to RGB floats
*
* Return: 
*       Returns a Pnm_ppm that holds a new UArray2 containing RGB floats
*
* Expects:
*       Expects Pnm_ppm image to not point to NULL and contain a valid image
*
* Notes:
*       Will CRE if image points to NULL
*    
************************/
Pnm_ppm cvcsToRgbFloats(Pnm_ppm image)
{
        assert(image != NULL);
        /* Create a new UArray2 to hold the RGB values as floats */
        A2Methods_UArray2 rgbFloats = image->methods->new(image->width, 
                                                            image->height, 
                                                  sizeof(struct rgbFloatPixel));
        A2Methods_UArray2 cvcs = image->pixels;
        image->pixels = rgbFloats;

        /* Map through the UArray2 of CVCS values and convert to RGB floats */
        image->methods->map_default(cvcs, cvcsToRgbFloatsApply, &image);
        image->methods->free(&cvcs);
        return image;
}
/********** cvcsToRgbFloatsApply ********
*
* An apply function that maps through a UArray2, converting CVCS into
* RGB Float values
*
* Parameters:
*      int col:                 the curr col of the UArray2 we're mapping
*      int row:                 the curr row of the UArray2 we're mapping
*      A2Methods_UArray2 a:     the UArray2 storing CVCS values
*      void *currPixel:         the curr RGB CVCS pixel of the Uarray2 we're 
*                               mapping through (a)
*      void *pnm:               Pnm_ppm containing the methods and the UArray2
*                               we are storing RGB Floats values in
*
* Return: 
*       Nothing
*
* Expects:
*
* Notes:
*    
************************/
void cvcsToRgbFloatsApply(int col, int row, A2Methods_UArray2 a, 
                          void *currPixel, void *pnm)
{
        Pnm_ppm *image = pnm;
        struct cvcs *curr_cvcs = currPixel;
        /* Convert from CVCS (y, pb, pr) back into RGB floats */
        float r1 = ensureRange(1.0 * curr_cvcs->y + 0.0 * curr_cvcs->pb 
                                + 1.402 * curr_cvcs->pr, 0, 1);
        float g1 = ensureRange(1.0 * curr_cvcs->y - 0.344136 * curr_cvcs->pb 
                                - 0.714136 * curr_cvcs->pr, 0, 1);
        float b1 = ensureRange(1.0 * curr_cvcs->y + 1.772 * curr_cvcs->pb 
                                + 0.0 * curr_cvcs->pr, 0, 1);
        
        /* Initialize RGB Float Struct with new values and store in RGBFloats 
           UArray2 */
        struct rgbFloatPixel newPixel;
        newPixel.r = r1;
        newPixel.g = g1;
        newPixel.b = b1;

        struct rgbFloatPixel *dest = (*image)->methods->at((*image)->pixels, 
                                                           col, row);
        *dest = newPixel;
        (void)a;
}

/********** cvcsBlocksToCvcs ********
*
* Converts averaged cvcsBlocks into cvcs values
*
* Parameters:
*      Pnm_ppm image:         image to convert cvcsBlocks values to individual
*                             cvcs values
*
* Return: 
*       Returns a Pnm_ppm that holds a new UArray2 containing cvcs values
*
* Expects:
*       Expects Pnm_ppm image to not point to NULL and contain a valid image
*
* Notes:
*       Will CRE if image points to NULL
*    
************************/
Pnm_ppm cvcsBlocksToCvcs(Pnm_ppm image)
{
        assert(image != NULL);
        /* Make a new UArray2 to hold all the unaveraged cvcs pixel values */
        A2Methods_UArray2 blockedArray = image->methods->new(image->width, 
                                                             image->height, 
                                                           sizeof(struct cvcs));
        A2Methods_UArray2 cvcsBlocks = image->pixels;
        image->pixels = blockedArray;

        /* Iterate through the cvcsBlocks, converting them into individual cvcs
           values and storing them in the new UArray2 */
        image->methods->map_default(cvcsBlocks, cvcsBlocksToCvcsApply, &image);
        image->methods->free(&cvcsBlocks);

        return image;
}

/********** cvcsBlockstoCvcsApply ********
*
* An apply function that maps through a UArray2, converting cvcsBlocks into
* unaveraged, individual cvcs values
*
* Parameters:
*      int col:                 the curr col of the UArray2 we're mapping
*      int row:                 the curr row of the UArray2 we're mapping
*      A2Methods_UArray2 a:     the UArray2 storing CVCS values
*      void *currPixel:         the curr CVCSblock 2x2 of the Uarray2 we're 
*                               mapping through (a)
*      void *pnm:               Pnm_ppm containing the methods and the UArray2
*                               we are storing cvcs values in
*
* Return: 
*       Nothing
*
* Expects:
*
* Notes:
*    
************************/
void cvcsBlocksToCvcsApply(int col, int row, A2Methods_UArray2 a, 
                           void *currPixel, void *pnm)
{
        Pnm_ppm *image = pnm;
        struct cvcsBlock *block = currPixel;
        int c = 2 * col;
        int r = 2 * row;

        /* Get corresponding empty pixels in the UArray2 */
        struct cvcs *topLeft = (*image)->methods->at((*image)->pixels, c, r);
        struct cvcs *topRight = (*image)->methods->at((*image)->pixels, c + 1, 
                                                      r);
        struct cvcs *botLeft = (*image)->methods->at((*image)->pixels, c, 
                                                     r + 1);
        struct cvcs *botRight = (*image)->methods->at((*image)->pixels, c + 1, 
                                                      r + 1);

        /* Set pb, pr, and y values for the pixels, clamping them */
        topLeft->pb = ensureRange(block->pb, -0.5, 0.5);
        topRight->pb = ensureRange(block->pb, -0.5, 0.5);
        botLeft->pb = ensureRange(block->pb, -0.5, 0.5);
        botRight->pb = ensureRange(block->pb, -0.5, 0.5);

        topLeft->pr = ensureRange(block->pr, -0.5, 0.5);
        topRight->pr = ensureRange(block->pr, -0.5, 0.5);
        botLeft->pr = ensureRange(block->pr, -0.5, 0.5);
        botRight->pr = ensureRange(block->pr, -0.5, 0.5);
        
        topLeft->y = ensureRange(block->y1, 0, 1);
        topRight->y = ensureRange(block->y2, 0, 1);
        botLeft->y = ensureRange(block->y3, 0, 1);
        botRight->y = ensureRange(block->y4, 0, 1);

        (void)a;
}

/********** bitpacksToCvcsBlocks ********
*
* Converts bitpacks into cvcsBlocks
*
* Parameters:
*      Pnm_ppm image:         image to convert bitpacks into cvcsBlocks
*
* Return: 
*       Returns a Pnm_ppm that holds a new UArray2 containing cvcsBlocks 
*
* Expects:
*       Expects Pnm_ppm image to not point to NULL and contain a valid image
*
* Notes:
*       Will CRE if image points to NULL
*    
************************/
Pnm_ppm bitpacksToCvcsBlocks(Pnm_ppm image)
{

        assert(image != NULL);
        /* Make a new UArray2 to hold all the cvcsBlocks */

        A2Methods_UArray2 cvcsBlocks = image->methods->new(image->width / 2, 
                                                           image->height / 2, 
                                                      sizeof(struct cvcsBlock));
        A2Methods_UArray2 bitpacks = image->pixels;
        image->pixels = cvcsBlocks;

        /* Iterate through the bitpacks, converting them into cvcsBlocks, 
           storing in the new UArrray2 */
        image->methods->map_default(bitpacks, bitpacksToCvcsBlocksApply, 
                                    &image);
        image->methods->free(&bitpacks);

        return image;
}

/********** bitpacksToCvcsBlocksApply ********
*
* An apply function that maps through a UArray2, converting bitpacks into
* cvcsBlocks
*
* Parameters:
*      int col:                 the curr col of the UArray2 we're mapping
*      int row:                 the curr row of the UArray2 we're mapping
*      A2Methods_UArray2 a:     the UArray2 storing bitpacks with 32-bit words
*      void *currPixel:         the curr bitpack of the Uarray2 we're 
*                               mapping through (a)
*      void *pnm:               Pnm_ppm containing the methods and the UArray2
*                               we are storing cvcsBlock values in
*
* Return: 
*       Nothing
*
* Expects:
*
* Notes:
*    
************************/
void bitpacksToCvcsBlocksApply(int col, int row, A2Methods_UArray2 arr, 
                               void *currPixel, void *pnm)
{
        Pnm_ppm *image = pnm;
        struct cvcsBlock *currBlock = (*image)->methods->at((*image)->pixels, 
                                                            col, row);

        /* Extract cvcsBlock values from the current bitpack */
        uint64_t *currBitpack = currPixel;
        currBlock->pr = Arith40_chroma_of_index(Bitpack_getu(*currBitpack, 
                                                             4, 0));
        currBlock->pb = Arith40_chroma_of_index(Bitpack_getu(*currBitpack, 
                                                             4, 4));
        float d = ((float)Bitpack_gets(*currBitpack, 5, 8) / 15.0) * 0.3;
        float c = ((float)Bitpack_gets(*currBitpack, 5, 13) / 15.0) * 0.3;
        float b = ((float)Bitpack_gets(*currBitpack, 5, 18) / 15.0) * 0.3;
        float a = (float)Bitpack_getu(*currBitpack, 9, 23) / 511.0;
 
        /* Convert back into cvcs (y1 ,y2, y3, y4) and store in the cvcsBlock */
        currBlock->y1 = (a - b - c + d);
        currBlock->y2 = (a - b + c - d);
        currBlock->y3 = (a + b - c - d);
        currBlock->y4 = (a + b + c + d);

        (void) arr;
}

/********** inputToBitpacks ********
*
* Converts file input into a Pnm_ppm image with a UArray2 of bitpacks
*
* Parameters:
*      FILE *fp:         file pointer to the input with the header and raster
*                        of bitpacks
*
* Return: 
*       Returns a Pnm_ppm that holds a UArray2 containing bitpacks 
*
* Expects:
*       Expects *fp to contain a valid header that follows the specified format
*       Expects the # of bitpacks to match the width and height of the header
*
* Notes:
*       Will CRE if file header is in the incorrect format
*       Will CRE if the # of bitpacks is less than width/2 * height/2
*    
************************/
Pnm_ppm inputToBitpacks(FILE *fp)
{
        /* Read in the header from the file */
        unsigned height, width;
        int read = fscanf(fp, "COMP40 Compressed image format 2\n%u %u", 
                          &width, &height);
        assert(read == 2);
        int c = getc(fp);
        assert(c == '\n');

        /* Create a pnm_ppm and initialize with values from the header */
        Pnm_ppm image = malloc(sizeof(struct Pnm_ppm));
        assert(image != NULL);
        image->width = width;
        image->height = height;
        image->denominator = 255;
        image->methods = uarray2_methods_plain;
        assert(image->methods != NULL);

        A2Methods_UArray2 bitpacks = image->methods->new(image->width / 2, 
                                                         image->height / 2, 
                                                         sizeof(uint64_t));
        /* Map through UArray2, storing bitpacks read from input */
        image->methods->map_default(bitpacks, inputToBitpacksApply, fp);
        image->pixels = bitpacks;
        return image;
}

/********** inputToBitpacksApply ********
*
* An apply function that an inputted file, converting file input into bitpacks
*
* Parameters:
*      int col:                 the curr col of the UArray2 we're mapping
*      int row:                 the curr row of the UArray2 we're mapping
*      A2Methods_UArray2 arr:   the UArray2 storing bitpacks with 32-bit words
*      void *currPixel:         the curr bitpack of the Uarray2 we're 
*                               mapping through (a)
*      void *file:              file pointer to the raster of bitpacks that we
*                               are reading and storing in our UArray2
*
* Return: 
*       Nothing
*
* Expects:
*
* Notes:
*    
************************/
void inputToBitpacksApply(int col, int row, A2Methods_UArray2 arr, 
                          void *currPixel, void *file)
{
        FILE *fp = file;
        /* Get the bitpack at the current index in the UArray2 */
        uint64_t *bitpack = currPixel;
        *bitpack = 0;

        /* Store bytes from file in the bitpack */
        for (int i = 0; i < 4; i++) {
                int c = fgetc(fp);
                assert(c != EOF);
                uint64_t cBits = (uint64_t)c;
                *bitpack = Bitpack_newu(*bitpack, 8, 24 - i * 8, cBits);
        }
        (void) col;
        (void) row;
        (void) arr;
}

/********** ensureRange ********
*
* Takes in a float value and ensures that it is within the provided range,
* clamping it to the min or max if it exceeds the range
*
* Parameters:
*      float value:      The value that is being range checked
*      float min:        The minimum value of the range
*      float max:        The maximum value of the range
*
* Return: 
*       Returns a float that contains the clamped value
*
* Expects:
*       Min should be lower than max
*
* Notes:
*       Will CRE if min is greater than max
*    
************************/
float ensureRange(float value, float min, float max)
{
        assert(min <= max);
        float output = value;
        if (value < min) {
                output = min;
        } else if (value > max) {
                output = max;
        } 
        return output;
}
