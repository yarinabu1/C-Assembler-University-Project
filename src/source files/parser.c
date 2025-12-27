#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "parser.h"
#include "defines.h"
#include "symbolTable.h"
#include "globals.h"
#include "absTreeList.h"

int isRegister(const char *p_token)
{
    if (p_token == NULL || strlen(p_token) != 2)
        return 0;
    return (p_token[0] == 'r' && p_token[1] >= '0' && p_token[1] <= '7');
}

int isImmediate(const char *p_token)
{
    if (p_token == NULL || p_token[0] != '#')
        return 0;
    if (p_token[1] == '-' || isdigit((unsigned char)p_token[1]))
    {
        return 1;
    }
    return 0;
}

int isDirective(const char *p_token)
{
    if (p_token == NULL)
        return 0;
    return (
        strcmp(p_token, ".data") == 0 ||
        strcmp(p_token, ".string") == 0 ||
        strcmp(p_token, ".entry") == 0 ||
        strcmp(p_token, ".extern") == 0);
}

int isInstruction(const char *p_token)
{
    const char *instructions[] = {
        "mov", "cmp", "add", "sub", "lea",
        "clr", "not", "inc", "dec", "jmp",
        "bne", "jsr", "red", "prn", "rts", "stop"};
    int i;
    for (i = 0; i < 16; i++)
    { /* Run through the istructions and check token[i] is equal to one of them*/
        if (strcmp(p_token, instructions[i]) == 0)
            return 1;
    }
    return 0;
}

struct string_sep_result stringSep(char *p_str)
{
    char *p_char;
    struct string_sep_result result = {0};
    while (isspace(*p_str))
        p_str++;
    if (*p_str == '\0')
    {
        return result;
    }
    do
    {
        result.p_strings[result.strings_count] = p_str;
        result.strings_count++;
        p_char = strpbrk(p_str, SPACES);
        if (p_char)
        {
            *p_char = '\0';
            p_char++;
            while (isspace(*p_char))
                p_char++;
            if (*p_char == '\0')
                break;
            p_str = p_char;
        }
        else
        {
            break;
        }
    } while (1);
    return result;
}

absTree *createEmptyAst()
{
    int i;
    absTree *p_ast = (absTree *)malloc(sizeof(absTree));
    if (!p_ast)
        return NULL;

    /* Clear any garbage values */
    memset(p_ast, 0, sizeof(absTree)); /* Set all fields to zero/NULL */

    /* Set the node as empty by default */
    p_ast->ast_type = ast_empty;
    p_ast->syntax_error[0] = '\0';
    p_ast->line_label[0] = '\0';

    /* Set operand types to something invalid */
    for (i = 0; i < 2; i++)
    {
        p_ast->ast_options.instr.operands[i].operand_type = AST_OPERAND_NONE;
        p_ast->ast_options.instr.operands[i].operand_option.p_operand_label = NULL;
    }
    p_ast->ast_options.dir.dir_options.data.count = 0;
    p_ast->ast_options.dir.dir_options.p_dir_label = "\0";

    return p_ast;
}

int getInstructionType(const char *P_INSTR)
{
    if (strcmp(P_INSTR, "mov") == 0)
        return ast_mov;
    if (strcmp(P_INSTR, "cmp") == 0)
        return ast_cmp;
    if (strcmp(P_INSTR, "add") == 0)
        return ast_add;
    if (strcmp(P_INSTR, "sub") == 0)
        return ast_sub;
    if (strcmp(P_INSTR, "lea") == 0)
        return ast_lea;
    if (strcmp(P_INSTR, "clr") == 0)
        return ast_clr;
    if (strcmp(P_INSTR, "not") == 0)
        return ast_not;
    if (strcmp(P_INSTR, "inc") == 0)
        return ast_inc;
    if (strcmp(P_INSTR, "dec") == 0)
        return ast_dec;
    if (strcmp(P_INSTR, "jmp") == 0)
        return ast_jmp;
    if (strcmp(P_INSTR, "bne") == 0)
        return ast_bne;
    if (strcmp(P_INSTR, "jsr") == 0)
        return ast_jsr;
    if (strcmp(P_INSTR, "red") == 0)
        return ast_red;
    if (strcmp(P_INSTR, "prn") == 0)
        return ast_prn;
    if (strcmp(P_INSTR, "rts") == 0)
        return ast_rts;
    if (strcmp(P_INSTR, "stop") == 0)
        return ast_stop;
    return -1;
}

