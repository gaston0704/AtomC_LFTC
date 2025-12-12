#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdbool.h>
#include <string.h>

#include "parser.h"
#include "ad.h"
#include "utils.h"
#include "gc.h"
#include "vm.h"

Token *iTk;
Token *consumedTk;

Symbol *owner = NULL;

void tkerr(const char *fmt, ...)
{
	fprintf(stderr, "error in line %d: ", iTk->line);
	va_list va;
	va_start(va, fmt);
	vfprintf(stderr, fmt, va);
	va_end(va);
	fprintf(stderr, "\n");
	exit(EXIT_FAILURE);
}

char *tkCodeName(int code)
{
	switch (code)
	{
	case ID:
		return "ID";
	case TYPE_CHAR:
		return "TYPE_CHAR";
	case TYPE_DOUBLE:
		return "TYPE_DOUBLE";
	case ELSE:
		return "ELSE";
	case IF:
		return "IF";
	case TYPE_INT:
		return "TYPE_INT";
	case RETURN:
		return "RETURN";
	case STRUCT:
		return "STRUCT";
	case VOID:
		return "VOID";
	case WHILE:
		return "WHILE";
	case INT:
		return "INT";
	case DOUBLE:
		return "DOUBLE";
	case CHAR:
		return "CHAR";
	case STRING:
		return "STRING";
	case COMMA:
		return "COMMA";
	case SEMICOLON:
		return "SEMICOLON";
	case LPAR:
		return "LPAR";
	case RPAR:
		return "RPAR";
	case LBRACKET:
		return "LBRACKET";
	case RBRACKET:
		return "RBRACKET";
	case LACC:
		return "LACC";
	case RACC:
		return "RACC";
	case END:
		return "END";
	case ADD:
		return "ADD";
	case SUB:
		return "SUB";
	case MUL:
		return "MUL";
	case DIV:
		return "DIV";
	case DOT:
		return "DOT";
	case AND:
		return "AND";
	case OR:
		return "OR";
	case NOT:
		return "NOT";
	case ASSIGN:
		return "ASSIGN";
	case EQUAL:
		return "EQUAL";
	case NOTEQ:
		return "NOTEQ";
	case LESS:
		return "LESS";
	case LESSEQ:
		return "LESSEQ";
	case GREATER:
		return "GREATER";
	case GREATEREQ:
		return "GREATEREQ";
	default:
		return "UNKNOWN";
	}
}

bool consume(int code)
{
	// printf("consume(%s)", tkCodeName(code));
	if (iTk->code == code)
	{
		consumedTk = iTk;
		iTk = iTk->next;
		// printf(" => consumed\n");
		return true;
	}
	// printf(" => found %s\n", tkCodeName(iTk->code));
	return false;
}

// typeBase: TYPE_INT | TYPE_DOUBLE | TYPE_CHAR | STRUCT ID
bool typeBase(Type *t)
{
	t->n = -1;
	t->s = NULL;
	if (consume(TYPE_INT))
	{
		t->tb = TB_INT;
		return true;
	}
	if (consume(TYPE_DOUBLE))
	{
		t->tb = TB_DOUBLE;
		return true;
	}
	if (consume(TYPE_CHAR))
	{
		t->tb = TB_CHAR;
		return true;
	}
	if (consume(STRUCT))
	{
		if (consume(ID))
		{
			Token *tkName = consumedTk;
			t->tb = TB_STRUCT;
			t->s = findSymbol(tkName->text);
			if (!t->s || t->s->kind != SK_STRUCT)
			{
				tkerr("structura nedefinita: %s", tkName->text);
			}
			return true;
		}
		else
		{
			tkerr("lipseste numele structurii dupa struct");
		}
	}
	return false;
}

// arrayDecl: LBRACKET INT? RBRACKET
bool arrayDecl(Type *t)
{
	if (consume(LBRACKET))
	{
		if (consume(INT))
		{
			Token *tkSize = consumedTk;
			if (tkSize->i < 0)
				tkerr("dimensiunea vectorului nu poate fi negativa: %d", tkSize->i);
			t->n = tkSize->i;
		}
		else
		{
			t->n = 0;
		}
		if (consume(RBRACKET))
		{
			return true;
		}
		else
		{
			tkerr("lipseste ] dupa [ sau dimensiune");
		}
	}
	return false;
}

// varDef: typeBase ID arrayDecl? SEMICOLON
bool varDef()
{
	Token *start_tk_varDef = iTk;
	Type t;
	if (typeBase(&t))
	{
		if (consume(ID))
		{
			Token *tkName = consumedTk;
			bool isArray = arrayDecl(&t);

			Symbol *var = findSymbolInDomain(symTable, tkName->text);
			if (var)
			{
				tkerr("symbol redefinition: %s", tkName->text);
			}

			var = newSymbol(tkName->text, SK_VAR);
			var->type = t;
			var->owner = owner;

			addSymbolToDomain(symTable, var);

			if (owner)
			{
				switch (owner->kind)
				{
				case SK_FN:
					var->varIdx = symbolsLen(owner->fn.locals);
					addSymbolToList(&owner->fn.locals, dupSymbol(var));
					break;
				case SK_STRUCT:
					var->varIdx = symbolsLen(owner->structMembers);
					addSymbolToList(&owner->structMembers, dupSymbol(var));
					break;
				default:
					break;
				}
			}
			else
			{
				if (isArray && t.n == 0 && t.tb != TB_VOID)
				{
					tkerr("global array without specified size is not allowed in AtomC: %s", tkName->text);
				}
				var->varMem = safeAlloc(typeSize(&t));
			}

			if (consume(SEMICOLON))
			{
				return true;
			}
			else
			{
				tkerr("lipseste ; la finalul declaratiei de variabila %s", tkName->text);
			}
		}
		else
		{
			iTk = start_tk_varDef;
		}
	}
	return false;
}

