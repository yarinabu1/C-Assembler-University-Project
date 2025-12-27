#ifndef PARSER_H
#define PARSER_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "absTreeList.h"
#include "symbolTable.h"
#include "defines.h"
#include "macroParser.h"

/* ----------------------------- Struct declaration ----------------------------- */
struct string_sep_result
{
    char *p_strings[MAX_LINE_LENGTH];
    int strings_count;
};

/* ----------------------------- Function declaration ----------------------------- */

/**
 * @brief Parses a line of code and builds an abstract syntax tree (AST) from it.
 * 
 * @param line The line of code to parse.
 * 
 * @return absTree The abstract syntax tree representing the parsed line.
 */
absTree getAstFromLine(char *line);

/**
 * @brief Creates an empty abstract syntax tree (AST).
 * 
 * @return absTree* Pointer to the newly created AST.
 */
absTree *createEmptyAst();

/**
 * @brief split each line into tokens for later parsing.
 * 
 * @param p_ast Pointer to the AST to free.
 * 
 * @return void
 */
struct string_sep_result stringSep(char *str);

/**
 * @brief Parses a file and builds the abstract syntax tree (AST).
 * 
 * @param filename The name of the file to parse.
 * @param p_tree Pointer to the abstract syntax tree list.
 * @param p_symbols Pointer to the symbol table.
 * @param is_error Pointer to an integer indicating if an error occurred.
 * @param file_name The name of the file being parsed.
 * 
 * @return 1 if errors were found, 0 if no errors, -1 if the file could not be opened.
 */
int parseFileAndBuildAst(char *file_path, absTreeList *p_tree, SymbolTable *p_symbols, int *is_error, char *file_name);

/**
 * @brief Parses tokens from a string and fills the AST structure.
 * 
 * @param P_RESULT The result of the string separation.
 * @param p_symbols Pointer to the symbol table.
 * @param p_ast Pointer to the AST structure.
 * @param line_number The line number for error tracking.
 * 
 * @return void
 */
void parseTokensToAst(const struct string_sep_result *P_RESULT, SymbolTable *p_symbols, absTree *p_ast, int line_number);

/**
 * @brief a directive string to its enum value
 *
 * @param P_DIRECTIVE The directive token (e.g., ".data", ".entry")
 * 
 * @return Matching enum value, or -1 if unknown
 */
int getDirectiveType(const char *P_DIRECTIVE);

/**
 * @brief an instruction string to its enum value
 *
 * @param P_INSTR The instruction name (e.g. "mov")
 * 
 * @return The matching enum value, or -1 if unknown
 */
int getInstructionType(const char *P_INSTR);

/**
 * @brief Cleans a token by removing leading and trailing whitespace.
 * 
 * @param token The token to clean.
 * 
 * @return void
 */
int isRegister(const char *p_token);

/**
 * @brief Checks if a token is an immediate value.
 * 
 * @param p_token The token to check.
 * 
 * @return 1 if the token is an immediate value, 0 otherwise.
 */
int isImmediate(const char *p_token);

/**
 * @brief Checks if a token is a label.
 * 
 * @param p_token The token to check.
 * 
 * @return 1 if the token is a label, 0 otherwise.
 */
int isDirective(const char *p_token);

/**
 * @brief Checks if a token is an instruction.
 * 
 * @param p_token The token to check.
 * 
 * @return 1 if the token is an instruction, 0 otherwise.
 */
int isInstruction(const char *p_token);

/**
 * @brief Checks if a token is a valid label name.
 * 
 * @param p_token The token to check.
 * @param p_ast Pointer to the abstract syntax tree.
 * 
 * @return 1 if the token is a valid label name, 0 otherwise.
 */
int handleLabel(const char *p_token, absTree *p_ast);

/**
 * @brief Handles a directive and fills the AST with the directive data.
 * 
 * @param pp_tokens Array of tokens.
 * @param start Index where the directive starts.
 * @param count Total number of tokens.
 * @param p_ast Pointer to the AST to fill.
 * @param p_symbols Pointer to the symbol table.
 * 
 * @return void
 */
void handleDirective(char *const *pp_tokens, int start, int count, absTree *p_ast, SymbolTable *p_symbols);

/**
 * @brief Handles an instruction and fills the AST with the instruction data.
 * 
 * @param pp_tokens Array of tokens.
 * @param start Index where the instruction starts.
 * @param count Total number of tokens.
 * @param p_ast Pointer to the AST to fill.
 * 
 * @return void
 */
void handleInstruction(char *const *pp_tokens, int start, int count, absTree *p_ast);

/**
 * @brief if a label name is valid
 *
 * @param name The label name to check
 * 
 * @return 1 if the label is valid, 0 otherwise
 */
int isValidLabelName(const char *name);

/**
 * @brief Checks if a label is defined in the symbol table
 * 
 * @param p_tree The abstract syntax tree
 * @param p_symbols The symbol table
 * @param file_name The name of the file being processed
 * @param p_error Pointer to the error flag
 * 
 * @return void
 */
void validateInstructionLabels(const absTreeList *p_tree, SymbolTable *p_symbols, const char *file_name, int *p_error);

/**
 * @brief Parses a string of comma-separated values and stores them in an array
 *
 * @param input The input string
 * @param values Array to store the values
 * @param p_count Pointer to store the number of values
 *
 * @return 1 if the data was parsed successfully, 0 otherwise
 */
void parseDataValues(const char *input, int *values, absTree *p_ast);

/**
 * @brief a string literal and returns the string without quotes
 *
 * @param pp_tokens Array of tokens
 * @param start Index where the string starts
 * @param count Total number of tokens
 * @param p_result Pointer to store the result
 *
 * @return 1 if the string was parsed successfully, 0 otherwise
 */
int parseStringLiteral(char *const *pp_tokens, int start, int count, char **p_result);

/**
 * @brief an operand and fills the AbsTree structure
 *
 * @param token The token to parse
 * @param p_ast Pointer to the AbsTree to fill
 * @param operand_index The index of the operand in the AbsTree
 *
 * @return 1 if successful, 0 otherwise
 */
void parseOperand(const char *p_token, absTree *p_ast, int operand_index);

/**
 * @brief returns the expected number of operands for a given instruction type
 *
 * @param instr_type The instruction type (enum value)
 * 
 * @return The expected number of operands, or -1 if unknown
 */
int expectedOperandCount(int instr_type);

/**
 * @brief returns the instruction name for a given instruction type
 * 
 * @param instr_type The instruction type (enum value)
 * 
 * @return The instruction name as a string
 */
const char* getInstructionName(int instr_type);

/**
 * @brief Duplicates a string safely
 *
 * @param src The source string to duplicate
 * 
 * @return Pointer to the duplicated string, or NULL on failure
 */
char *myStrDup(const char *src); /* Todo: move this to a utilities file */

/**
 * @brief Preprocesses a line by replacing commas with spaces and ensuring proper formatting
 *
 * @param line The line to preprocess
 * 
 * @return void
 */
void preprocessLine(char *line);

/**
 * @brief the number of instruction words in an instruction node
 *
 * @param node The instruction node to count words for
 * 
 * @return The number of words required for the instruction
 */
int count_instruction_words(const absTree *node);

/**
 * @brief the number of words in a directive node
 *
 * @param node The directive node to count words for
 * 
 * @return The number of words required for the directive
 */
int count_directive_words(const absTree *node);

/**
 * @brief Fills the AST node with the number of words required for the instruction or directive
 * 
 * @param node The AST node to fill
 * 
 * @return void
 */
void fill_ast_node(absTree *node);

#endif /* PARSER_H */