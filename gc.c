#include "gc.h"

void insertConvIfNeeded(Instr *before, Type *srcType, Type *dstType)
{
	if (srcType->tb == dstType->tb && srcType->s == dstType->s && srcType->n == dstType->n)
		return;

	switch (srcType->tb)
	{
	case TB_INT:
		switch (dstType->tb)
		{
		case TB_DOUBLE:
			insertInstr(before, OP_CONV_I_F);
			break;
		case TB_INT:
		case TB_CHAR:
			break;
		default:
			break;
		}
		break;
	case TB_DOUBLE:
		switch (dstType->tb)
		{
		case TB_INT:
		case TB_CHAR:
			insertInstr(before, OP_CONV_F_I);
			break;
		case TB_DOUBLE:
			break;
		default:
			break;
		}
		break;
	case TB_CHAR:
		switch (dstType->tb)
		{
		case TB_INT:
			break;
		case TB_DOUBLE:
			insertInstr(before, OP_CONV_I_F);
			break;
		case TB_CHAR:
			break;
		default:
			break;
		}
		break;
	case TB_VOID:
	case TB_STRUCT:
	default:
		break;
	}
}

void addRVal(Instr **code, bool lval, Type *type)
{
	if (!lval)
		return;
	switch (type->tb)
	{
	case TB_INT:
		addInstr(code, OP_LOAD_I);
		break;
	case TB_DOUBLE:
		addInstr(code, OP_LOAD_F);
		break;
	case TB_CHAR:
		addInstr(code, OP_LOAD_I);
		break;
	case TB_VOID:
	case TB_STRUCT:
	default:
		break;
	}
}