// fnParam: typeBase ID arrayDecl?
bool fnParam()
{
	Token *start_tk_fnParam = iTk;
	Type t;
	if (typeBase(&t))
	{
		if (consume(ID))
		{
			Token *tkName = consumedTk;
			bool isArray = arrayDecl(&t);
			if (isArray)
			{
				t.n = 0;
			}

			if (!owner || owner->kind != SK_FN)
			{
				tkerr("Internal error: fnParam called outside function context (%s)", tkName->text);
			}

			Symbol *param = findSymbolInDomain(symTable, tkName->text);
			if (param)
			{
				tkerr("symbol redefinition (parameter): %s", tkName->text);
			}

			param = newSymbol(tkName->text, SK_PARAM);
			param->type = t;
			param->owner = owner;
			param->paramIdx = symbolsLen(owner->fn.params);

			addSymbolToDomain(symTable, param);
			addSymbolToList(&owner->fn.params, dupSymbol(param));

			return true;
		}
		else
		{
			iTk = start_tk_fnParam;
		}
	}
	return false;
}

// stm: stmCompound | IF LPAR expr RPAR stm ( ELSE stm )? | WHILE LPAR expr RPAR stm | RETURN expr? SEMICOLON | expr? SEMICOLON
bool stm()
{
	Token *start_tk_stm = iTk;
	Instr *startInstr_stm = NULL;
	if (owner && owner->kind == SK_FN)
	{
		startInstr_stm = lastInstr(owner->fn.instr);
	}

	if (stmCompound(true))
		return true;

	if (consume(IF))
	{
		Ret rCond;
		if (!consume(LPAR))
			tkerr("lipseste ( dupa if");
		if (!expr(&rCond))
			tkerr("conditie invalida pentru if");
		if (!canBeScalar(&rCond))
			tkerr("the if condition must be a scalar value");

		Instr *ifJF = NULL;
		if (owner && owner->kind == SK_FN)
		{
			addRVal(&owner->fn.instr, rCond.lval, &rCond.type);
			Type intType = {TB_INT, NULL, -1};
			insertConvIfNeeded(lastInstr(owner->fn.instr), &rCond.type, &intType);
			ifJF = addInstr(&owner->fn.instr, OP_JF);
		}

		if (!consume(RPAR))
			tkerr("lipseste ) dupa conditia if");
		if (!stm())
			tkerr("lipseste instructiune pentru if");

		if (consume(ELSE))
		{
			Instr *ifJMP = NULL;
			if (owner && owner->kind == SK_FN)
			{
				ifJMP = addInstr(&owner->fn.instr, OP_JMP);
				if (ifJF)
					ifJF->arg.instr = addInstr(&owner->fn.instr, OP_NOP);
			}
			if (!stm())
				tkerr("lipseste instructiune pentru else");
			if (owner && owner->kind == SK_FN)
			{
				if (ifJMP)
					ifJMP->arg.instr = addInstr(&owner->fn.instr, OP_NOP);
			}
		}
		else
		{
			if (owner && owner->kind == SK_FN)
			{
				if (ifJF)
					ifJF->arg.instr = addInstr(&owner->fn.instr, OP_NOP);
			}
		}
		return true;
	}
	if (consume(WHILE))
	{
		Ret rCond;
		Instr *beforeWhileCond_instr = NULL;
		Instr *whileJF_instr = NULL;

		if (owner && owner->kind == SK_FN)
		{
			beforeWhileCond_instr = lastInstr(owner->fn.instr);

			if (!beforeWhileCond_instr)
			{
				addInstr(&owner->fn.instr, OP_NOP);
				beforeWhileCond_instr = lastInstr(owner->fn.instr);
			}
		}

		if (!consume(LPAR))
			tkerr("lipseste ( dupa while");
		if (!expr(&rCond))
			tkerr("conditie invalida pentru while");
		if (!canBeScalar(&rCond))
			tkerr("the while condition must be a scalar value");

		if (owner && owner->kind == SK_FN)
		{
			addRVal(&owner->fn.instr, rCond.lval, &rCond.type);
			Type intType = {TB_INT, NULL, -1};
			insertConvIfNeeded(lastInstr(owner->fn.instr), &rCond.type, &intType);
			whileJF_instr = addInstr(&owner->fn.instr, OP_JF);
		}

		if (!consume(RPAR))
			tkerr("lipseste ) dupa conditia while");
		if (!stm())
			tkerr("lipseste instructiune pentru while");

		if (owner && owner->kind == SK_FN)
		{
			addInstr(&owner->fn.instr, OP_JMP)->arg.instr = beforeWhileCond_instr ? (beforeWhileCond_instr->next ? beforeWhileCond_instr->next : owner->fn.instr) : owner->fn.instr;
			if (whileJF_instr)
				whileJF_instr->arg.instr = addInstr(&owner->fn.instr, OP_NOP);
		}
		return true;
	}
	if (consume(RETURN))
	{
		Ret rExpr;
		bool hasExpr = false;
		if (iTk->code != SEMICOLON)
		{
			hasExpr = expr(&rExpr);
			if (!hasExpr && iTk->code != SEMICOLON)
			{
				tkerr("expresie invalida dupa return");
			}
		}

		if (hasExpr)
		{
			if (!owner || owner->kind != SK_FN)
				tkerr("return must be inside a function");
			if (owner->type.tb == TB_VOID)
				tkerr("a void function cannot return a value");
			if (!convTo(&rExpr.type, &owner->type))
				tkerr("cannot convert the return expression type to the function return type");

			if (owner && owner->kind == SK_FN)
			{
				addRVal(&owner->fn.instr, rExpr.lval, &rExpr.type);
				insertConvIfNeeded(lastInstr(owner->fn.instr), &rExpr.type, &owner->type);
				addInstrWithInt(&owner->fn.instr, OP_RET, symbolsLen(owner->fn.params));
			}
		}
		else
		{
			if (!owner || owner->kind != SK_FN)
				tkerr("return must be inside a function");
			if (owner->type.tb != TB_VOID)
				tkerr("a non-void function must return a value");

			if (owner && owner->kind == SK_FN)
			{
				addInstrWithInt(&owner->fn.instr, OP_RET_VOID, symbolsLen(owner->fn.params));
			}
		}
		if (!consume(SEMICOLON))
			tkerr("lipseste ; dupa return");
		return true;
	}

	iTk = start_tk_stm;
	if (owner && owner->kind == SK_FN)
	{
		if (startInstr_stm)
			delInstrAfter(startInstr_stm);
		else
		{
			if (owner->fn.instr)
			{
				freeInstrList(owner->fn.instr);
				owner->fn.instr = NULL;
			}
		}
	}

	Ret rExpr_stmt;
	bool hasExpr_stmt = expr(&rExpr_stmt);
	if (consume(SEMICOLON))
	{
		if (hasExpr_stmt && owner && owner->kind == SK_FN)
		{
			if (rExpr_stmt.type.tb != TB_VOID)
			{
				addInstr(&owner->fn.instr, OP_DROP);
			}
		}
		return true;
	}
	else
	{
		if (hasExpr_stmt)
		{
			tkerr("lipseste ; dupa expresie");
		}
		iTk = start_tk_stm;
		if (owner && owner->kind == SK_FN)
		{
			if (startInstr_stm)
				delInstrAfter(startInstr_stm);
			else
			{
				if (owner->fn.instr)
				{
					freeInstrList(owner->fn.instr);
					owner->fn.instr = NULL;
				}
			}
		}
		return false;
	}
}