int getDirectiveType(const char *P_DIRECTIVE)
{
    if (strcmp(P_DIRECTIVE, ".data") == 0)
        return ast_data;
    if (strcmp(P_DIRECTIVE, ".string") == 0)
        return ast_string;
    if (strcmp(P_DIRECTIVE, ".entry") == 0)
        return ast_entry;
    if (strcmp(P_DIRECTIVE, ".extern") == 0)
        return ast_extern;
    return -1;
}

int handleLabel(const char *p_token, absTree *p_ast)
{
    int len;
    char label_name[MAX_LABEL_LENGTH + 1];

    if (!p_token)
        return 0;
    
    if (p_token[0] == '&')
    {
        return 0; /* Invalid label name */
    }

    len = strlen(p_token);
    if (len <= 1 || p_token[len - 1] != ':')
        return 0;

    if (len - 1 > MAX_LABEL_LENGTH)
    {
        sprintf(p_ast->syntax_error,  "in line %d: Label name too long.\n", p_ast->line_number);
        p_ast->error_found = 1;
        return 1; /* parsed, but invalid */
    }
    
    strncpy(label_name, p_token, len - 1); /* Remove ':' */
    label_name[len - 1] = '\0';            /* Null - terminate */

    if (!isValidLabelName(label_name))
    {
        sprintf(p_ast->syntax_error, "in line %d: Invalid label name.\n", p_ast->line_number);
        p_ast->error_found = 1;
        return 1;
    }
        if (isInstruction(label_name) || isDirective(label_name))
    {
        sprintf(p_ast->syntax_error, "in line %d: Label name '%s' is a reserved keyword.\n", p_ast->line_number, label_name);
        p_ast->error_found = 1;
        return 1;
    }

    if (isMacroDefined(label_name))
    {
        sprintf(p_ast->syntax_error, "in line %d: Label name '%s' conflicts with existing macro name.\n", p_ast->line_number, label_name);
        p_ast->error_found = 1;
        return 1;
    }

    strncpy(p_ast->line_label, label_name, MAX_LABEL_LENGTH);
    return 1;
}

