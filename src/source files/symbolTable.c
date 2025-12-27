
#include "symbolTable.h"

int initSymbolTable(SymbolTable *p_table)
{
    if (!p_table)
    {
        return 0;
    }

    /* reset symbol count or other fields */
    p_table->count = 0;
    p_table->entry_count = 0;
    return 1;
}

int addSymbol(SymbolTable *p_table, const char *name, SymbolType type)
{
    int i;

    if (p_table->count >= MAX_SYMBOLS)
        return SYMBOL_TABLE_FULL;

    /* Check if symbol already exists */
    for (i = 0; i < p_table->count; ++i)
    {
        if (strcmp(p_table->symbols[i].name, name) == 0)
        {
            /* Prevent redefining an existing label unless it's a .entry promotion */
            if (p_table->symbols[i].type == SYMBOL_TYPE_ENTRY && type == SYMBOL_TYPE_ENTRY)
            {
                return SYMBOL_DUPLICATE;  /* duplicate .entry */
            }

            if (p_table->symbols[i].type != type)
            {
                /* prevent conflict between types (e.g., entry vs extern) */
                return SYMBOL_DUPLICATE;
            }
            return SYMBOL_DUPLICATE;
        }
    }

    /* Add new symbol */
    strncpy(p_table->symbols[p_table->count].name, name, MAX_LABEL_LENGTH);
    p_table->symbols[p_table->count].name[MAX_LABEL_LENGTH] = '\0';
    p_table->symbols[p_table->count].type = type;

    p_table->count++;
    return SYMBOL_SUCCESS;
}

SymbolResult trackEntryLabel(SymbolTable *p_table, const char *label)
{
    int i;

    for (i = 0; i < p_table->entry_count; ++i)
    {
        if (strcmp(p_table->entry_labels[i], label) == 0)
        {
            return SYMBOL_DUPLICATE;
        }
    }

    if (p_table->entry_count >= MAX_SYMBOLS)
    {
        return SYMBOL_TABLE_FULL;
    }

    strncpy(p_table->entry_labels[p_table->entry_count], label, MAX_LABEL_LENGTH);
    p_table->entry_labels[p_table->entry_count][MAX_LABEL_LENGTH] = '\0';
    p_table->entry_count++;

    return SYMBOL_SUCCESS;
}

void validateEntryLabels(SymbolTable *p_table)
{
    int i, j;
    for (i = 0; i < p_table->entry_count; ++i)
    {
        const char *label = p_table->entry_labels[i];
        int found = 0;

        for (j = 0; j < p_table->count; ++j)
        {
            if (strcmp(p_table->symbols[j].name, label) == 0)
            {
                found = 1;

                if (p_table->symbols[j].type == SYMBOL_TYPE_EXTERN)
                {
                    printf("Error: Label '%s' cannot be both .entry and .extern\n", label);
                }
                else
                {
                    p_table->symbols[j].type = SYMBOL_TYPE_ENTRY;
                }
                break;
            }
        }

        if (!found)
        {
            printf("Error: .entry label '%s' not defined\n", label);
        }
    }
}

int symbolExists(const SymbolTable *p_table, const char *name)
{
    int i;
    for (i = 0; i < p_table->count; ++i)
    {
        if (strcmp(p_table->symbols[i].name, name) == 0)
            return 1;
    }
    return 0;
}

void freeSymbolTable(SymbolTable *p_table)
{
    if (!p_table)
        return;

    p_table->count = 0;
    p_table->entry_count = 0;
}

Symbol *findSymbolByName(SymbolTable *p_table, const char *name)
{
    int i;
    for (i = 0; i < p_table->count; ++i)
    {
        if (strcmp(p_table->symbols[i].name, name) == 0)
        {
            return &p_table->symbols[i];
        }
    }
    return NULL;
}