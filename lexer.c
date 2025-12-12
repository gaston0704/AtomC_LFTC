#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

#include "lexer.h"
#include "utils.h"

Token *tokens; // single linked list of tokens
Token *lastTk; // the last token in list

int line = 1; // the current line in the input file
int constanta_double = 0;
// adds a token to the end of the tokens list and returns it
// sets its code and line
Token *addTk(int code)
{
	Token *tk = safeAlloc(sizeof(Token));
	tk->code = code;
	tk->line = line;
	tk->next = NULL;
	if (lastTk)
	{
		lastTk->next = tk;
	}
	else
	{
		tokens = tk;
	}
	lastTk = tk;
	return tk;
}

char *extract(const char *begin, const char *end)
{
	size_t len = end - begin;
	char *string = safeAlloc(len + 1);
	strncpy(string, begin, len);
	string[len] = '\0';
	return string;
}

Token *tokenize(const char *pch)
{
	const char *start;
	Token *tk;
	for (;;)
	{
		switch (*pch)
		{
		case ' ':
		case '\t':
			pch++;
			break;
		case '\r': // handles different kinds of newlines (Windows: \r\n, Linux: \n, MacOS, OS X: \r or \n)
			if (pch[1] == '\n')
				pch++;
			// fallthrough to \n
		case '\n':
			line++;
			pch++;
			break;
		case '\0':
			addTk(END);
			return tokens;
		case ',':
			addTk(COMMA);
			pch++;
			break;
		case ';':
			addTk(SEMICOLON);
			pch++;
			break;
		case '(':
			addTk(LPAR);
			pch++;
			break;
		case ')':
			addTk(RPAR);
			pch++;
			break;
		case '[':
			addTk(LBRACKET);
			pch++;
			break;
		case ']':
			addTk(RBRACKET);
			pch++;
			break;
		case '{':
			addTk(LACC);
			pch++;
			break;
		case '}':
			addTk(RACC);
			pch++;
			break;
		case '+':
			addTk(ADD);
			pch++;
			break;
		case '-':
			addTk(SUB);
			pch++;
			break;
		case '*':
			addTk(MUL);
			pch++;
			break;
		case '/':
			if (pch[1] == '/')
			{
				pch += 2;
				while (*pch != '\n' && *pch != '\0')
				{
					pch++;
				}
			}
			else
			{
				addTk(DIV);
				pch++;
			}
			break;
		case '.':
			addTk(DOT);
			pch++;
			break;
		case '&':
			if (pch[1] == '&')
			{
				addTk(AND);
				pch += 2;
			}
			else
			{
				err("operator gresit &&");
				pch++;
			}
			break;
		case '|':
			if (pch[1] == '|')
			{
				addTk(OR);
				pch += 2;
			}
			else
			{
				err("operator gresit ||");
				pch++;
			}
			break;
		case '!':
			if (pch[1] == '=')
			{
				addTk(NOTEQ);
				pch += 2;
			}
			else
			{
				addTk(NOT);
				pch++;
			}
			break;
		case '<':
			if (pch[1] == '=')
			{
				addTk(LESSEQ);
				pch += 2;
			}
			else
			{
				addTk(LESS);
				pch++;
			}
			break;
		case '>':
			if (pch[1] == '=')
			{
				addTk(GREATEREQ);
				pch += 2;
			}
			else
			{
				addTk(GREATER);
				pch++;
			}
			break;
		case '=':
			if (pch[1] == '=')
			{
				addTk(EQUAL);
				pch += 2;
			}
			else
			{
				addTk(ASSIGN);
				pch++;
			}
			break;
		case '\'':
			if (pch[1] != '\0' && pch[2] == '\'')
			{
				tk = addTk(CHAR);
				tk->c = pch[1];
				pch += 3;
			}
			else
			{
				err("char gresit");
				pch++;
			}
			break;
		case '"':
			pch++;
			start = pch;
			while (*pch != '"' && *pch != '\0')
			{
				pch++;
			}
			if (*pch == '"')
			{
				tk = addTk(STRING);
				tk->text = extract(start, pch);
				pch++;
			}
			else
			{
				err("string gresit");
			}
			break;
		default:
			constanta_double = 0;
			if (isdigit(*pch))
			{
				int numar_invalid = 0;
				for (start = pch++; isdigit(*pch); pch++)
				{
				}
				if (*pch == '.')
				{
					constanta_double = 1;
					pch++;
					if (isdigit(*pch) == 0) // daca nu e cifra dupa . avem un numar invalid
					{
						err("numar invalid double cu .");
						numar_invalid = 1;
					}
					while (isdigit(*pch))
					{
						pch++;
					}
				}
				if (*pch == 'E' || *pch == 'e')
				{
					constanta_double = 1;
					pch++;
					if (*pch == '+' || *pch == '-')
					{
						pch++;
					}
					if (isdigit(*pch) == 0) // daca nu e cifra dupa . avem un numar invalid
					{
						err("numar invalid double cu E/e");
						numar_invalid = 1;
					}
					while (isdigit(*pch))
					{
						pch++;
					}
				}
				if (isalpha(*pch))
				{
					numar_invalid = 1;
				}
				if (numar_invalid == 1)
				{
					err("numar invalid");
				}
				char *number = extract(start, pch);
				if (constanta_double == 1)
				{
					tk = addTk(DOUBLE);
					tk->d = atof(number);
				}
				else
				{
					tk = addTk(INT);
					tk->i = atoi(number);
				}
			}
			else if (isalpha(*pch) || *pch == '_')
			{
				for (start = pch++; isalnum(*pch) || *pch == '_'; pch++)
				{
				}
				char *text = extract(start, pch);
				if (strcmp(text, "char") == 0)
					addTk(TYPE_CHAR);
				else if (strcmp(text, "double") == 0)
					addTk(TYPE_DOUBLE);
				else if (strcmp(text, "else") == 0)
					addTk(ELSE);
				else if (strcmp(text, "if") == 0)
					addTk(IF);
				else if (strcmp(text, "int") == 0)
					addTk(TYPE_INT);
				else if (strcmp(text, "return") == 0)
					addTk(RETURN);
				else if (strcmp(text, "struct") == 0)
					addTk(STRUCT);
				else if (strcmp(text, "void") == 0)
					addTk(VOID);
				else if (strcmp(text, "while") == 0)
					addTk(WHILE);
				else
				{
					tk = addTk(ID);
					tk->text = text;
				}
			}
			else
			{
				err("invalid char: %c (%d) %d", *pch, *pch, line);
			}
		}
	}
}