// stmCompound: LACC ( varDef | stm )* RACC
bool stmCompound(bool newDomain)
{
	if (consume(LACC))
	{
		if (newDomain)
		{
			pushDomain();
		}
		while (varDef() || stm())
		{
		}
		if (consume(RACC))
		{
			if (newDomain)
			{
				dropDomain();
			}
			return true;
		}
		else
		{
			tkerr("lipseste } la sfarsitul blocului");
		}
	}
	return false;
}

// fnDef: ( typeBase | VOID ) ID LPAR ( fnParam ( COMMA fnParam )* )? RPAR stmCompound
bool fnDef()
{
	Token *start_tk_fnDef = iTk;
	Type t;
	Symbol *fn = NULL;
	Token *tkName = NULL;

	// bool is_void_fn = false;
	if (typeBase(&t))
	{
		// typeBase a reusit
	}
	else if (consume(VOID))
	{
		t.tb = TB_VOID;
		t.s = NULL;
		t.n = -1;
		// is_void_fn = true;
	}
	else
	{
		return false;
	}

	if (consume(ID))
	{
		tkName = consumedTk;
		if (consume(LPAR))
		{
			Symbol *existingSymbol = findSymbolInDomain(symTable, tkName->text);
			if (existingSymbol)
			{
				tkerr("symbol redefinition: %s", tkName->text);
			}
			fn = newSymbol(tkName->text, SK_FN);
			fn->type = t;
			fn->owner = NULL;
			fn->fn.params = NULL;
			fn->fn.locals = NULL;
			fn->fn.instr = NULL;
			addSymbolToDomain(symTable, fn);

			Symbol *oldOwner = owner;
			owner = fn;
			pushDomain();

			if (owner && owner->kind == SK_FN)
			{
				addInstr(&owner->fn.instr, OP_ENTER);
			}

			if (fnParam())
			{
				while (consume(COMMA))
				{
					if (!fnParam())
					{
						tkerr("parametru invalid sau lipsa dupa , in functia %s", tkName->text);
					}
				}
			}
			if (!consume(RPAR))
			{
				tkerr("lipseste ) dupa lista de parametri in functia %s", tkName->text);
			}
			if (!stmCompound(false))
			{
				tkerr("corp de functie invalid sau lipsa pentru %s", tkName->text);
			}

			if (owner && owner->kind == SK_FN)
			{
				if (owner->fn.instr && owner->fn.instr->op == OP_ENTER)
				{
					owner->fn.instr->arg.i = symbolsLen(owner->fn.locals);
				}
				if (owner->type.tb == TB_VOID)
				{
					Instr *last = lastInstr(owner->fn.instr);
					if (!last || (last->op != OP_RET_VOID && last->op != OP_RET))
					{
						addInstrWithInt(&owner->fn.instr, OP_RET_VOID, symbolsLen(owner->fn.params));
					}
				}
			}
			dropDomain();
			owner = oldOwner;
			return true;
		}
		else
		{
			iTk = start_tk_fnDef;
			return false;
		}
	}
	else
	{
		if (start_tk_fnDef != iTk)
		{
			iTk = start_tk_fnDef;
		}
		return false;
	}
}