void handleDirective(char *const *pp_tokens, int start, int count, absTree *p_ast, SymbolTable *p_symbols)
{
    int dir_type = getDirectiveType(pp_tokens[start]);
    if (dir_type == -1)
    {
        sprintf(p_ast->syntax_error, "in line %d: Invalid directive.\n", p_ast->line_number);
        p_ast->error_found = 1;
        return;
    }

    p_ast->ast_type = ast_dir;
    p_ast->ast_options.dir.dir_type = dir_type;
    start++;

    if (start >= count)
    {
        sprintf(p_ast->syntax_error, "in line %d: Missing argument for directive.\n", p_ast->line_number);
        p_ast->error_found = 1;
        return;
    }
    switch (dir_type)
    {
    case ast_data:
    {
        char full_data[MAX_LINE_LENGTH + 1] = "";
        int i;

        if (start >= count)
        {
            sprintf(p_ast->syntax_error, "in line %d: Missing argument for directive.\n", p_ast->line_number);
            p_ast->error_found = 1;
            break;
        }

        /* Combine all remaining tokens into a single comma separated string */
        for (i = start; i < count; ++i)
        {
            if (i > start)
                strcat(full_data, " "); /* Add a space between tokens */
            strcat(full_data, pp_tokens[i]);
        }

        parseDataValues(full_data, p_ast->ast_options.dir.dir_options.data.values, p_ast);
        break;
    }
    case ast_string:
    {
        if (!parseStringLiteral(pp_tokens, start, count, &p_ast->ast_options.dir.dir_options.p_string))
        {
            sprintf(p_ast->syntax_error, "in line %d: Invalid string format.\n", p_ast->line_number);
            p_ast->error_found = 1;
        }
        break;
    }
    case ast_entry:
    {
        char *label;
        SymbolResult res;

        if (start >= count)
        {
            sprintf(p_ast->syntax_error, "in line %d: Missing label for .entry directive.\n", p_ast->line_number);
            p_ast->error_found = 1;
            return;
        }

        label = pp_tokens[start];

        if (!isValidLabelName(label))
        {
            sprintf(p_ast->syntax_error, "in line %d: Invalid label name in .entry directive.\n", p_ast->line_number);
            p_ast->error_found = 1;
            break;
        }

        if (start + 1 < count)
        {
            sprintf(p_ast->syntax_error, "in line %d: Too many arguments in .entry directive.\n", p_ast->line_number);
            p_ast->error_found = 1;
            break;
        }

        res = trackEntryLabel(p_symbols, label);
        if (res == SYMBOL_DUPLICATE)
        {
            sprintf(p_ast->syntax_error, "in line %d: Duplicate .entry declaration for label '%s'.\n",
                    p_ast->line_number, label);
            p_ast->error_found = 1;
            break;
        }
        else if (res == SYMBOL_TABLE_FULL)
        {
            sprintf(p_ast->syntax_error, "in line %d: Entry label table is full.\n", p_ast->line_number);
            p_ast->error_found = 1;
            break;
        }

        p_ast->ast_type = ast_dir;
        p_ast->ast_options.dir.dir_type = ast_entry;
        p_ast->ast_options.dir.dir_options.p_dir_label = label;
        break;
    }

    case ast_extern:
    {
        char *label;
        SymbolResult res;

        if (start >= count)
        {
            sprintf(p_ast->syntax_error, "in line %d: Missing label in .extern directive.\n", p_ast->line_number);
            p_ast->error_found = 1;
            break;
        }

        label = pp_tokens[start];

        if (!isValidLabelName(label))
        {
            sprintf(p_ast->syntax_error, "in line %d: Invalid label in .extern directive.\n", p_ast->line_number);
            p_ast->error_found = 1;
            break;
        }

        if (start + 1 < count)
        {
            sprintf(p_ast->syntax_error, "in line %d: Too many arguments in .extern directive.\n", p_ast->line_number);
            p_ast->error_found = 1;
            break;
        }

        /* Add the label to the symbol table as an external reference */
        res = addSymbol(p_symbols, label, SYMBOL_TYPE_EXTERN);
        p_ast->ast_options.dir.dir_options.p_dir_label = label;
        
        if (res == SYMBOL_DUPLICATE)
        {
            sprintf(p_ast->syntax_error, "in line %d: Duplicate label declaration for label '%s'.\n", p_ast->line_number, label);
            p_ast->error_found = 1;
        }
        else if (res == SYMBOL_TABLE_FULL)
        {
            sprintf(p_ast->syntax_error, "in line %d: Symbol table is full.\n", p_ast->line_number);
            p_ast->error_found = 1;
        }

        break;
    }
    default:
        sprintf(p_ast->syntax_error, "in line %d: Unhandled directive.\n", p_ast->line_number); 
        p_ast->error_found = 1;
        break;
    }
}

