
#include "translationUnit.h"

/**
 * @brief Instruction table mapping AST instruction types to their machine code format.
 *
 * Each entry represents a custom instruction, mapping:
 * - opcode: 6 MSBs in the machine code (bits 23–18)
 * - funct: additional 5-bit function code (bits 7–3)
 *
 * The index corresponds to the `enum` value from the AST (e.g., ast_mov = 0).
 */
Instruction instruction_table[] = {
    {0, 0},  /* ast_mov */
    {1, 0},  /* ast_cmp */
    {2, 1},  /* ast_add */
    {2, 2},  /* ast_sub */
    {4, 0},  /* ast_lea */
    {5, 1},  /* ast_clr */
    {5, 2},  /* ast_not */
    {5, 3},  /* ast_inc */
    {5, 4},  /* ast_dec */
    {9, 1},  /* ast_jmp */
    {9, 2},  /* ast_bne */
    {9, 3},  /* ast_jsr */
    {12, 0}, /* ast_red */
    {13, 0}, /* ast_prn */
    {14, 0}, /* ast_rts */
    {15, 0}  /* ast_stop */
};

void generate_machine_code(absTreeList *treeList, SymbolTable *symbolTable, char *output_filename)
{
    FILE *outputfile;
    absTreeNode *current_node;
    int address_counter = 100; /* Start memory address */

    /* Open output files in the 'output' directory */
    char *output_objfile_path;
    char *output_entfile_path;
    int filename_length;

    /* Allocate enough space for "output/" + filename + ".ext/.ent/.ob" + null terminator */
    filename_length = strlen("output/") + strlen(output_filename) + strlen(".ext") + 1;

    output_objfile_path = (char *)malloc(filename_length);
    output_entfile_path = (char *)malloc(filename_length);

    if (!output_objfile_path || !output_entfile_path)
    {
        fprintf(stderr, "Memory allocation failed while preparing output file paths.\n");
        free(output_objfile_path);
        free(output_entfile_path);
        return;
    }

    /* Construct file paths */
    sprintf(output_objfile_path, "output/%s.ob", output_filename);
    sprintf(output_entfile_path, "output/%s.ent", output_filename);

    printf("Generating machine code to: %s\n", output_objfile_path);

    outputfile = fopen(output_objfile_path, "w");
    if (!outputfile)
    {
        fprintf(stderr, "Failed to open output file: %s\n", output_objfile_path);
        free(output_objfile_path);
        free(output_entfile_path);
        return;
    }

    /* reset ps.ext */

    reset_ps_ext(output_filename);

    /* Print the initial line with ic and dc in the output file */
    fprintf(outputfile, "%11d %1d\n", ic, dc);

    /* Iterate through the assembly AST and swtich case if inst or dir */
    current_node = treeList->p_head;
    while (current_node)
    {
        absTree *node = &current_node->line;

        /* Capture the current address before processing the instruction */

        switch (node->ast_type)
        {
        case ast_instr:
            handle_instruction_output(node, symbolTable, outputfile, &address_counter, output_filename);
            break;

        case ast_dir:
            handle_directive_output(node, outputfile, &address_counter);
            break;

        default:
            break; /* Ignore ast_empty or malformed lines */
        }

        current_node = current_node->p_next;
    }

    /* Close output file */
    fclose(outputfile);

    /* Generate the ps.ent file */
    if (hasEntryLabels(symbolTable))
    {
        generate_ps_ent(symbolTable, output_entfile_path);
    }

    printf("\nCompiler Success\n");

    free(output_objfile_path);
    free(output_entfile_path);
}

void handle_instruction_output(absTree *node, SymbolTable *symbolTable, FILE *output, int *address_counter, char *output_filename)
{
    int i, type;
    /* Assemble the instruction's first word */
    int inst_mc = assemble_instruction(node);

    /* Print inst line */
    fprintf(output, "%07d %06X\n", (*address_counter)++, inst_mc & 0xFFFFFF);

    /* Print extra lines if needed for addresses and immidiates values  */
    for (i = 0; i < MAX_OPERANDS; ++i)
    {
        type = node->ast_options.instr.operands[i].operand_type;
        if (type == ast_immediate || type == ast_direct_label || type == ast_relative_label)
        {
            process_extra_lines(output, node, i, symbolTable, address_counter, output_filename);
        }
    }
}