// structDef: STRUCT ID LACC varDef* RACC SEMICOLON
bool structDef()
{
	Token *start_tk_structDef = iTk;
	Symbol *s = NULL;

	if (consume(STRUCT))
	{
		if (consume(ID))
		{
			Token *tkName = consumedTk;
			if (consume(LACC))
			{
				Symbol *existingSymbol = findSymbolInDomain(symTable, tkName->text);
				if (existingSymbol)
				{
					tkerr("symbol redefinition: %s", tkName->text);
				}
				s = newSymbol(tkName->text, SK_STRUCT);
				s->type.tb = TB_STRUCT;
				s->type.s = s;
				s->type.n = -1;
				s->owner = NULL;
				s->structMembers = NULL;
				addSymbolToDomain(symTable, s);

				Symbol *oldOwner = owner;
				owner = s;
				pushDomain();
				while (varDef())
				{
					;
				}
				dropDomain();
				owner = oldOwner;

				if (!consume(RACC))
				{
					tkerr("lipseste } dupa definitia membrilor structurii %s", tkName->text);
				}
				if (!consume(SEMICOLON))
				{
					tkerr("lipseste ; dupa definitia structurii %s", tkName->text);
				}
				return true;
			}
			else
			{
				iTk = start_tk_structDef;
				return false;
			}
		}
		else
		{
			tkerr("lipseste numele structurii dupa struct");
		}
	}
	return false;
}

// expr: exprAssign
bool expr(Ret *r)
{
	return exprAssign(r);
}

// exprAssign: exprUnary ASSIGN exprAssign | exprOr
bool exprAssign(Ret *r)
{
	Token *start_tk_assign = iTk;
	Instr *startInstr_assign = NULL;
	if (owner && owner->kind == SK_FN)
	{
		startInstr_assign = lastInstr(owner->fn.instr);
	}
	Ret rDst;

	if (exprUnary(&rDst))
	{
		if (consume(ASSIGN))
		{
			if (exprAssign(r))
			{
				if (!rDst.lval)
					tkerr("the assign destination must be a left-value");
				if (rDst.ct)
					tkerr("the assign destination cannot be constant");
				if (!convTo(&r->type, &rDst.type))
					tkerr("the assign source cannot be converted to destination");

				if (owner && owner->kind == SK_FN)
				{
					addRVal(&owner->fn.instr, r->lval, &r->type);
					insertConvIfNeeded(lastInstr(owner->fn.instr), &r->type, &rDst.type);
					switch (rDst.type.tb)
					{
					case TB_INT:
						addInstr(&owner->fn.instr, OP_STORE_I);
						break;
					case TB_DOUBLE:
						addInstr(&owner->fn.instr, OP_STORE_F);
						break;
					case TB_CHAR:
						addInstr(&owner->fn.instr, OP_STORE_I);
						break;
					default:
						tkerr("assignment to this type is not supported by simple STORE operations");
						break;
					}
				}
				r->type = rDst.type;
				r->lval = false;
				r->ct = false;
				return true;
			}
			else
			{
				tkerr("expresie invalida dupa =");
			}
		}
		iTk = start_tk_assign;
		if (owner && owner->kind == SK_FN)
		{
			if (startInstr_assign)
				delInstrAfter(startInstr_assign);
			else
			{
				if (owner->fn.instr)
				{
					freeInstrList(owner->fn.instr);
					owner->fn.instr = NULL;
				}
			}
		}
		return exprOr(r);
	}
	return exprOr(r);
}

// exprOr: exprAnd exprOrPrim
bool exprOr(Ret *r)
{
	if (exprAnd(r))
	{
		return exprOrPrim(r);
	}
	return false;
}

// exprOrPrim: OR exprAnd exprOrPrim | ε
bool exprOrPrim(Ret *r)
{
	if (consume(OR))
	{
		Ret right;
		if (!exprAnd(&right))
		{
			tkerr("expresie lipsa dupa ||");
		}
		if (!canBeScalar(r))
			tkerr("left operand of || must be scalar");
		if (!canBeScalar(&right))
			tkerr("right operand of || must be scalar");
		*r = (Ret){{TB_INT, NULL, -1}, false, true};
		return exprOrPrim(r);
	}
	return true;
}

