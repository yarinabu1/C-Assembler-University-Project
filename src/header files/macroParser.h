#ifndef MACRO_PROCESSOR_H
#define MACRO_PROCESSOR_H

#include <stdio.h>
#include "defines.h"

/* ----------------------------- variables declaration ----------------------------- */

typedef struct Macro {
    char name[MAX_LABEL_LENGTH];
    char lines[MAX_MACRO_LINES][MAX_LINE_LENGTH];
    int lines_count;
    struct Macro *p_next;
} Macro;

/* ----------------------------- Function declaration ----------------------------- */

/**
 * @brief Preprocesses a file to handle macros.
 * 
 * @param input_filename The name of the input file.
 * @param output_filename The name of the output file.
 * 
 * @return 1 if errors were found, 0 if no errors, -1 if the file could not be opened.
 */
int preprocessFile( char *input_filename,  char *output_filename);

/**
 * @brief Checks if a macro is defined.
 * 
 * @param name The name of the macro to check.
 * 
 * @return 1 if the macro is defined, 0 otherwise.
 */
int isMacroDefined(const char *name);

/**
 * @brief frees the memory allocated for the macro table.
 * 
 * @return void
 */
void freeMacroTable(void);

#endif
