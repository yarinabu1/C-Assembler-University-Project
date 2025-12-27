
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "macroParser.h"
#include "defines.h"
#include "initialize.h"

/* ----------------------------- variables declaration ----------------------------- */

/* Reserved instruction and directive names */
static const char *s_reserved_words[] = {
    "mov", "cmp", "add", "sub", "lea", "clr", "not", "inc", "dec",
    "jmp", "bne", "jsr", "red", "prn", "rts", "stop",
    ".data", ".string", ".entry", ".extern",
    NULL
};

/* ----------------------------- Static functions declaration ----------------------------- */
static Macro *s_p_macro_list = NULL;

/**
 * @brief Checks if a macro name is valid.
 * 
 * @param line The line to check.
 * @param macro_name The macro name to check.
 * 
 * @return 1 if valid, 0 if invalid.
 */
static int isMacroDefinitionStart(const char *line, char *p_macro_name);

/**
 * @brief Checks if a macro definition has ended.
 * 
 * @param line The line to check.
 * 
 * @return 1 if valid, 0 if invalid.
 */
static int isMacroDefinitionEnd(const char *line);

/** 
 * @brief Checks if a macro name is valid.
 * 
 * @param macro_name The macro name to check.
 * 
 * @return 1 if valid, 0 if invalid.
 */
static int isMacroNameValid(const char *macro_name);

/**
 * @brief Adds a macro to the macro list.
 * 
 * @param macro_name The name of the macro.
 * @param p_lines The lines of the macro.
 * @param lines_count The number of lines in the macro.
 * @param file_name The name of the file where the macro is defined.
 * @param line_num The line number where the macro is defined.
 * 
 * @return void
 */
static void addMacro(const char *macro_name, char p_lines[][MAX_LINE_LENGTH], int lines_count, char *file_name, int line_num);

/**
 * @brief Frees the macro list.
 * 
 * @return void
 */
static Macro *findMacro(const char *macro_name);

/* ----------------------------- Code implementation ----------------------------- */

int preprocessFile(char *input_filename, char *output_filename)
{
    FILE *p_in;
    FILE *p_out;
    char line[MAX_LINE_LENGTH];
    int inside_macro = 0;
    char current_macro_name[MAX_LABEL_LENGTH];
    char macro_lines[MAX_MACRO_LINES][MAX_LINE_LENGTH];
    int macro_lines_count = 0;
    int line_num = 0;
    int error_found = 0;
    
    printf("trying to open '%s' for preproccessing \n", input_filename);
    p_in = fopen(input_filename, "r");
    p_out = fopen(output_filename, "w");

    if (!p_in || !p_out)
    {
        fprintf(stderr, "Error: Cannot open file(s) for preprocessing.\n");
        if (p_in) fclose(p_in);
        if (p_out) fclose(p_out);
        return 0;
    }

    while (fgets(line, sizeof(line), p_in))
    {
        char first_word[MAX_LABEL_LENGTH];
        char macro_name[MAX_LABEL_LENGTH];
        Macro *p_macro;
        int macro_start_result;

        line_num++;
        memset(first_word, 0, sizeof(first_word));
    
        /* Remove newline */
        line[strcspn(line, "\n")] = '\0';
    
        /* Get first word safely */
        sscanf(line, "%30s", first_word);
    
        if (inside_macro)
        {
            if (isMacroDefinitionEnd(line))
            {
                addMacro(current_macro_name, macro_lines, macro_lines_count, input_filename, line_num);
                inside_macro = 0;
                macro_lines_count = 0;
            } 

            else if (strstr(line, "mcroend") != NULL)
            {
                fprintf(stderr, "Error: in file: '%s' in line %d: Extraneous text after 'mcroend'.\n", input_filename, line_num);
                error_found = 1;
            }

            else
            {
                if (macro_lines_count < MAX_MACRO_LINES)
                {
                    strncpy(macro_lines[macro_lines_count++], line, MAX_LINE_LENGTH);
                } 
                else
                { 
                    fprintf(stderr, "Error: in file: '%s' in line %d: Macro name '%s' is too long .\n", input_filename,line_num, current_macro_name);
                    error_found = 1;
                }
            }
        }
        else
        {
            macro_start_result = isMacroDefinitionStart(line, macro_name);

            if (macro_start_result == 1)
            {
                if (!isMacroNameValid(macro_name))
                {
                    fprintf(stderr, "Error: in file: '%s' in line %d: Invalid macro name '%s'.\n", input_filename, line_num, macro_name);
                    error_found = 1;
                    continue;
                }
                inside_macro = 1;
                strcpy(current_macro_name, macro_name);
                macro_lines_count = 0;
            }
            else if (macro_start_result == -1)
            {
                fprintf(stderr, "Error: in file: '%s' in line %d: Missing macro name after 'mcro'.\n", input_filename, line_num);
                error_found = 1;
                continue;
            }
            else if (macro_start_result == -2)
            {
                fprintf(stderr, "Error: in file: '%s' in line %d: Extraneous text after macro name.\n", input_filename, line_num);
                error_found = 1;
                continue;
            }
            else if ((p_macro = findMacro(first_word)))
            {
                char second_word[MAX_LABEL_LENGTH];
                int i;
    
                /* Check if extra text exists after macro name */
                if (sscanf(line, "%*s %s", second_word) == 1)
                {
                    fprintf(stderr, "Error: in file: '%s' in line %d: Extraneous text after macro usage '%s'.\n", input_filename, line_num, first_word);
                    error_found = 1;
                    continue;
                }
    
                for (i = 0; i < p_macro->lines_count; i++)
                {
                    fprintf(p_out, "%s\n", p_macro->lines[i]);
                }
            }
    
            else
            {
                fprintf(p_out, "%s\n", line);
            }
        }

    }
    fclose(p_in);
    fclose(p_out);

    return error_found ? 0 : 1;
}