bool exprAnd(Ret *r)
{
	if (exprEq(r))
	{
		return exprAndPrim(r);
	}
	return false;
}

bool exprAndPrim(Ret *r)
{
	if (consume(AND))
	{
		Ret right;
		if (!exprEq(&right))
		{
			tkerr("expresie lipsa dupa &&");
		}
		if (!canBeScalar(r))
			tkerr("left operand of && must be scalar");
		if (!canBeScalar(&right))
			tkerr("right operand of && must be scalar");
		*r = (Ret){{TB_INT, NULL, -1}, false, true};
		return exprAndPrim(r);
	}
	return true;
}

// exprEq: exprRel exprEqPrim
bool exprEq(Ret *r)
{
	if (exprRel(r))
	{
		return exprEqPrim(r);
	}
	return false;
}

// exprEqPrim: (EQUAL | NOTEQ) exprRel exprEqPrim | ε
bool exprEqPrim(Ret *r)
{
	Token *op = iTk;
	Instr *lastLeftInstr_val = NULL;
	if (owner && owner->kind == SK_FN)
		lastLeftInstr_val = lastInstr(owner->fn.instr);

	if (consume(EQUAL) || consume(NOTEQ))
	{
		if (owner && owner->kind == SK_FN)
		{
			addRVal(&owner->fn.instr, r->lval, &r->type);
		}
		if (owner && owner->kind == SK_FN)
			lastLeftInstr_val = lastInstr(owner->fn.instr);

		Ret right;
		if (!exprRel(&right))
		{
			tkerr("expresie invalida dupa == sau !=");
		}
		Type tDst;
		if (!arithTypeTo(&r->type, &right.type, &tDst))
		{
			tkerr("invalid operand types for %s", op->code == EQUAL ? "==" : "!=");
		}

		if (owner && owner->kind == SK_FN)
		{
			addRVal(&owner->fn.instr, right.lval, &right.type);

			if (lastLeftInstr_val)
				insertConvIfNeeded(lastLeftInstr_val, &r->type, &tDst);
			insertConvIfNeeded(lastInstr(owner->fn.instr), &right.type, &tDst);
		}
		*r = (Ret){{TB_INT, NULL, -1}, false, true};
		return exprEqPrim(r);
	}
	return true;
}

bool exprRel(Ret *r)
{
	if (exprAdd(r))
	{ // Genereaza cod pentru LHS
		return exprRelPrim(r);
	}
	return false;
}

bool exprRelPrim(Ret *r)
{
	Token *op = iTk;
	Instr *instr_after_lhs_val = NULL;

	if (consume(LESS) || consume(LESSEQ) || consume(GREATER) || consume(GREATEREQ))
	{
		if (owner && owner->kind == SK_FN)
		{
			addRVal(&owner->fn.instr, r->lval, &r->type);
			instr_after_lhs_val = lastInstr(owner->fn.instr);
		}

		Ret right;
		if (!exprAdd(&right))
		{
			tkerr("expresie invalida dupa operator relational");
		}
		Type tDst;
		if (!arithTypeTo(&r->type, &right.type, &tDst))
		{
			tkerr("invalid operand types for relational operator %s", tkCodeName(op->code));
		}

		if (owner && owner->kind == SK_FN)
		{
			addRVal(&owner->fn.instr, right.lval, &right.type);

			if (instr_after_lhs_val)
				insertConvIfNeeded(instr_after_lhs_val, &r->type, &tDst);
			insertConvIfNeeded(lastInstr(owner->fn.instr), &right.type, &tDst);

			switch (op->code)
			{
			case LESS:
				if (tDst.tb == TB_INT)
					addInstr(&owner->fn.instr, OP_LESS_I);
				else if (tDst.tb == TB_DOUBLE)
					addInstr(&owner->fn.instr, OP_LESS_F);
				break;
			default:
				break;
			}
		}
		*r = (Ret){{TB_INT, NULL, -1}, false, true};
		return exprRelPrim(r);
	}
	return true;
}

// exprAdd, exprAddPrim
bool exprAdd(Ret *r)
{
	if (exprMul(r))
	{
		return exprAddPrim(r);
	}
	return false;
}

bool exprAddPrim(Ret *r)
{
	Token *op = iTk;
	Instr *instr_after_lhs_val = NULL;

	if (consume(ADD) || consume(SUB))
	{
		if (owner && owner->kind == SK_FN)
		{
			addRVal(&owner->fn.instr, r->lval, &r->type);
			instr_after_lhs_val = lastInstr(owner->fn.instr);
		}
		Ret right;
		if (!exprMul(&right))
		{
			tkerr("expresie invalida dupa + sau - (%s)", tkCodeName(op->code));
		}
		Type tDst;
		if (!arithTypeTo(&r->type, &right.type, &tDst))
		{
			tkerr("invalid operand types for %s", op->code == ADD ? "+" : "-");
		}

		if (owner && owner->kind == SK_FN)
		{
			addRVal(&owner->fn.instr, right.lval, &right.type);
			if (instr_after_lhs_val)
				insertConvIfNeeded(instr_after_lhs_val, &r->type, &tDst);
			insertConvIfNeeded(lastInstr(owner->fn.instr), &right.type, &tDst);

			switch (op->code)
			{
			case ADD:
				if (tDst.tb == TB_INT)
					addInstr(&owner->fn.instr, OP_ADD_I);
				else if (tDst.tb == TB_DOUBLE)
					addInstr(&owner->fn.instr, OP_ADD_F);
				break;
			case SUB:
				if (tDst.tb == TB_INT)
					addInstr(&owner->fn.instr, OP_SUB_I);
				else if (tDst.tb == TB_DOUBLE)
					addInstr(&owner->fn.instr, OP_SUB_F);
				break;
			default:
				break;
			}
		}
		*r = (Ret){tDst, false, true};
		return exprAddPrim(r);
	}
	return true;
}