void handleInstruction(char *const *pp_tokens, int start, int count, absTree *p_ast)
{
    int i;
    int operand_count = 0;
    int expected = 0;
    const char *p_instr = pp_tokens[start];

    int instr_type = getInstructionType(p_instr);
    if (instr_type == -1)
    {
        sprintf(p_ast->syntax_error, "in line %d: Invalid instruction.\n", p_ast->line_number);
        p_ast->error_found = 1;
        return;
    }

    p_ast->ast_type = ast_instr;
    p_ast->ast_options.instr.instr_type = instr_type;
    start++;

    expected = expectedOperandCount(instr_type);

    while (start < count && operand_count < expected)
    {
        const char *p_op = pp_tokens[start];

        /* If we're expecting a comma */
        if (operand_count > 0)
        {
            if (strcmp(p_op, ",") != 0)
            {
                sprintf(p_ast->syntax_error, "in line %d: Missing comma between operands.\n", p_ast->line_number);
                p_ast->error_found = 1;
                return;
            }
            start++;
            if (start >= count)
            {
                sprintf(p_ast->syntax_error, "in line %d: Missing operand after comma.\n", p_ast->line_number);
                p_ast->error_found = 1;
                return;
            }
            p_op = pp_tokens[start]; /* Next operand after comma */
        }

        parseOperand(p_op, p_ast, operand_count);

        operand_count++;
        start++;
    }

    for (i = operand_count; i < MAX_OPERANDS; ++i)
    {
        p_ast->ast_options.instr.operands[i].operand_type = AST_OPERAND_NONE;
        memset(&p_ast->ast_options.instr.operands[i].operand_option, 0,
               sizeof(p_ast->ast_options.instr.operands[i].operand_option));
    }

    if (operand_count < expected)
    {
        sprintf(p_ast->syntax_error, "in line %d: Too few operands for instruction '%s'.\n", p_ast->line_number, getInstructionName(instr_type));
        p_ast->error_found = 1;
        return;
    }

    if (start < count)
    {
        sprintf(p_ast->syntax_error, "in line %d: Extra tokens after instruction '%s'.\n", p_ast->line_number, getInstructionName(instr_type));
        p_ast->error_found = 1;
        return;
    }

    if (!p_ast->error_found && expected == 2)
    {
        int src_type = p_ast->ast_options.instr.operands[0].operand_type;
        int dst_type = p_ast->ast_options.instr.operands[1].operand_type;
        int instr = p_ast->ast_options.instr.instr_type;

        /* Restriction: destination cannot be immediate */
        if ((instr == ast_mov || instr == ast_add || instr == ast_sub || instr == ast_lea) && dst_type == ast_immediate)
        {
            sprintf(p_ast->syntax_error, "in line %d: Destination operand cannot be immediate for instruction '%s'.\n",
                    p_ast->line_number, getInstructionName(instr));
            p_ast->error_found = 1;
            return;
        }

        /* Restriction: source of LEA must be direct label */
        if (instr == ast_lea && src_type != ast_direct_label)
        {
            sprintf(p_ast->syntax_error, "in line %d: Source operand for 'lea' must be a label.\n", p_ast->line_number);
            p_ast->error_found = 1;
            return;
        }        
    }

    if (!p_ast->error_found && expected == 1)
    {
        int type = p_ast->ast_options.instr.operands[0].operand_type;
        int instr = p_ast->ast_options.instr.instr_type;

        if ((instr == ast_clr || instr == ast_not || instr == ast_inc || instr == ast_dec ||
            instr == ast_red) && type == ast_immediate)
        {
            sprintf(p_ast->syntax_error, "in line %d: Destination operand cannot be immediate for instruction '%s'.\n",
                    p_ast->line_number, getInstructionName(instr));
            p_ast->error_found = 1;
            return;
        }

        if ((instr == ast_jmp || instr == ast_bne || instr == ast_jsr) &&
            !(type == ast_direct_label || type == ast_relative_label))
        {
            sprintf(p_ast->syntax_error, "in line %d: Operand for '%s' must be a label or relative.\n",
                    p_ast->line_number, getInstructionName(instr));
            p_ast->error_found = 1;
            return;
        }

        if ((instr == ast_rts || instr == ast_stop) && type != ast_empty)
        {
            sprintf(p_ast->syntax_error, "in line %d: Instruction '%s' must not have operands.\n",
                    p_ast->line_number, getInstructionName(instr));
            p_ast->error_found = 1;
            return;
        }
    }
}

int parseStringLiteral(char *const *pp_tokens, int start, int count, char **p_result)
{
    static char temp[MAX_LINE_LENGTH + 1];
    int i, len = 0;

    temp[0] = '\0';

    /* Check if there are enough tokens */
    if (start >= count)
    {
        return 0;
    }

    /* Concatenate tokens into temp string */
    for (i = start; i < count; ++i)
    {
        if (len + strlen(pp_tokens[i]) + 1 >= MAX_LINE_LENGTH)
            return 0;

        if (i > start)
        {
            strcat(temp, " ");
            len++;
        }

        strcat(temp, pp_tokens[i]);
        len += strlen(pp_tokens[i]);
    }

    /* Must start and end with quotes */
    if (len < 2 || temp[0] != '"' || temp[len - 1] != '"')
    {
        return 0; /* Missing opening or closing quote */
    }

    /* No extra characters outside quotes */
    temp[len - 1] = '\0'; /* remove closing quote */
    *p_result = temp + 1; /* skip opening quote */

    return 1;
}

