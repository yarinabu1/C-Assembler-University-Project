#ifndef INITIALIZE_H
#define INITIALIZE_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "absTreeList.h"
#include "symbolTable.h"
#include "defines.h"
#include "parser.h"
#include "translationUnit.h"
#include "macroParser.h"

/**
 * @brief Main function to process an input assembly file and generate machine code.
 *
 * This function performs preprocessing, parsing, symbol table building, and
 * machine code generation in a full pipeline.
 *
 * @param file_name Base name (without extension) of the input file.
 * @return int 0 on success, 1 on any failure.
 */
int initialize_file(char *filename);

/**
 * @brief Constructs a new filename with ".as" extension.
 *
 * @param filename Base filename without extension.
 * @return Newly allocated string with ".as" appended.
 * @note The returned string must be freed by the caller.
 */
char *build_as_filename(const char *filename);

/**
 * @brief Constructs a new filename with "output/" prefix and ".am" extension.
 *
 * @param FILE_NAME Base filename without extension.
 * @return Newly allocated string in the format "output/<FILE_NAME>.am".
 * @note The returned string must be freed by the caller.
 */
char *build_am_filename(const char *filename);

/**
 * @brief Extracts the base filename from a file path, removing directory and extension.
 *
 * @param filepath Full path to the file (e.g., "src/input.as").
 * @return Pointer to the base filename string (e.g., "input").
 * @note This function modifies the input string in-place to remove the extension.
 */
char* extract_filename(char *filepath);

#endif /* PARSER_H */