// exprMul, exprMulPrim
bool exprMul(Ret *r)
{
	if (exprCast(r))
	{
		return exprMulPrim(r);
	}
	return false;
}

bool exprMulPrim(Ret *r)
{
	Token *op = iTk;
	Instr *instr_after_lhs_val = NULL;

	if (consume(MUL) || consume(DIV))
	{
		if (owner && owner->kind == SK_FN)
		{
			addRVal(&owner->fn.instr, r->lval, &r->type);
			instr_after_lhs_val = lastInstr(owner->fn.instr);
		}
		Ret right;
		if (!exprCast(&right))
		{
			tkerr("expresie invalida dupa * sau /");
		}
		Type tDst;
		if (!arithTypeTo(&r->type, &right.type, &tDst))
		{
			tkerr("invalid operand types for %s", op->code == MUL ? "*" : "/");
		}

		if (owner && owner->kind == SK_FN)
		{
			addRVal(&owner->fn.instr, right.lval, &right.type);
			if (instr_after_lhs_val)
				insertConvIfNeeded(instr_after_lhs_val, &r->type, &tDst);
			insertConvIfNeeded(lastInstr(owner->fn.instr), &right.type, &tDst);

			switch (op->code)
			{
			case MUL:
				if (tDst.tb == TB_INT)
					addInstr(&owner->fn.instr, OP_MUL_I);
				else if (tDst.tb == TB_DOUBLE)
					addInstr(&owner->fn.instr, OP_MUL_F);
				break;
			case DIV:
				if (tDst.tb == TB_INT)
					addInstr(&owner->fn.instr, OP_DIV_I);
				else if (tDst.tb == TB_DOUBLE)
					addInstr(&owner->fn.instr, OP_DIV_F);
				break;
			default:
				break;
			}
		}
		*r = (Ret){tDst, false, true};
		return exprMulPrim(r);
	}
	return true;
}

// exprCast: LPAR typeBase arrayDecl? RPAR exprCast | exprUnary
bool exprCast(Ret *r)
{
	Token *start_tk_cast = iTk;
	Instr *startInstr_cast = NULL;
	if (owner && owner->kind == SK_FN)
	{
		startInstr_cast = lastInstr(owner->fn.instr);
	}

	if (consume(LPAR))
	{
		Type t_cast_target;
		Ret op_to_cast;
		if (typeBase(&t_cast_target))
		{
			arrayDecl(&t_cast_target);
			if (consume(RPAR))
			{
				if (exprCast(&op_to_cast))
				{
					if (t_cast_target.tb == TB_STRUCT)
						tkerr("cannot convert to a struct type with explicit cast");
					if (op_to_cast.type.tb == TB_STRUCT)
						tkerr("cannot convert a struct with explicit cast");
					if (op_to_cast.type.n >= 0 && t_cast_target.n < 0)
						tkerr("an array can be converted only to another array (pointer) type with explicit cast");
					if (op_to_cast.type.n < 0 && t_cast_target.n >= 0)
						tkerr("a scalar can be converted only to another scalar type with explicit cast");

					if (owner && owner->kind == SK_FN)
					{
						addRVal(&owner->fn.instr, op_to_cast.lval, &op_to_cast.type);
						insertConvIfNeeded(lastInstr(owner->fn.instr), &op_to_cast.type, &t_cast_target);
					}
					*r = (Ret){t_cast_target, false, true};
					return true;
				}
				else
				{
					tkerr("invalid expression after (type)... cast");
				}
			}
			else
			{
				iTk = start_tk_cast;
				if (owner && owner->kind == SK_FN)
				{
					if (startInstr_cast)
						delInstrAfter(startInstr_cast);
					else
					{
						if (owner->fn.instr)
						{
							freeInstrList(owner->fn.instr);
							owner->fn.instr = NULL;
						}
					}
				}
			}
		}
		else
		{
			iTk = start_tk_cast;
		}
	}
	return exprUnary(r);
}