void showTokens(const Token *tokens)
{
	FILE *f = fopen("token_analysis.txt", "w");
	for (const Token *tk = tokens; tk; tk = tk->next)
	{
		fprintf(f, "%d\t", tk->line);
		switch (tk->code)
		{
		case TYPE_INT:
			fprintf(f, "TYPE_INT\n");
			break;
		case TYPE_CHAR:
			fprintf(f, "TYPE_CHAR\n");
			break;
		case TYPE_DOUBLE:
			fprintf(f, "TYPE_DOUBLE\n");
			break;
		case ELSE:
			fprintf(f, "ELSE\n");
			break;
		case IF:
			fprintf(f, "IF\n");
			break;
		case RETURN:
			fprintf(f, "RETURN\n");
			break;
		case STRUCT:
			fprintf(f, "STRUCT\n");
			break;
		case VOID:
			fprintf(f, "VOID\n");
			break;
		case WHILE:
			fprintf(f, "WHILE\n");
			break;
		case ID:
			fprintf(f, "ID:%s\n", tk->text);
			break;
		case INT:
			fprintf(f, "INT:%d\n", tk->i);
			break;
		case DOUBLE:
			fprintf(f, "DOUBLE:%lf\n", tk->d);
			break;
		case CHAR:
			fprintf(f, "CHAR:%c\n", tk->c);
			break;
		case STRING:
			fprintf(f, "STRING:%s\n", tk->text ? tk->text : "\"\"");
			break;
		case COMMA:
			fprintf(f, "COMMA\n");
			break;
		case SEMICOLON:
			fprintf(f, "SEMICOLON\n");
			break;
		case LPAR:
			fprintf(f, "LPAR\n");
			break;
		case RPAR:
			fprintf(f, "RPAR\n");
			break;
		case LBRACKET:
			fprintf(f, "LBRACKET\n");
			break;
		case RBRACKET:
			fprintf(f, "RBRACKET\n");
			break;
		case LACC:
			fprintf(f, "LACC\n");
			break;
		case RACC:
			fprintf(f, "RACC\n");
			break;
		case END:
			fprintf(f, "END\n");
			break;
		case ADD:
			fprintf(f, "ADD\n");
			break;
		case SUB:
			fprintf(f, "SUB\n");
			break;
		case MUL:
			fprintf(f, "MUL\n");
			break;
		case DIV:
			fprintf(f, "DIV\n");
			break;
		case DOT:
			fprintf(f, "DOT\n");
			break;
		case AND:
			fprintf(f, "AND\n");
			break;
		case OR:
			fprintf(f, "OR\n");
			break;
		case NOT:
			fprintf(f, "NOT\n");
			break;
		case ASSIGN:
			fprintf(f, "ASSIGN\n");
			break;
		case EQUAL:
			fprintf(f, "EQUAL\n");
			break;
		case NOTEQ:
			fprintf(f, "NOTEQ\n");
			break;
		case LESS:
			fprintf(f, "LESS\n");
			break;
		case LESSEQ:
			fprintf(f, "LESSEQ\n");
			break;
		case GREATER:
			fprintf(f, "GREATER\n");
			break;
		case GREATEREQ:
			fprintf(f, "GREATEREQ\n");
			break;
		default:
			fprintf(f, "%d\n", tk->code);
		}
	}
	fclose(f);
}

void freeTokens(Token *tokens)
{
	Token *current = tokens;
	while (current != NULL)
	{
		Token *next = current->next;
		if (current->code == ID || current->code == STRING)
		{
			free(current->text);
		}
		free(current);
		current = next;
	}
}