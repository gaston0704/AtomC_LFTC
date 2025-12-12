#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"
#include "parser.h"
#include "ad.h"
#include "vm.h"
#include "utils.h"

int main(void)
{
    const char *input_filename = "testgc.c";

    char *inbuf = loadFile(input_filename);
    if (!inbuf)
    {
        fprintf(stderr, "Eroare: Nu s-a putut incarca fisierul %s\n", input_filename);
        return 1;
    }

    Token *tokens = tokenize(inbuf);

    Domain *globalDomain = pushDomain();
    vmInit();

    parse(tokens);

    Symbol *symMain = findSymbolInDomain(globalDomain, "main");
    if (!symMain)
    {
        err("Eroare: Functia 'main' lipseste din domeniul global!");
    }
    if (symMain->kind != SK_FN)
    {
        err("Eroare: 'main' nu este o functie!");
    }
    if (!symMain->fn.instr && !symMain->fn.extFnPtr)
    {
        err("Eroare: Functia 'main' nu are cod generat si nu este externa!");
    }

    Instr *entryCode = NULL;
    addInstr(&entryCode, OP_CALL)->arg.instr = symMain->fn.instr;
    addInstr(&entryCode, OP_HALT);

    run(entryCode);

    freeInstrList(entryCode);

    dropDomain();

    freeTokens(tokens);
    free(inbuf);

    return 0;
}