// exprUnary: (SUB | NOT) exprUnary | exprPostfix
bool exprUnary(Ret *r)
{
	Token *op_unary = iTk;
	if (consume(SUB) || consume(NOT))
	{
		if (exprUnary(r))
		{
			if (!canBeScalar(r))
				tkerr("unary - or ! must have a scalar operand");

			if (owner && owner->kind == SK_FN)
			{
				addRVal(&owner->fn.instr, r->lval, &r->type);
				if (op_unary->code == SUB)
				{
					if (r->type.tb == TB_INT || r->type.tb == TB_CHAR)
					{
						Instr *last_val_instr = lastInstr(owner->fn.instr);
						addInstrWithInt(&owner->fn.instr, OP_PUSH_I, -1);
						insertConvIfNeeded(last_val_instr, &r->type, &((Type){TB_INT, NULL, -1}));
						addInstr(&owner->fn.instr, OP_MUL_I);
					}
					else if (r->type.tb == TB_DOUBLE)
					{
						Instr *last_val_instr = lastInstr(owner->fn.instr);
						addInstrWithDouble(&owner->fn.instr, OP_PUSH_F, -1.0);
						insertConvIfNeeded(last_val_instr, &r->type, &((Type){TB_DOUBLE, NULL, -1}));
						addInstr(&owner->fn.instr, OP_MUL_F);
					}
				}
				else if (op_unary->code == NOT)
				{
					Type intType = {TB_INT, NULL, -1};
					insertConvIfNeeded(lastInstr(owner->fn.instr), &r->type, &intType);
					addInstrWithInt(&owner->fn.instr, OP_PUSH_I, 0);
					addInstr(&owner->fn.instr, OP_LESS_I);
				}
			}
			r->lval = false;
			r->ct = true;
			if (op_unary->code == NOT)
			{
				r->type = (Type){TB_INT, NULL, -1};
			}
			return true;
		}
		else
		{
			tkerr("expresie invalida dupa operatorul unar - sau !");
		}
	}
	return exprPostfix(r);
}

// exprPostfix: exprPrimary exprPostfixPrim
bool exprPostfix(Ret *r)
{
	if (exprPrimary(r))
	{
		return exprPostfixPrim(r);
	}
	return false;
}

// exprPostfixPrim: LBRACKET expr RBRACKET exprPostfixPrim | DOT ID exprPostfixPrim | ε
bool exprPostfixPrim(Ret *r)
{
	if (consume(LBRACKET))
	{
		if (r->type.n < 0)
			tkerr("only an array can be indexed");
		Ret idx;
		if (!expr(&idx))
		{
			tkerr("lipseste expresie index in [...]");
		}
		if (!consume(RBRACKET))
		{
			tkerr("lipseste ] dupa expresia index");
		}
		Type tInt = {TB_INT, NULL, -1};
		if (!convTo(&idx.type, &tInt))
			tkerr("the index is not convertible to int");

		if (owner && owner->kind == SK_FN)
		{
			addRVal(&owner->fn.instr, idx.lval, &idx.type);
			insertConvIfNeeded(lastInstr(owner->fn.instr), &idx.type, &tInt);

			addInstrWithInt(&owner->fn.instr, OP_PUSH_I, typeBaseSize(&(r->type)));
			addInstr(&owner->fn.instr, OP_MUL_I);
			addInstr(&owner->fn.instr, OP_ADD_I);
		}

		r->type.n = -1;
		r->lval = true;
		r->ct = false;
		return exprPostfixPrim(r);
	}
	else if (consume(DOT))
	{
		Token *tkName;
		if (!consume(ID))
		{
			tkerr("lipseste ID membru dupa .");
		}
		tkName = consumedTk;

		if (r->type.tb != TB_STRUCT)
			tkerr("a field can only be selected from a struct");
		if (!r->type.s)
			tkerr("internal error: struct type has no symbol reference for dot operator");
		Symbol *sMember = findSymbolInList(r->type.s->structMembers, tkName->text);
		if (!sMember)
			tkerr("the structure %s does not have a field %s", r->type.s->name, tkName->text);

		if (owner && owner->kind == SK_FN)
		{
			int offset = 0;
			Symbol *m = r->type.s->structMembers;
			for (; m && m != sMember; m = m->next)
			{
				offset += typeSize(&m->type);
			}
			if (!m && sMember)
			{
				tkerr("internal error: member %s found in struct %s but not during offset calculation", sMember->name, r->type.s->name);
			}

			addInstrWithInt(&owner->fn.instr, OP_PUSH_I, offset);
			addInstr(&owner->fn.instr, OP_ADD_I);
		}
		r->type = sMember->type;
		r->lval = true;
		r->ct = false;
		return exprPostfixPrim(r);
	}
	return true;
}