void handle_directive_output(const absTree *node, FILE *output, int *address_counter)
{
    int i, num;
    const char *str;

    if (node->ast_options.dir.dir_type == ast_data)
    {
        for (i = 0; i < node->ast_options.dir.dir_options.data.count; i++)
        {
            num = node->ast_options.dir.dir_options.data.values[i];
            fprintf(output, "%07d %06X\n", (*address_counter)++, num & 0xFFFFFF);
        }
    }
    else if (node->ast_options.dir.dir_type == ast_string)
    {
        str = node->ast_options.dir.dir_options.p_string;
        if (str)
        {
            for (i = 0; str[i] != '\0'; i++)
            {
                fprintf(output, "%07d %06X\n", (*address_counter)++, (unsigned char)str[i]);
            }

            /* Null terminator */
            fprintf(output, "%07d %06X\n", (*address_counter)++, 0);
        }
    }
}

int assemble_instruction(absTree *node)
{
    int inst_mc = 0;
    int instr_index = node->ast_options.instr.instr_type;
    Instruction inst = instruction_table[instr_index];

    int src_mode = ast_operand_none;
    int dst_mode = ast_operand_none;

    /* Check if it's a two-operand instruction */
    int is_two_operands = (node->ast_options.instr.operands[1].operand_type != ast_operand_none);

    if (is_two_operands)
    {
        src_mode = node->ast_options.instr.operands[0].operand_type;
        dst_mode = node->ast_options.instr.operands[1].operand_type;
    }
    else
    {
        dst_mode = node->ast_options.instr.operands[0].operand_type;
    }

    /* Opcode (bits 23–18) */
    inst_mc |= (inst.opcode & 0x3F) << 18;

    /* Source operand */
    if (is_two_operands && src_mode != ast_operand_none)
    {
        inst_mc |= (src_mode & 0x03) << 16;

        if (src_mode == ast_register)
        {
            int src_reg = node->ast_options.instr.operands[0].operand_option.reg;
            inst_mc |= (src_reg & 0x07) << 13; /* Bits 15–13 */
        }
    }

    /* Destination operand */
    if (dst_mode != ast_operand_none)
    {
        int dst_reg;
        inst_mc |= (dst_mode & 0x03) << 11;

        if (is_two_operands)
        {
            dst_reg = node->ast_options.instr.operands[1].operand_option.reg;
        }
        else
        {
            dst_reg = node->ast_options.instr.operands[0].operand_option.reg;
        }

        if (dst_mode == ast_register)
        {
            inst_mc |= (dst_reg & 0x07) << 8; /* Bits 10–8 */
        }
    }

    /* Funct (bits 7–3) */
    inst_mc |= (inst.funct & 0x1F) << 3;

    /* A (absolute) bit (bit 2) */
    inst_mc |= (1 << 2);

    /* Final safety mask to ensure 24-bit word */
    inst_mc &= 0xFFFFFF;

    return inst_mc;
}

int get_addressing_mode(const absTree *node, int operand_index)
{
    return node->ast_options.instr.operands[operand_index].operand_type;
}

int get_register(const absTree *node, int operand_index)
{
    if (node->ast_options.instr.operands[operand_index].operand_type == ast_register)
    {
        return node->ast_options.instr.operands[operand_index].operand_option.reg;
    }
    return 0;
}

