#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_TOKEN_LEN 100
#define MAX_SYMBOLS 100
#define MAX_SOURCE_SIZE 10000

typedef enum {
    TOKEN_INT,
    TOKEN_PRINT,
    TOKEN_IDENTIFIER,
    TOKEN_INTEGER,
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MULTIPLY,
    TOKEN_DIVIDE,
    TOKEN_ASSIGN,
    TOKEN_SEMICOLON,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_EOF,
    TOKEN_ERROR
} TokenType;

typedef struct {
    TokenType type;
    char value[MAX_TOKEN_LEN];
    int line;
} Token;

typedef struct {
    char name[MAX_TOKEN_LEN];
    int value;
    int isDeclared;
} Symbol;

Symbol symbolTable[MAX_SYMBOLS];
int symbolCount = 0;

char source[MAX_SOURCE_SIZE];
int sourcePos = 0;
int currentLine = 1;
Token currentToken;
int hasError = 0;

int lookupSymbol(const char *name) {
    int i;
    for (i = 0; i < symbolCount; i++) {
        if (strcmp(symbolTable[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

int addSymbol(const char *name, int value) {
    if (lookupSymbol(name) != -1) {
        return 0;
    }
    
    if (symbolCount >= MAX_SYMBOLS) {
        printf("Error: Symbol table full\n");
        return 0;
    }
    
    strcpy(symbolTable[symbolCount].name, name);
    symbolTable[symbolCount].value = value;
    symbolTable[symbolCount].isDeclared = 1;
    symbolCount++;
    return 1;
}

int getSymbolValue(const char *name) {
    int index = lookupSymbol(name);
    if (index != -1) {
        return symbolTable[index].value;
    }
    return 0;
}

void updateSymbol(const char *name, int value) {
    int index = lookupSymbol(name);
    if (index != -1) {
        symbolTable[index].value = value;
    }
}

void skipWhitespace() {
    while (source[sourcePos] != '\0') {
        if (source[sourcePos] == ' ' || source[sourcePos] == '\t') {
            sourcePos++;
        } else if (source[sourcePos] == '\n') {
            currentLine++;
            sourcePos++;
        } else if (source[sourcePos] == '\r') {
            sourcePos++;
        } else {
            break;
        }
    }
}

int isLetter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int isDigit(char c) {
    return c >= '0' && c <= '9';
}

int isAlphaNumeric(char c) {
    return isLetter(c) || isDigit(c);
}

void getNextToken() {
    skipWhitespace();
    
    currentToken.line = currentLine;
    currentToken.value[0] = '\0';
    
    if (source[sourcePos] == '\0') {
        currentToken.type = TOKEN_EOF;
        strcpy(currentToken.value, "EOF");
        return;
    }
    
    char c = source[sourcePos];
    
    if (isLetter(c)) {
        int i = 0;
        while (isAlphaNumeric(source[sourcePos]) && i < MAX_TOKEN_LEN - 1) {
            currentToken.value[i++] = source[sourcePos++];
        }
        currentToken.value[i] = '\0';
        
        if (strcmp(currentToken.value, "int") == 0) {
            currentToken.type = TOKEN_INT;
        } else if (strcmp(currentToken.value, "print") == 0) {
            currentToken.type = TOKEN_PRINT;
        } else {
            currentToken.type = TOKEN_IDENTIFIER;
        }
        return;
    }
    
    if (isDigit(c)) {
        int i = 0;
        while (isDigit(source[sourcePos]) && i < MAX_TOKEN_LEN - 1) {
            currentToken.value[i++] = source[sourcePos++];
        }
        currentToken.value[i] = '\0';
        currentToken.type = TOKEN_INTEGER;
        return;
    }
    
    currentToken.value[0] = c;
    currentToken.value[1] = '\0';
    sourcePos++;
    
    switch (c) {
        case '+':
            currentToken.type = TOKEN_PLUS;
            break;
        case '-':
            currentToken.type = TOKEN_MINUS;
            break;
        case '*':
            currentToken.type = TOKEN_MULTIPLY;
            break;
        case '/':
            currentToken.type = TOKEN_DIVIDE;
            break;
        case '=':
            currentToken.type = TOKEN_ASSIGN;
            break;
        case ';':
            currentToken.type = TOKEN_SEMICOLON;
            break;
        case '(':
            currentToken.type = TOKEN_LPAREN;
            break;
        case ')':
            currentToken.type = TOKEN_RPAREN;
            break;
        default:
            currentToken.type = TOKEN_ERROR;
            printf("Lexical Error at line %d: Unknown character '%c'\n", 
                   currentLine, c);
            hasError = 1;
            break;
    }
}

void syntaxError(const char *message) {
    printf("Syntax Error at line %d: %s\n", currentToken.line, message);
    hasError = 1;
}

void semanticError(const char *message) {
    printf("Semantic Error at line %d: %s\n", currentToken.line, message);
    hasError = 1;
}

int expect(TokenType type, const char *errorMsg) {
    if (currentToken.type == type) {
        getNextToken();
        return 1;
    } else {
        syntaxError(errorMsg);
        return 0;
    }
}

int parseExpression();
int parseTerm();
int parseFactor();

int parseFactor() {
    int value = 0;
    
    if (currentToken.type == TOKEN_INTEGER) {
        value = atoi(currentToken.value);
        getNextToken();
    } 
    else if (currentToken.type == TOKEN_IDENTIFIER) {
        char varName[MAX_TOKEN_LEN];
        strcpy(varName, currentToken.value);
        
        if (lookupSymbol(varName) == -1) {
            char errorMsg[200];
            sprintf(errorMsg, "Undeclared variable '%s'", varName);
            semanticError(errorMsg);
            getNextToken();
            return 0;
        }
        
        value = getSymbolValue(varName);
        getNextToken();
    } 
    else if (currentToken.type == TOKEN_LPAREN) {
        getNextToken();
        value = parseExpression();
        
        if (!expect(TOKEN_RPAREN, "Expected ')' after expression")) {
            return 0;
        }
    } 
    else {
        syntaxError("Expected number, variable, or '('");
        getNextToken();
        return 0;
    }
    
    return value;
}

int parseTerm() {
    int left = parseFactor();
    
    while (currentToken.type == TOKEN_MULTIPLY || 
           currentToken.type == TOKEN_DIVIDE) {
        
        TokenType op = currentToken.type;
        getNextToken();
        
        int right = parseFactor();
        
        if (op == TOKEN_MULTIPLY) {
            left = left * right;
        } else {
            if (right == 0) {
                semanticError("Division by zero");
                return 0;
            }
            left = left / right;
        }
    }
    
    return left;
}

int parseExpression() {
    int left = parseTerm();
    
    while (currentToken.type == TOKEN_PLUS || 
           currentToken.type == TOKEN_MINUS) {
        
        TokenType op = currentToken.type;
        getNextToken();
        
        int right = parseTerm();
        
        if (op == TOKEN_PLUS) {
            left = left + right;
        } else {
            left = left - right;
        }
    }
    
    return left;
}

void parseDeclaration() {
    getNextToken();
    
    if (currentToken.type != TOKEN_IDENTIFIER) {
        syntaxError("Expected variable name after 'int'");
        return;
    }
    
    char varName[MAX_TOKEN_LEN];
    strcpy(varName, currentToken.value);
    getNextToken();
    
    if (!expect(TOKEN_ASSIGN, "Expected '=' in declaration")) {
        return;
    }
    
    int value = parseExpression();
    
    if (!expect(TOKEN_SEMICOLON, "Expected ';' at end of declaration")) {
        return;
    }
    
    if (!addSymbol(varName, value)) {
        char errorMsg[200];
        sprintf(errorMsg, "Variable '%s' already declared", varName);
        semanticError(errorMsg);
    }
}

void parsePrint() {
    getNextToken();
    
    if (!expect(TOKEN_LPAREN, "Expected '(' after 'print'")) {
        return;
    }
    
    int value = parseExpression();
    
    if (!expect(TOKEN_RPAREN, "Expected ')' after expression")) {
        return;
    }
    
    if (!expect(TOKEN_SEMICOLON, "Expected ';' after print statement")) {
        return;
    }
    
    if (!hasError) {
        printf("%d\n", value);
    }
}

void parseStatement() {
    if (currentToken.type == TOKEN_INT) {
        parseDeclaration();
    } 
    else if (currentToken.type == TOKEN_PRINT) {
        parsePrint();
    } 
    else if (currentToken.type != TOKEN_EOF) {
        syntaxError("Expected 'int' or 'print' at start of statement");
        getNextToken();
    }
}

void parseProgram() {
    getNextToken();
    
    while (currentToken.type != TOKEN_EOF && !hasError) {
        parseStatement();
    }
}

int readSourceFile(const char *filename) {
    FILE *file = fopen(filename, "r");
    
    if (file == NULL) {
        printf("Error: Cannot open file '%s'\n", filename);
        return 0;
    }
    
    int i = 0;
    int c;
    
    while ((c = fgetc(file)) != EOF && i < MAX_SOURCE_SIZE - 1) {
        source[i++] = c;
    }
    source[i] = '\0';
    
    fclose(file);
    return 1;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <source_file>\n", argv[0]);
        printf("Example: ./parser inputfile\n");
        return 1;
    }
    
    if (!readSourceFile(argv[1])) {
        return 1;
    }
    
    parseProgram();
    
    if (hasError) {
        return 1;
    }
    
    return 0;
}
