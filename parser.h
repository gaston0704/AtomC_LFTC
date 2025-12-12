#pragma once

#include "lexer.h"
#include "at.h"

void parse(Token *tokens);

bool expr(Ret *r);
bool exprAssign(Ret *r);
bool exprOr(Ret *r);
bool exprAnd(Ret *r);
bool exprEq(Ret *r);
bool exprRel(Ret *r);
bool exprAdd(Ret *r);
bool exprMul(Ret *r);
bool exprCast(Ret *r);
bool exprUnary(Ret *r);
bool exprPostfix(Ret *r);
bool exprPrimary(Ret *r);

bool exprOrPrim(Ret *r);
bool exprAndPrim(Ret *r);
bool exprEqPrim(Ret *r);
bool exprRelPrim(Ret *r);
bool exprAddPrim(Ret *r);
bool exprMulPrim(Ret *r);
bool exprPostfixPrim(Ret *r);

bool typeBase(Type *t);
bool arrayDecl(Type *t);
bool varDef(void);
bool fnParam(void);
bool stm(void);
bool stmCompound(bool newDomain);
bool fnDef(void);
bool structDef(void);
bool unit(void);