void parseDataValues(const char *input, int *values, absTree *p_ast)
{
    char temp[MAX_LINE_LENGTH + 1];
    char *token;
    int count = 0;
    int i, data_input_length, comma_check_length;

    /* Copy input safely */
    strncpy(temp, input, MAX_LINE_LENGTH);
    temp[MAX_LINE_LENGTH] = '\0';

    data_input_length = strlen(temp);

    /* Check for empty input */
    if (data_input_length == 0)
    {
        sprintf(p_ast->syntax_error, "in line %d: Missing data values after .data.\n", p_ast->line_number);
        p_ast->error_found = 1;
        return;
    }

    /* Check for leading comma */
    if (temp[0] == ',')
    {
        sprintf(p_ast->syntax_error, "in line %d: Unexpected comma before first data value.\n", p_ast->line_number);
        p_ast->error_found = 1;
        return;
    }

    /* Check for trailing comma */
    if (temp[data_input_length - 1] == ',')
    {
        sprintf(p_ast->syntax_error, "in line %d: Trailing comma after last data value.\n", p_ast->line_number);
        p_ast->error_found = 1;
        return;
    }

    /* Check for double commas */
    i = 0;
    comma_check_length = strlen(temp);

    while (i < comma_check_length)
    {
        if (temp[i] == ',')
        {
            int j = i + 1;
            while (j < comma_check_length && isspace((unsigned char)temp[j]))
            {
                j++;
            }
            if (j < comma_check_length && temp[j] == ',')
            {
                sprintf(p_ast->syntax_error, "in line %d: Consecutive commas found in data values.\n", p_ast->line_number);
                p_ast->error_found = 1;
                return;
            }
        }
        i++;
    }

    /* Tokenize the string by commas */
    token = strtok(temp, ",");

    while (token != NULL && count < MAX_DATA_VALUES)
    {
        char *end;
        char *endptr;
        int value;

        /* Trim leading spaces */
        while (isspace((unsigned char)*token))
        {
            token++;
        }

        end = token + strlen(token) - 1;
        while (end > token && isspace((unsigned char)*end))
        {
            *end-- = '\0';
        }

        /* Check if token is empty after trimming */
        if (*token == '\0')
        {
            sprintf(p_ast->syntax_error, "in line %d: Empty value between commas in data values.\n", p_ast->line_number);
            p_ast->error_found = 1;
            return;
        }

        /* Validate token: should be a number (may start with '-') */
        i = 0;
        if (token[0] == '-' || token[0] == '+')
        {
            i = 1;
        }

        if (token[i] == '\0')
        {
            sprintf(p_ast->syntax_error, "in line %d: Lone '%c' found without a number in data values.\n", p_ast->line_number, token[0]);
            p_ast->error_found = 1;
            return;
        }

        value = strtol(token, &endptr, 10);
        if (*endptr != '\0')
        {
            sprintf(p_ast->syntax_error, "in line %d: Invalid token '%s' in data list.\n", p_ast->line_number, token);
            p_ast->error_found = 1;
            return;
        }

        /* Convert to integer */
        values[count++] = value;

        /* Get next token */
        token = strtok(NULL, ",");
    }

    /* Check if too many values */
    if (token != NULL && count >= MAX_DATA_VALUES)
    {
        sprintf(p_ast->syntax_error, "in line %d: Too many data values (maximum %d allowed).\n", p_ast->line_number, MAX_DATA_VALUES);
        p_ast->error_found = 1;
        return;
    }

    /* Successfully parsed */
    p_ast->ast_options.dir.dir_options.data.count = count;
    return;
}

