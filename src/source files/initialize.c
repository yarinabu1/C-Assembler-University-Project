#include "initialize.h"

int initialize_file(char *file_name)
{
    SymbolTable symbol_table;
    absTreeList tree_list;
    char *input_amfilename;
    char *input_asfilename;
    int file_parsing_result;
    int is_error = 0; /* 0 - there isn't error, 1 - error exist*/
    
    input_asfilename = build_as_filename(file_name);
    input_amfilename = build_am_filename(file_name);
    
    /* Preprocess stage */
    /* Preprocess the input file */
    printf("\nStart of preprocessing file '%s' to '%s'.\n", file_name, input_asfilename);

    /* Preprocess the file and create the output file */
    if (!preprocessFile(input_asfilename, input_amfilename))
    {
        fprintf(stderr, "Error during preprocessing '%s'. Skipping file.\n", file_name);
        return 1;
    }
    printf("Preprocessing completed successfully.\n\n");

    /* End of preprocess stage */


    /* Initialize the symbol table and abstract syntax tree list */
    if (!initSymbolTable(&symbol_table))
    {
        fprintf(stderr, "Failed to initialize symbol table.\n");
        return 1;
    }

    /* Initialize the abstract syntax tree list */
    initAbsTreeList(&tree_list);

    if (input_amfilename == NULL)
    {
        return 1;
    }

    printf("\nStart of parsing file '%s'.\n", input_amfilename);

    /* Parse the file and build the abstract syntax tree */
    file_parsing_result = parseFileAndBuildAst(input_amfilename, &tree_list, &symbol_table, &is_error, file_name);

    /* Check if the file has errors, 1 no errors, 0 found errors */
    if (file_parsing_result == 1)
    {
        printf("ERROR - file '%s' has errors, all the errors are above\n", input_amfilename);
        free(input_amfilename);
        return 0;
    }
    else if (file_parsing_result == -1)
    {
        printf("ERROR - file '%s' not found or the file falied to open\n", input_amfilename);
        free(input_amfilename);
        return 0;
    }
    else if (file_parsing_result == 0)
    {
        printf("File '%s' parsed successfully.\n", input_amfilename);
    }
    else
    {
        printf("ERROR - file '%s' not found\n", input_amfilename);
        free(input_amfilename);
        return 0;
    }

    printf("\nEnd of parsing file '%s'.\n", input_amfilename);

    /* Validate entry labels */
    validateEntryLabels(&symbol_table);

    /*
    printf("\n===== Abstract Syntax Tree List =====\n");
    printAbsTreeList(&tree_list);

    printf("\n===== Symbol Table =====\n");
    printSymbolTable(&symbol_table);

    */

    /* Generate machine code */
    generate_machine_code(&tree_list, &symbol_table, extract_filename(file_name));

    /* Cleanup memory */
    freeMacroTable(); /* Free the macro list */ /* ask harel to update the include of the macro and this line*/
    freeAbsTreeList(&tree_list);
    freeSymbolTable(&symbol_table);
    free(input_amfilename);

    return 0;
}

char *extract_filename(char *filepath)
{
    char *last_slash = strrchr(filepath, '/');
    char *filename;
    char *dot;

    if (last_slash != NULL)
    {
        filename = last_slash + 1;
    }
    else
    {
        filename = filepath;
    }

    dot = strrchr(filename, '.');
    if (dot != NULL)
    {
        *dot = '\0';
    }

    return filename;
}

char *build_as_filename(const char *filename)
{
    char *new_filename;
    int length;
    length = strlen(filename) + strlen(".as") + 1;

    new_filename = (char *)malloc(length);
    if (new_filename == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        return NULL;
    }

    sprintf(new_filename, "%s.as", filename);

    return new_filename;
}

char *build_am_filename(const char *FILE_NAME)
{
    char *new_filename;
    int length;

    length = strlen(FILE_NAME) + strlen(".am") + 1;

    new_filename = (char *)malloc(length);
    if (new_filename == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        return NULL;
    }

    sprintf(new_filename, "%s.am", FILE_NAME);

    return new_filename;
}
