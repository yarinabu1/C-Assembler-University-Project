#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "parser.h"
#include "absTreeList.h"
#include "symbolTable.h"
#include "defines.h"

void initAbsTreeList(absTreeList *p_list)
{
    p_list->p_head = NULL;
    p_list->p_tail = NULL;
    p_list->count_lines = 0;
}

int addAbsTreeLine(absTreeList *p_list, const absTree *P_LINE)
{

    absTreeNode *p_new_node = (absTreeNode *)malloc(sizeof(absTreeNode));
    if (!p_new_node)
    {
        return 0; /* Memory allocation failed */
    }
    p_new_node->line = *P_LINE;
    p_new_node->p_next = NULL;

    if (P_LINE->ast_type == ast_dir)
    {

        if (P_LINE->ast_options.dir.dir_type == ast_string && P_LINE->ast_options.dir.dir_options.p_string)
        {

            p_new_node->line.ast_options.dir.dir_options.p_string = myStrDup(P_LINE->ast_options.dir.dir_options.p_string);
        }
        else if ((P_LINE->ast_options.dir.dir_type == ast_entry || P_LINE->ast_options.dir.dir_type == ast_extern) && P_LINE->ast_options.dir.dir_options.p_dir_label)
        {
            p_new_node->line.ast_options.dir.dir_options.p_dir_label = myStrDup(P_LINE->ast_options.dir.dir_options.p_dir_label);

        }
    }


    if (p_list->p_tail)
    {
        p_list->p_tail->p_next = p_new_node;
    }
    else
    {
        p_list->p_head = p_new_node;
    }

    p_list->p_tail = p_new_node;
    p_list->count_lines++;

    return 1;
}

void freeAbsTreeList(absTreeList *p_list)
{
    absTreeNode *p_current = p_list->p_head;
    while (p_current)
    {
        absTreeNode *p_temp = p_current;

        if (p_temp->line.ast_type == ast_dir)
        {
            if (p_temp->line.ast_options.dir.dir_type == ast_string && p_temp->line.ast_options.dir.dir_options.p_string)
            {
                free(p_temp->line.ast_options.dir.dir_options.p_string);
            }
            else if ((p_temp->line.ast_options.dir.dir_type == ast_entry || p_temp->line.ast_options.dir.dir_type == ast_extern) && p_temp->line.ast_options.dir.dir_options.p_dir_label)
            {
                free(p_temp->line.ast_options.dir.dir_options.p_dir_label);
            }
        }

        p_current = p_current->p_next;
        free(p_temp);
    }

    p_list->p_head = NULL;
    p_list->p_tail = NULL;
    p_list->count_lines = 0;
}