#ifndef LINE_PARSER_H
#define LINE_PARSER_H

#define MAX_ARGUMENTS 256

typedef struct cmdLine {
    char * const arguments[MAX_ARGUMENTS];
    int argCount;
    char const *inputRedirect;
    char const *outputRedirect;
    char blocking;
    int idx;
    struct cmdLine *next;
} cmdLine;

cmdLine *parseCmdLines(const char *strLine);
void freeCmdLines(cmdLine *pCmdLine);
int replaceCmdArg(cmdLine *pCmdLine, int num, const char *newString);

#endif