void parseOperand(const char *token, absTree *p_ast, int operand_index)
{
    if (token == NULL || token[0] == '\0')
    {
        sprintf(p_ast->syntax_error, "in line %d: Empty operand.\n", p_ast->line_number);
        p_ast->error_found = 1;
        return;
    }

    /* Immediate value */
    if (token[0] == '#')
    {
        int value;
        if (sscanf(token + 1, "%d", &value) == 1)
        {
            p_ast->ast_options.instr.operands[operand_index].operand_type = ast_immediate;
            p_ast->ast_options.instr.operands[operand_index].operand_option.immediate = value;
            return;
        }
        else
        {
            sprintf(p_ast->syntax_error, "in line %d: Invalid immediate value.\n", p_ast->line_number);
            p_ast->error_found = 1;
            return;
        }
    }

    /* Register name */
    if (token[0] == 'r' && isdigit((unsigned char)token[1]) && token[2] == '\0')
    {
        int reg = token[1] - '0';
        if (reg >= 0 && reg <= 7) /* Assuming r0 to r7 are valid */
        {
            p_ast->ast_options.instr.operands[operand_index].operand_type = ast_register;
            p_ast->ast_options.instr.operands[operand_index].operand_option.reg = reg;
            return;
        }
        else
        {
            sprintf(p_ast->syntax_error, "in line %d: Invalid register '%s'. Must be r0 to r7.\n", p_ast->line_number, token);
            p_ast->error_found = 1;
            return;
        }
    }

    /* Relative label (starts with &) */
    if (token[0] == '&')
    {
        if (isValidLabelName(token + 1))
        {
            p_ast->ast_options.instr.operands[operand_index].operand_type = ast_relative_label;
            p_ast->ast_options.instr.operands[operand_index].operand_option.p_operand_label = myStrDup(token + 1); /* store label */
            return;
        }
        if (isMacroDefined(token + 1))
        {
            sprintf(p_ast->syntax_error, "in line %d: Relative operand '%s' cannot be a macro name.\n", p_ast->line_number, token + 1);
            p_ast->error_found = 1;
            return;
        }
        else if (isDirective(token + 1) || isInstruction(token + 1))
        {
            sprintf(p_ast->syntax_error, "in line %d: Invalid operand name.\n", p_ast->line_number);
            p_ast->error_found = 1;
            return;
        }
        else if (token[1] == '\0')
        {
            sprintf(p_ast->syntax_error, "in line %d: Empty operand.\n", p_ast->line_number);
            p_ast->error_found = 1;
            return;
        }
        else
        {
            sprintf(p_ast->syntax_error, "in line %d: Invalid relative label '%s'.\n", p_ast->line_number, token + 1);
            p_ast->error_found = 1;
            return;
        }
    }

    /* Regular label */
    if (isValidLabelName(token))
    {
        if (isInstruction(token) || isDirective(token))
        {
            sprintf(p_ast->syntax_error, "in line %d: Operand '%s' cannot be a reserved word.\n", p_ast->line_number, token);
            p_ast->error_found = 1;
            return;
        }
        if (isMacroDefined(token))
        {
            sprintf(p_ast->syntax_error, "in line %d: Operand '%s' cannot be a macro name.\n", p_ast->line_number, token);
            p_ast->error_found = 1;
            return;
        }
        p_ast->ast_options.instr.operands[operand_index].operand_type = ast_direct_label;
        p_ast->ast_options.instr.operands[operand_index].operand_option.p_operand_label = myStrDup(token);
        return;
    }

    /* Anything else is invalid */
    sprintf(p_ast->syntax_error, "in line %d: Invalid operand '%s'.\n", p_ast->line_number, token);
    p_ast->error_found = 1;
    return;
}

int expectedOperandCount(int instr_type)
{
    switch (instr_type)
    {
    case ast_rts:
    case ast_stop:
        return 0;
    case ast_clr:
    case ast_not:
    case ast_inc:
    case ast_dec:
    case ast_jmp:
    case ast_bne:
    case ast_jsr:
    case ast_red:
    case ast_prn:
        return 1;
    case ast_mov:
    case ast_cmp:
    case ast_add:
    case ast_sub:
    case ast_lea:
        return 2;
    default:
        return -1; /* unknown */
    }
}

const char* getInstructionName(int instr_type)
{
    switch (instr_type)
    {
        case ast_mov: return "mov";
        case ast_cmp: return "cmp";
        case ast_add: return "add";
        case ast_sub: return "sub";
        case ast_lea: return "lea";
        case ast_clr: return "clr";
        case ast_not: return "not";
        case ast_inc: return "inc";
        case ast_dec: return "dec";
        case ast_jmp: return "jmp";
        case ast_bne: return "bne";
        case ast_jsr: return "jsr";
        case ast_red: return "red";
        case ast_prn: return "prn";
        case ast_rts: return "rts";
        case ast_stop: return "stop";
        default: return "unknown";
    }
}

void preprocessLine(char *line)
{
    char buffer[MAX_LINE_LENGTH + 1];
    int i = 0, j = 0;

    while (line[i] != '\0' && j < MAX_LINE_LENGTH - 1)
    {
        if (line[i] == ',')
        {
            buffer[j++] = ' ';
            buffer[j++] = ','; /* keep the comma for error checking */
            buffer[j++] = ' ';
            i++;
        }
        else
        {
            buffer[j++] = line[i++];
        }
    }

    buffer[j] = '\0';
    strncpy(line, buffer, MAX_LINE_LENGTH);
}

int isValidLabelName(const char *name)
{
    int i;

    if (!name || !isalpha((unsigned char)name[0]))
        return 0;

    for (i = 1; name[i] != '\0'; ++i)
    {
        if (!isalnum((unsigned char)name[i]))
            return 0;
    }

    return 1;
}