void process_extra_lines(FILE *output, const absTree *node, int operand_index, const SymbolTable *symbolTable, int *address_counter, char *output_filename)
{
    int instruction_address = *address_counter - 1;
    int value = 0;
    int are = 0;
    unsigned int encoded_value;
    int operand_type = node->ast_options.instr.operands[operand_index].operand_type;

    char *output_extfile_path;
    int filename_length;
    FILE *ps_ext_output;

    filename_length = strlen("output/") + strlen(output_filename) + strlen(".ext") + 1;

    output_extfile_path = (char *)malloc(filename_length);
    if (output_extfile_path == NULL)
    {
        perror("Memory allocation failed");
        return;
    }
    sprintf(output_extfile_path, "output/%s.ext", output_filename);

    switch (operand_type)
    {
    case ast_immediate:
        value = node->ast_options.instr.operands[operand_index].operand_option.immediate;
        are = 0x4; /* A = 1 */
        break;

    case ast_relative_label:
    {
        int offset;
        const char *label_name = node->ast_options.instr.operands[operand_index].operand_option.p_operand_label;
        const Symbol *sym = findSymbolByName((SymbolTable *)symbolTable, label_name);
        if (!sym)
            return;

        offset = sym->address - instruction_address;
        if (offset < 0)
        {
            offset = ((1 << 21) + offset) & 0x1FFFFF; /* Two's complement for negative values */
        }

        value = offset;
        are = 0x4; 
        break;
    }

    case ast_direct_label:
    {
        const char *label_name = node->ast_options.instr.operands[operand_index].operand_option.p_operand_label;
        const Symbol *sym = findSymbolByName((SymbolTable *)symbolTable, label_name);
        if (!sym)
            return;

        value = sym->address;
        are = (sym->type == SYMBOL_TYPE_EXTERN) ? 0x1 : 0x2; /* E or R */

        /* If it's an EXTERN label, write to file.ext file */
        if (sym->type == SYMBOL_TYPE_EXTERN)
        {
            /* Open the .ext file for writing EXTERN symbols using append method */
            ps_ext_output = fopen(output_extfile_path, "a");
            if (!ps_ext_output)
            {
                perror("Error opening .ext file");
                return;
            }

            fprintf(ps_ext_output, "%s %07d\n", label_name, instruction_address + 1); /* Write address of word (next word for label) */
            fclose(ps_ext_output);                                                    /* Close the file after writing */
        }

        break;
    }

    default:
        return; /* Operand doesn't generate a word (like register or none) */
    }

    encoded_value = ((value & 0x1FFFFF) << 3) | are;
    fprintf(output, "%07d %06X\n", (*address_counter)++, encoded_value & 0xFFFFFF);

    free(output_extfile_path);
}

void generate_ps_ent(SymbolTable *symbolTable, const char *output_filename)
{
    FILE *output = fopen(output_filename, "w");
    int i;
    if (!output)
    {
        perror("Error opening output file for .ent");
        return;
    }

    /* Iterate over the symbol table and print ENTRY labels */
    for (i = 0; i < symbolTable->count; i++)
    {
        Symbol *symbol = &symbolTable->symbols[i];

        if (symbol->type == SYMBOL_TYPE_ENTRY)
        {
            /* Print label name and address in the required format */
            fprintf(output, "%-10s %07d\n", symbol->name, symbol->address);
        }
    }

    fclose(output);
}

void reset_ps_ext(char *output_filename)
{
    char *output_extfile_path;
    FILE *file;
    int filename_length;

    /* Calculate needed memory: "output/" + filename + ".ext" + '\0' */
    filename_length = strlen("output/") + strlen(output_filename) + strlen(".ext") + 1;

    output_extfile_path = (char *)malloc(filename_length);
    if (output_extfile_path == NULL)
    {
        perror("Memory allocation failed");
        return;
    }

    /* Build full path */
    sprintf(output_extfile_path, "output/%s.ext", output_filename);

    /* Check if file exists */
    file = fopen(output_extfile_path, "r");
    if (file != NULL)
    {
        /* File exists, close it */
        fclose(file);

        /* Now open it for writing to reset */
        file = fopen(output_extfile_path, "w");
        if (file != NULL)
        {
            fclose(file);
        }
        else
        {
            perror("Error resetting file");
        }
    }
    /* else: file does not exist — do nothing */

    /* Free memory */
    free(output_extfile_path);
}

int hasEntryLabels(const SymbolTable *p_table)
{
    int i;
    for (i = 0; i < p_table->count; ++i)
    {
        if (p_table->symbols[i].type == SYMBOL_TYPE_ENTRY)
            return 1; /* Found at least one ENTRY */
    }
    return 0; /* No ENTRY labels found */
}