static int isMacroDefinitionStart(const char *line, char *p_macro_name)
{
    char first_word[MAX_LABEL_LENGTH];
    char macro_name[MAX_LABEL_LENGTH];
    char extra[MAX_LABEL_LENGTH];

    int fields_read = sscanf(line, "%30s %30s %30s", first_word, macro_name, extra);

    if (fields_read >= 2)
    {
        if (strcmp(first_word, "mcro") == 0)
        {
            if (strlen(macro_name) == 0)
            {
                return -1; /* Missing macro name */
            }
            if (fields_read > 2)
            {
                return -2; /* Extraneous text after macro name */
            }
            if (p_macro_name)
            {
                strcpy(p_macro_name, macro_name);
            }
            return 1; /* Valid macro start */
        }
    }
    return 0; /* Not a macro start */
}

static int isMacroDefinitionEnd(const char *line)
{
    char word1[MAX_LABEL_LENGTH];
    char word2[MAX_LABEL_LENGTH];

    /* Accept lines with only one word: 'mcroend' */
    int fields = sscanf(line, "%s %s", word1, word2);
    return (fields == 1 && strcmp(word1, "mcroend") == 0);
}

static int isMacroNameValid(const char *macro_name)
{
    int i;
    for (i = 0; s_reserved_words[i]; i++)
    {
        if (strcmp(s_reserved_words[i], macro_name) == 0)
        {
            return 0;
        }
    }
    return 1;
}

static void addMacro(const char *macro_name, char p_lines[][MAX_LINE_LENGTH], int lines_count, char *file_name, int line_num)
{
    Macro *p_new = (Macro *)malloc(sizeof(Macro));
    int i;

    if (!p_new)
    {
        fprintf(stderr, "Error: in file: '%s' in line %d: Memory allocation failed for macro '%s'.\n", file_name, line_num, macro_name);
        return;
    }

    strncpy(p_new->name, macro_name, MAX_LABEL_LENGTH);
    p_new->lines_count = lines_count;

    for (i = 0; i < lines_count; i++)
    {
        strncpy(p_new->lines[i], p_lines[i], MAX_LINE_LENGTH);
    }

    p_new->p_next = s_p_macro_list;
    s_p_macro_list = p_new;
}

static Macro *findMacro(const char *macro_name)
{
    Macro *p_curr = s_p_macro_list;

    while (p_curr)
    {
        if (strcmp(p_curr->name, macro_name) == 0)
        {
            return p_curr;
        }
        p_curr = p_curr->p_next;
    }

    return NULL;
}

void freeMacroTable(void)
{
    Macro *p_curr = s_p_macro_list;
    while (p_curr)
    {
        Macro *p_next = p_curr->p_next;
        free(p_curr);
        p_curr = p_next;
    }
    s_p_macro_list = NULL;
}

int isMacroDefined(const char *name)
{
    Macro *p_curr = s_p_macro_list;
    while (p_curr)
    {
        if (strcmp(p_curr->name, name) == 0)
        {
            return 1;
        }
        p_curr = p_curr->p_next;
    }
    return 0;
}