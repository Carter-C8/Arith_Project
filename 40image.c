/*
*     40image.c
*     by Carter Ng-Yu and Carlos Schober 10/21/25
*     arith
*
*     Impliments main function, which takes and filters user-provided,
*     depending on which it calls compress40 or decompress40 on the file
*     provided.
*     If incorrect arguements are provided or the given file is unreadable,
*     this exits or throws a checkedruntime.
*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "compress40.h"
#include "assert.h"

static void (*compress_or_decompress)(FILE *input) = compress40;

/********** main ********
*
* Reads in a provided PPM file and executes the provided command of "compress"
* or "decompress", printing the converted PPM to stdout.
*
* Parameters:
*      int argc:              number of command line arguments
*      char *argv[]:          array of command line arguments
*
* Return: Terminates with EXIT_SUCCESS, terminates with EXIT_FAILURE if invalid
*         input is provided (not a command or filename, or too many arguments)
*
* Expects:
*       a valid filename to be provided (either by commandline or stdin)
*       a valid ppm to be provided to be provided by that file
*       valid input/commands to be provided
*
* Notes:
*      WILL CRE if an invalid ppm is provided 
*      Will CRE if filename does not represent a valid file
*      Will print to stderr and terminate with EXIT_FAILURE if unknown command,
*      or too many arguments
*    
************************/
int main(int argc, char *argv[])
{
        int i;

        for (i = 1; i < argc; i++) {
                if (strcmp(argv[i], "-c") == 0) {
                        compress_or_decompress = compress40;
                } else if (strcmp(argv[i], "-d") == 0) {
                        compress_or_decompress = decompress40;
                } else if (*argv[i] == '-') {
                        fprintf(stderr, "%s: unknown option '%s'\n",
                                argv[0], argv[i]);
                        exit(1);
                } else if (argc - i > 2) {
                        fprintf(stderr, "Usage: %s -d [filename]\n"
                                "       %s -c [filename]\n",
                                argv[0], argv[0]);
                        exit(1);
                } else {
                        break;
                }
        }
        assert(argc - i <= 1);    /* at most one file on command line */
        if (i < argc) {
                FILE *fp = fopen(argv[i], "r");
                assert(fp != NULL);
                compress_or_decompress(fp);
                fclose(fp);
        } else {
                compress_or_decompress(stdin);
        }

        return EXIT_SUCCESS; 
}