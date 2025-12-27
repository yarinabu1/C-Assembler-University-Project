#include <stdio.h>
#include <string.h>
#include "firstPass.h"
#include "parser.h"
#include "symbolTable.h"
#include "absTreeList.h"
#include "defines.h"


/**
 * @brief Processes the first pass of the assembler
 * 
 * @param p_file Pointer to the input file
 * @param p_list Pointer to the abstract syntax tree list
 * 
 * @return 1 on success, 0 on failure
 */
int firstPass(FILE *p_file, absTreeList *p_list, SymbolTable *p_symbols)
{
    char line[MAX_LINE_LENGTH];
    int line_number = 0;

    while (fgets(line, sizeof(line), p_file) != NULL) {
        
        absTree *p_tree = NULL;
        struct string_sep_result result;
        int should_parse = 1;

        line_number++;

        /* Remove new line */
        line[strcspn(line, "\n")] = '\0';

        cleanToken(line);
        result = stringSep(line);

        if (result.strings_count == 0)
        {
            should_parse = 0; /* Empty or whitespace-only line */
        }

        if (should_parse)
        {
            parseTokensToAst(&result, p_symbols, p_tree, line_number);
            if (!p_tree)
            {
                fprintf(stderr, "Error: Parse failure on line %d.\n", line_number);
                should_parse = 0;
            }
        }

        if (should_parse)
        {
            p_tree->line_number = line_number; /* Todo: check if needed to do +1 for the line_number */

            if (!addAbsTreeLine(p_list, p_tree))
            {
                fprintf(stderr, "Error: Failed to add line %d to AST list.\n", line_number);
                free(p_tree);
                return 0;
            }
        }
    }

    validateEntryLabels(p_symbols);

    return 1;
}
