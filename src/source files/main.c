
#include "main.h"


/**
 * @project Assembler Program
 * @course "Systems Programming Laboratory"
 * @university The Open University
 * @semester 2024B
 * 
 * @authors
 * - Harel Dakar, ID: 315505834
 * - Yarin Abu, ID: 207404179
 *
 * @description
 * This program implements an assembler for a custom assembly language.
 * It performs macro preprocessing, parses the source code into an abstract syntax tree (AST),
 * builds a symbol table, and generates machine code.
 *
 * The assembler supports multiple input files, each processed independently.
 * For each valid source file, the assembler generates corresponding output files:
 * - .ob  (machine code)
 * - .ent (entry labels)
 * - .ext (external references)
 *
 * If the source contains errors, appropriate messages are displayed and no output files are created.
 * @note For build instructions, usage examples, and project details,
 *       please refer to the accompanying README file.
 */

int main(int argc, char *argv[])
{
    int i;

    if (argc < 2)
    {
        if (argv[0] != NULL)
            printf("Usage: %s <input_file1> [input_file2] [input_file3] ...\n", argv[0]);
        else
            printf("Usage: <input_file1> [input_file2] [input_file3] ...\n");

        return 1;
    }

    for (i = 1; i < argc; ++i)
    {
        printf("\n***************\n");
        printf("Processing file %d, at PATH: %s\n",i, argv[i]);
        initialize_file(argv[i]);
    }
    printf("\n***************\n");

    return 0;
}