void validateInstructionLabels(const absTreeList *p_tree, SymbolTable *p_symbols, const char *file_name, int *p_error)
{
    absTreeNode *p_node = p_tree->p_head;

    while (p_node)
    {
        absTree *p_ast = &p_node->line;

        if (p_ast->ast_type == ast_instr)
        {
            int j;
            for (j = 0; j < MAX_OPERANDS; ++j)
            {
                int op_type = p_ast->ast_options.instr.operands[j].operand_type;

                if ((op_type == ast_direct_label || op_type == ast_relative_label))
                {
                    const char *label = p_ast->ast_options.instr.operands[j].operand_option.p_operand_label;

                    if (label != NULL && findSymbolByName(p_symbols, label) == NULL)
                    {
                        printf("in file %s: in line %d: Undefined label '%s'.\n", file_name, p_ast->line_number, label);
                        *p_error = 1; /* Set error flag */
                    }
                }
            }
        }

        p_node = p_node->p_next;
    }
}

int parseFileAndBuildAst(char *file_path, absTreeList *p_tree, SymbolTable *p_symbols, int *is_error, char *file_name)
{
    FILE *p_file = fopen(file_path, "r");
    char buffer[MAX_LINE_LENGTH + 1];
    int line_number = 0;
        
    if (!p_file)
    {
        perror("Failed to open file, try another path");
        return -1; 
    }

    while (fgets(buffer, MAX_LINE_LENGTH, p_file) != NULL)
    {

        struct string_sep_result result;
        absTree *p_ast;

        ++line_number;

        /* Preprocess line */
        buffer[strcspn(buffer, "\n")] = '\0';

        preprocessLine(buffer);

        result = stringSep(buffer);

        /* Build AST */
        p_ast = createEmptyAst();

        parseTokensToAst(&result, p_symbols, p_ast, line_number);
        if (p_ast->error_found)
        {
            printf("in file %s: %s", file_name, p_ast->syntax_error);
            *is_error = 1; /* Set error flag */
            addAbsTreeLine(p_tree, p_ast);
            continue; /* Skip to the next line */
        }

        fill_ast_node(p_ast);

        if (p_ast->ast_type == ast_dir &&
            (p_ast->ast_options.dir.dir_type == ast_entry ||
             p_ast->ast_options.dir.dir_type == ast_extern))
        {
            char *original = p_ast->ast_options.dir.dir_options.p_dir_label;
            if (original != NULL)
            {
                p_ast->ast_options.dir.dir_options.p_dir_label = myStrDup(original);
            }
        }

        /* Assign address to .extern label explicitly (not via line_label) */
        if (p_ast->ast_type == ast_dir &&
            p_ast->ast_options.dir.dir_type == ast_extern)
        {
            char *extern_label = p_ast->ast_options.dir.dir_options.p_dir_label;
            if (extern_label != NULL)
            {
                Symbol *sym = findSymbolByName(p_symbols, extern_label);
                if (sym)
                {
                    sym->address = 0; /* Explicitly set EXTERN symbol address to 0 */
                }
            }
        }

        /* Assign address for labels on the left (if not extern) */
        if (p_ast->line_label[0] != '\0')
        {
            Symbol *sym = findSymbolByName(p_symbols, p_ast->line_label);
            if (sym && sym->type != SYMBOL_TYPE_EXTERN)
            {
                if (p_ast->ast_type == ast_instr)
                {
                    /* Adjust ic address, considering it starts from 100 */
                    sym->address = ic + 100;
                }
                else if (p_ast->ast_type == ast_dir &&
                         (p_ast->ast_options.dir.dir_type == ast_data ||
                          p_ast->ast_options.dir.dir_type == ast_string))
                {
                    sym->address = (ic + dc) + 100; /* Adjust dc address */
                }
            }
        }

        /* Update counters */
        if (p_ast->ast_type == ast_instr)
        {
            ic += p_ast->word_count; /* Update ic after instruction processing */
        }
        else if (p_ast->ast_type == ast_dir &&
                 (p_ast->ast_options.dir.dir_type == ast_data ||
                  p_ast->ast_options.dir.dir_type == ast_string))
        {
            dc += p_ast->word_count; /* Update dc after data processing */
        }

        addAbsTreeLine(p_tree, p_ast);
    }
    
    fclose(p_file);
    validateInstructionLabels(p_tree, p_symbols, file_name, is_error);
    return *is_error; /* Success */
}

