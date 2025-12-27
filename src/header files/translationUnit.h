#ifndef TRANSLATION_UNIT_H
#define TRANSLATION_UNIT_H
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include "absTreeList.h"
#include "symbolTable.h"
#include "defines.h"
#include "parser.h"
#include "globals.h"

typedef struct
{
    int opcode;
    int funct;
} Instruction;

extern Instruction instruction_table[];


/**
 * @brief Generates the machine code from the abstract syntax tree and symbol table
 *
 * @param treeList Pointer to the abstract syntax tree list
 * @param symbolTable Pointer to the symbol table
 * @param output_filename Name of the output file
 *
 * @return void
 */
void generate_machine_code(absTreeList *treeList, SymbolTable *symbolTable, char *output_filename);

/**
 * @brief Writes machine code for a directive node (.data or .string) to the output file.
 *
 * For `.data` directives, each numeric value is written as a separate 24-bit word.
 * For `.string` directives, each character is encoded as its ASCII value,
 * followed by a null terminator (0).
 *
 * @param node             Pointer to the AST node representing the directive.
 * @param output           File stream for writing the .ob machine code output.
 * @param address_counter  Pointer to the address counter (incremented as words are written).
 *
 * @return void
 */
void handle_directive_output(const absTree *node, FILE *output, int *address_counter);

/**
 * @brief Writes the machine code for a single instruction node to the output file.
 *
 * This function encodes the first word of the instruction (opcode, addressing modes,
 * registers, funct, A-bit) using `assemble_instruction()`, and writes it to the output.
 *
 * If the instruction has operands that require additional words (e.g., immediate values,
 * direct or relative labels), `process_extra_lines()` is called to generate and append those.
 *
 * @param node             Pointer to the AST node representing the instruction.
 * @param symbolTable      Pointer to the symbol table for resolving labels.
 * @param output           File stream for writing the .ob machine code output.
 * @param address_counter  Pointer to the address counter (incremented as words are written).
 * @param output_filename  Base filename (without extension) used when creating .ext entries.
 *
 * @return void
 */
void handle_instruction_output(absTree *node, SymbolTable *symbolTable, FILE *output, int *address_counter, char *output_filename);

/**
 * @brief Encodes the first 24-bit machine code word for an assembly instruction.
 *
 * This function extracts the opcode, addressing modes, register numbers,
 * funct field, and sets the A (absolute) bit according to the instruction definition.
 *
 * Encoding layout (bit ranges in 24-bit word):
 * - Bits 23–18: Opcode (6 bits)
 * - Bits 17–16: Source addressing mode (2 bits)
 * - Bits 15–13: Source register (3 bits)
 * - Bits 12–11: Destination addressing mode (2 bits)
 * - Bits 10–8 : Destination register (3 bits)
 * - Bits 7–3  : Funct (5 bits)
 * - Bit 2     : A (absolute) bit = 1
 * - Bits 1–0  : R and E bits are 0 in first word
 *
 * @param node Pointer to the AST node representing the instruction line.
 * @return Encoded 24-bit instruction as an int.
 */
int assemble_instruction(absTree *node);

/**
 * @brief Gets the addressing mode of an operand
 *
 * @param node Pointer to the abstract syntax tree node
 * @param operand_index Index of the operand
 *
 * @return The addressing mode of the operand
 */
int get_addressing_mode(const absTree *node, int operand_index);

/**
 * @brief Gets the register number of an operand
 *
 * @param node Pointer to the abstract syntax tree node
 * @param operand_index Index of the operand
 *
 * @return The register number of the operand
 */
int get_register(const absTree *node, int operand_index);

/**
 * @brief Generates an additional machine code word for an instruction operand if required.
 *
 * This function handles operands that need a second machine code word, such as:
 * - Immediate values (#number)
 * - Direct label references (e.g., LABEL)
 * - Relative label references (e.g., &LABEL)
 *
 * Depending on the operand type, it calculates the proper value and ARE bits:
 * - A (absolute) for immediate values
 * - R (relocatable) for defined labels
 * - E (external) for external symbols
 *
 * If the operand references an external symbol, it also appends the address and label name
 * to the corresponding `<filename>.ext` file.
 *
 * @param output           Pointer to the output .ob file stream.
 * @param node             Pointer to the AST node containing the instruction.
 * @param operand_index    Index of the operand (0 or 1) to process.
 * @param symbolTable      Pointer to the symbol table for label resolution.
 * @param address_counter  Pointer to the current address counter, which will be incremented.
 * @param output_filename  Base filename (without path or extension) for output file naming.
 *
 * @return void
 */
void process_extra_lines(FILE *output, const absTree *node, int operand_index, const SymbolTable *symbolTable, int *address_counter, char *output_filename);

/**
 * @brief Generates the ps.ent file with entry labels
 *
 * @param symbolTable Pointer to the symbol table
 * @param output_filename Name of the output file
 *
 * @return void
 */
void generate_ps_ent(SymbolTable *symbolTable, const char *output_filename);

/**
 * @brief Resets (clears) the .ext file corresponding to a given base output filename.
 *
 * If the file "output/<output_filename>.ext" exists, it will be truncated (emptied).
 * If the file does not exist, nothing happens.
 *
 * This ensures that external symbol records are clean before writing new entries during code generation.
 *
 * @param output_filename Base filename (without path or extension), used to build the .ext path.
 *
 * @return void
 */
void reset_ps_ext(char *output_filename);

/**
 * @brief Checks if the symbol table contains any ENTRY labels
 *
 * @param p_table Pointer to the symbol table
 * @return 1 if at least one ENTRY label exists, 0 otherwise
 */
int hasEntryLabels(const SymbolTable *p_table);


#endif /* TRANSLATION_UNIT_H */
