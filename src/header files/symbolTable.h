#ifndef SYMBOLTABLE_H
#define SYMBOLTABLE_H
#include <stdio.h>
#include <string.h>
#include "defines.h"


typedef enum
{
    SYMBOL_TYPE_NONE,
    SYMBOL_TYPE_ENTRY,
    SYMBOL_TYPE_EXTERN
} SymbolType;

typedef struct
{
    char name[MAX_LABEL_LENGTH + 1];
    int address;
    SymbolType type;
} Symbol;

typedef struct
{
    Symbol symbols[MAX_SYMBOLS];
    int count;
    char entry_labels[MAX_SYMBOLS][MAX_LABEL_LENGTH + 1];
    int entry_count;
} SymbolTable;

typedef enum {
    SYMBOL_SUCCESS,
    SYMBOL_DUPLICATE,
    SYMBOL_TABLE_FULL
} SymbolResult;

/**
 * @brief Initializes the symbol table
 * 
 * @param p_table Pointer to the symbol table to initialize
 * 
 * @return 1 on success, 0 on failure
 */
int initSymbolTable(SymbolTable *p_table);

/**
 * @brief Adds a symbol to the symbol table
 *
 * @param p_table Pointer to the symbol table
 * @param name The symbol name
 * @param type The symbol type (e.g., SYMBOL_TYPE_ENTRY, SYMBOL_TYPE_EXTERN)
 * 
 * @return int SYMBOL_SUCCESS on success, SYMBOL_DUPLICATE if the symbol already exists, SYMBOL_TABLE_FULL if the table is full
 */
int addSymbol(SymbolTable *p_table, const char *name, SymbolType type);

/**
 * @brief Checks if a symbol already exists in the symbol table
 * 
 * @param p_table The symbol table to check
 * @param name The name of the symbol to check
 * 
 * @return 1 if the symbol exists, 0 otherwise
 */
int symbolExists(const SymbolTable *p_table, const char *name);

/**
 * @brief Tracks an entry label in the symbol table
 * 
 * @param p_table Pointer to the symbol table
 * @param label The label to track
 * 
 * @return SymbolResult SYMBOL_SUCCESS on success, SYMBOL_DUPLICATE if the label already exists, SYMBOL_TABLE_FULL if the table is full
 */
SymbolResult trackEntryLabel(SymbolTable *p_table, const char *label);

/**
 * @brief Validates entry labels in the symbol table
 * 
 * @param p_table Pointer to the symbol table
 * 
 * @return void
 */
void validateEntryLabels(SymbolTable *p_table);

/**
 * @brief Frees the symbol table
 * 
 * @param p_table Pointer to the symbol table to free
 * 
 * @return void
 */
void freeSymbolTable(SymbolTable *p_table);

/**
 * @brief Finds a symbol by name in the symbol table
 *
 * @param p_table The symbol table to search
 * @param name The name of the symbol to find
 * 
 * @return Pointer to the found symbol, or NULL if not found
 */
Symbol *findSymbolByName(SymbolTable *p_table, const char *name);

#endif /* SYMBOL_TABLE_H */