void parseTokensToAst(const struct string_sep_result *P_RESULT, SymbolTable *p_symbols, absTree *p_ast, int line_number)
{
    int index = 0;
    const char *TOKEN;

    p_ast->error_found = 0; /* Reset error flag */

    if (P_RESULT == NULL || p_ast == NULL)
    {
        return;
    }

    memset(p_ast, 0, sizeof(absTree)); /* Clear any garbage values */
    p_ast->line_number = line_number;  /* Set line number for tracking */

    if (P_RESULT->strings_count == 0)
    {
        p_ast->ast_type = ast_empty;
        return;
    }

    if(*P_RESULT->p_strings[0] == ';')
    {
        p_ast->ast_type = ast_comment;
        return;
    }

    /* Check label */
    if (handleLabel(P_RESULT->p_strings[0], p_ast))
    {
        SymbolResult result;
        index = 1;

        if (p_ast->error_found)
        {
            return; /* Error in label handling */
        }
        
        if (index < P_RESULT->strings_count)
        {
            const char *next_token = P_RESULT->p_strings[index];
            SymbolType symbol_type = SYMBOL_TYPE_NONE;

            /* Only .extern labels go into the symbol table here */
            if (strcmp(next_token, ".extern") == 0)
            {
                symbol_type = SYMBOL_TYPE_EXTERN;
            }
            
            /* Attempt to add the label */
            result = addSymbol(p_symbols, p_ast->line_label, symbol_type);

            if (result == SYMBOL_DUPLICATE)
            {
                sprintf(p_ast->syntax_error, "in line %d: Duplicate label declaration for label '%s'.\n", p_ast->line_number, p_ast->line_label);
                p_ast->error_found = 1;
                return;
            }
            else if (result == SYMBOL_TABLE_FULL)
            {
                sprintf(p_ast->syntax_error, "in line %d: Symbol table is full.\n", p_ast->line_number);
                p_ast->error_found = 1;
                return;
            }
        }
    }

    if (index >= P_RESULT->strings_count)
    {
        sprintf(p_ast->syntax_error, "in line %d: Label '%s' declared without associated command or directive.\n", p_ast->line_number, p_ast->line_label);
        p_ast->error_found = 1;
        return;
    }

    /* Directive */

    if (isDirective(P_RESULT->p_strings[index]))
    {
        handleDirective(P_RESULT->p_strings, index, P_RESULT->strings_count, p_ast, p_symbols);
        return;
    }

    /* Instruction */
    if (isInstruction(P_RESULT->p_strings[index]))
    {
        handleInstruction(P_RESULT->p_strings, index, P_RESULT->strings_count, p_ast);
        return;
    }

    /* Unknown */
    TOKEN = P_RESULT->p_strings[index];

    if (isdigit((unsigned char)TOKEN[0]))
    {
        sprintf(p_ast->syntax_error, "in line %d: Syntax error: unexpected number '%s'. Expected a command or directive.\n", p_ast->line_number, TOKEN);
    }
    else
    {
        sprintf(p_ast->syntax_error, "in line %d: Unknown directive or instruction: '%s'.\n", p_ast->line_number, TOKEN);
    }
    p_ast->error_found = 1;
    p_ast->ast_type = ast_empty;
    return;
}

char *myStrDup(const char *src)
{
    char *dst;
    dst = malloc(strlen(src) + 1); /* +1 for the null terminator */

    if (!src)
        return NULL;
    if (dst)
    {
        strncpy(dst, src, strlen(src) + 1);
    }
    return dst;
}

int count_instruction_words(const absTree *node)
{
    int i;
    int count;
    count = 1; /* 1 word for the opcode */

    if (!node || node->ast_type != ast_instr)
        return 0;

    for (i = 0; i < MAX_OPERANDS; ++i)
    {
        int type = node->ast_options.instr.operands[i].operand_type;
        switch (type)
        {
        case ast_immediate:
        case ast_direct_label:
        case ast_relative_label:
            count += 1; /* These add 1 word */
            break;

        case ast_register:
        case AST_OPERAND_NONE:
        default:
            /* No additional word */
            break;
        }
    }

    return count;
}

int count_directive_words(const absTree *node)
{
    if (!node || node->ast_type != ast_dir)
        return 0;

    switch (node->ast_options.dir.dir_type)
    {
    case ast_data:
        return node->ast_options.dir.dir_options.data.count;
    case ast_string:
        if (node->ast_options.dir.dir_options.p_string)
            return strlen(node->ast_options.dir.dir_options.p_string) + 1;
        break;
    default:
        break;
    }

    return 0;
}

void fill_ast_node(absTree *node)
{
    if (!node)
        return;

    if (node->ast_type == ast_instr)
    {
        node->word_count = count_instruction_words(node);
    }
    else if (node->ast_type == ast_dir)
    {
        node->word_count = count_directive_words(node);
    }
    else
    {
        node->word_count = 0;
    }
}