// exprPrimary: ID ( LPAR ( expr ( COMMA expr )* )? RPAR )? | INT | DOUBLE | CHAR | STRING | LPAR expr RPAR
bool exprPrimary(Ret *r)
{
	Token *start_tk_primary = iTk;

	if (consume(ID))
	{
		Token *tkName = consumedTk;
		Symbol *s = findSymbol(tkName->text);
		if (!s)
			tkerr("undefined id: %s", tkName->text);

		if (consume(LPAR))
		{
			if (s->kind != SK_FN)
				tkerr("only a function can be called: %s", tkName->text);
			Symbol *param = s->fn.params;
			Ret rArg;
			if (iTk->code != RPAR)
			{
				for (;;)
				{
					if (!expr(&rArg))
						tkerr("invalid expression for argument in function call %s", tkName->text);
					if (!param)
						tkerr("too many arguments in function call %s", tkName->text);
					if (!convTo(&rArg.type, &param->type))
						tkerr("in call to %s, cannot convert argument type to parameter type", tkName->text);

					if (owner && owner->kind == SK_FN)
					{
						addRVal(&owner->fn.instr, rArg.lval, &rArg.type);
						insertConvIfNeeded(lastInstr(owner->fn.instr), &rArg.type, &param->type);
					}
					param = param->next;
					if (!consume(COMMA))
						break;
				}
			}
			if (param)
				tkerr("too few arguments in function call %s", tkName->text);
			if (!consume(RPAR))
				tkerr("lipseste ) dupa argumentele functiei %s", tkName->text);

			if (owner && owner->kind == SK_FN)
			{
				if (s->fn.extFnPtr)
				{
					addInstr(&owner->fn.instr, OP_CALL_EXT)->arg.extFnPtr = s->fn.extFnPtr;
				}
				else
				{
					addInstr(&owner->fn.instr, OP_CALL)->arg.instr = s->fn.instr;
				}
			}
			*r = (Ret){s->type, false, false};
			return true;
		}
		if (s->kind == SK_FN)
			tkerr("function %s cannot be used as a value without calling it", tkName->text);

		if (owner && owner->kind == SK_FN)
		{
			if (s->kind == SK_VAR)
			{
				if (s->owner == NULL)
				{
					addInstr(&owner->fn.instr, OP_ADDR)->arg.p = s->varMem;
				}
				else
				{
					int local_idx = s->varIdx + 1;
					switch (s->type.tb)
					{
					case TB_INT:
					case TB_DOUBLE:
					case TB_CHAR:
					case TB_STRUCT:
						addInstrWithInt(&owner->fn.instr, OP_FPADDR_I, local_idx);
						break;
					default:
						tkerr("Tip neasteptat pentru variabila locala la FPADDR: %d", s->type.tb);
						break;
					}
				}
			}
			else if (s->kind == SK_PARAM)
			{
				int param_fp_idx = s->paramIdx - symbolsLen(s->owner->fn.params) - 1;
				switch (s->type.tb)
				{
				case TB_INT:
				case TB_DOUBLE:
				case TB_CHAR:
				case TB_STRUCT:
					addInstrWithInt(&owner->fn.instr, OP_FPADDR_I, param_fp_idx);
					break;
				default:
					tkerr("Tip neasteptat pentru parametru la FPADDR: %d", s->type.tb);
					break;
				}
			}
		}
		*r = (Ret){s->type, true, false};
		return true;
	}

	if (consume(INT))
	{
		if (owner && owner->kind == SK_FN)
		{
			addInstrWithInt(&owner->fn.instr, OP_PUSH_I, consumedTk->i);
		}
		*r = (Ret){{TB_INT, NULL, -1}, false, true};
		return true;
	}
	if (consume(DOUBLE))
	{
		if (owner && owner->kind == SK_FN)
		{
			addInstrWithDouble(&owner->fn.instr, OP_PUSH_F, consumedTk->d);
		}
		*r = (Ret){{TB_DOUBLE, NULL, -1}, false, true};
		return true;
	}
	if (consume(CHAR))
	{
		if (owner && owner->kind == SK_FN)
		{
			addInstrWithInt(&owner->fn.instr, OP_PUSH_I, consumedTk->c);
		}
		*r = (Ret){{TB_CHAR, NULL, -1}, false, true};
		return true;
	}
	if (consume(STRING))
	{
		*r = (Ret){{TB_CHAR, NULL, 0}, false, true};
		return true;
	}

	if (consume(LPAR))
	{
		Token *peek = iTk;
		bool could_be_cast = (peek->code == TYPE_INT || peek->code == TYPE_DOUBLE ||
							  peek->code == TYPE_CHAR || peek->code == STRUCT);

		if (could_be_cast)
		{
			iTk = start_tk_primary;
			return false;
		}

		if (expr(r))
		{
			if (!consume(RPAR))
				tkerr("lipseste ) dupa expresie in paranteze");
			return true;
		}
		else
		{
			tkerr("expresie invalida dupa (");
		}
	}
	return false;
}

// unit: ( structDef | fnDef | varDef )* END
bool unit()
{
	// pushDomain();
	for (;;)
	{
		Token *currentPos = iTk;

		if (structDef())
			continue;
		if (fnDef())
			continue;
		if (varDef())
			continue;

		if (iTk->code == END)
			break;

		if (iTk == currentPos && iTk->code != END)
		{
			const char *errTokenText = iTk->text ? iTk->text : tkCodeName(iTk->code);
			tkerr("token neasteptat sau eroare de sintaxa langa '%s' (%s)", errTokenText, tkCodeName(iTk->code));
			break;
		}
	}

	if (!consume(END))
	{
		if (iTk->code != END)
		{
			tkerr("lipseste END la finalul programului sau eroare de sintaxa necapturata");
		}
	}

	// showDomain(symTable, "global from unit end");
	// dropDomain();
	return true;
}

void parse(Token *tokens)
{
	iTk = tokens;
	if (!unit())
	{
		fprintf(stderr, "Faza 2: Procesul de parsare si analiza domeniului a esuat\n");
		exit(EXIT_FAILURE);
	}
	else
	{
		// printf("Faza 2: Procesul de Parsare, Analiza Domeniului si de Tipuri Finalizata\n");
	}
}