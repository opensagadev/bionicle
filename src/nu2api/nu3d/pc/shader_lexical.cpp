// from matohero src/nu2api/nu3d/pc/shader_lexical.cpp
#include "nu2api/nu3d/shadercompiler.h"

/* The shader builder's lexer (names after opensagadev/saga-pc's shader_lexical.cpp, written
 * from our own assembly). */

/* The character classes, indexed by a (signed) char: 1 letter or underscore, 2 digit, 4
 * operator, 8 blank, 0x10 line end. Characters over 127 index before the table (into the end of
 * crc16_table), and ClassesInit writes one such entry. */
extern "C" {
    signed char shader_lexical_table[128];
}

#define SHADER_CLASS(c) (shader_lexical_table[(c)])

/* The class bit for a digit, as an inline on the table entry (the original's movsx; shr; test al, 1). */
static __inline bool IsDigitClass(int v) {
    return ((unsigned)v >> 1) & 1;
}

void ShaderLexicalClassesInit(void) {
    if (SHADER_CLASS('A') == 0) {
        SHADER_CLASS('_') = 1;
        SHADER_CLASS('Z') = 1;
        SHADER_CLASS('z') = 1;
        SHADER_CLASS('Y') = 1;
        SHADER_CLASS('y') = 1;
        SHADER_CLASS('X') = 1;
        SHADER_CLASS('x') = 1;
        SHADER_CLASS('W') = 1;
        SHADER_CLASS('w') = 1;
        SHADER_CLASS('V') = 1;
        SHADER_CLASS('v') = 1;
        SHADER_CLASS('U') = 1;
        SHADER_CLASS('u') = 1;
        SHADER_CLASS('T') = 1;
        SHADER_CLASS('t') = 1;
        SHADER_CLASS('S') = 1;
        SHADER_CLASS('s') = 1;
        SHADER_CLASS('R') = 1;
        SHADER_CLASS('r') = 1;
        SHADER_CLASS('Q') = 1;
        SHADER_CLASS('q') = 1;
        SHADER_CLASS('P') = 1;
        SHADER_CLASS('p') = 1;
        SHADER_CLASS('O') = 1;
        SHADER_CLASS('o') = 1;
        SHADER_CLASS('N') = 1;
        SHADER_CLASS('n') = 1;
        SHADER_CLASS('M') = 1;
        SHADER_CLASS('m') = 1;
        SHADER_CLASS('L') = 1;
        SHADER_CLASS('l') = 1;
        SHADER_CLASS('K') = 1;
        SHADER_CLASS('k') = 1;
        SHADER_CLASS('J') = 1;
        SHADER_CLASS('j') = 1;
        SHADER_CLASS('I') = 1;
        SHADER_CLASS('i') = 1;
        SHADER_CLASS('H') = 1;
        SHADER_CLASS('h') = 1;
        SHADER_CLASS('G') = 1;
        SHADER_CLASS('g') = 1;
        SHADER_CLASS('F') = 1;
        SHADER_CLASS('f') = 1;
        SHADER_CLASS('E') = 1;
        SHADER_CLASS('e') = 1;
        SHADER_CLASS('D') = 1;
        SHADER_CLASS('d') = 1;
        SHADER_CLASS('C') = 1;
        SHADER_CLASS('c') = 1;
        SHADER_CLASS('B') = 1;
        SHADER_CLASS('b') = 1;
        SHADER_CLASS('A') = 1;
        SHADER_CLASS('a') = 1;
        SHADER_CLASS('9') = 2;
        SHADER_CLASS('8') = 2;
        SHADER_CLASS('7') = 2;
        SHADER_CLASS('6') = 2;
        SHADER_CLASS('5') = 2;
        SHADER_CLASS('4') = 2;
        SHADER_CLASS('3') = 2;
        SHADER_CLASS('2') = 2;
        SHADER_CLASS('1') = 2;
        SHADER_CLASS('0') = 2;
        SHADER_CLASS('|') = 4;
        SHADER_CLASS('&') = 4;
        SHADER_CLASS('(') = 4;
        SHADER_CLASS('>') = 4;
        SHADER_CLASS('<') = 4;
        SHADER_CLASS('=') = 4;
        SHADER_CLASS('!') = 4;
        SHADER_CLASS('-') = 4;
        SHADER_CLASS('+') = 4;

        SHADER_CLASS(-128) = 4; // NOLINT(clang-diagnostic-array-bounds)
        SHADER_CLASS('\t') = 8;
        SHADER_CLASS(' ') = 8;
        SHADER_CLASS('\n') = 0x10;
        SHADER_CLASS('\r') = 0x10;
    }
}

/* A slice of the source text: no terminator. */
bool ShaderLexicalSlice::Equals(const char *s) {
    int i;
    const char *p = text;

    for (i = 0; i < length; i++) {
        if (*p != *s) {
            return false;
        }
        p++;
        s++;
    }
    return *s == 0;
}

char *ShaderLexicalSlice::HeapCopy(void) {
    char *copy = (char *)operator new(length + 1);

    memcpy(copy, text, length);
    copy[length] = 0;
    return copy;
}

char *ShaderLexicalSlice::ArenaCopy(VirtualStackAllocator *arena) {
    char *copy = arena->top;

    arena->top = copy + length + 1;
    memcpy(copy, text, length);
    copy[length] = 0;
    return copy;
}

int ShaderLexicalSlice::AsInteger(void) {
    int value = 0;
    const char *p = text + length - 1;
    int scale = 1;
    int i;

    for (i = length; i > 0; i--) {
        value += (*p - '0') * scale;
        p--;
        scale *= 10;
    }
    return value;
}

bool ShaderLexicalReader::Next(ShaderLexicalSlice *source, int *pos, ShaderLexicalSlice *token) {
    const char *p = source->text + *pos;
    char c;
    int start;

    while (*pos < source->length) {
        if (SHADER_CLASS(*p) != 8) {
            break;
        }
        (*pos)++;
        p++;
    }
    if (*pos >= source->length) {
        return false;
    }
    token->text = p;
    token->length = 0;
    start = *pos;
    if (SHADER_CLASS(source->text[start]) & 1) {
        do {
            p++;
            (*pos)++;
            if (*pos >= source->length) {
                break;
            }
        } while (SHADER_CLASS(*p) & 3);
        token->length = *pos - start;
        return true;
    }
    c = *p;
    if (IsDigitClass(SHADER_CLASS(c))) {
        do {
            p++;
            (*pos)++;
            if (*pos >= source->length) {
                break;
            }
        } while (IsDigitClass(SHADER_CLASS(*p)));
        token->length = *pos - start;
        return true;
    }
    if (c == '(' || c == ')') {
        *pos = start + 1;
        token->length = 1;
        return true;
    }
    if (c == '&') {
        *pos = start + 1;
        if (*pos < source->length && p[1] == '&') {
            (*pos)++;
        }
        token->length = *pos - start;
        return true;
    }
    if (c == '|') {
        *pos = start + 1;
        if (*pos < source->length && p[1] == '|') {
            (*pos)++;
        }
        token->length = *pos - start;
        return true;
    }
    if (c == '<') {
        *pos = start + 1;
        if (*pos < source->length && p[1] == '=') {
            (*pos)++;
        }
        token->length = *pos - start;
        return true;
    }
    if (c == '>') {
        *pos = start + 1;
        if (*pos < source->length && p[1] == '=') {
            (*pos)++;
        }
        token->length = *pos - start;
        return true;
    }
    if (c == '=') {
        *pos = start + 1;
        if (*pos < source->length && p[1] == '=') {
            (*pos)++;
        }
        token->length = *pos - start;
        return true;
    }
    if (c == ',') {
        *pos = start + 1;
        token->length = 1;
        return true;
    }
    if (c == '!') {
        *pos = start + 1;
        if (*pos < source->length && p[1] == '=') {
            (*pos)++;
        }
        token->length = *pos - start;
        return true;
    }
    if (c == '"') {
        do {
            p++;
            (*pos)++;
            if (*pos >= source->length) {
                break;
            }
        } while (*p != '"');
        token->length = *pos - start;
        return true;
    }
    if (c == '*') {
        *pos = start + 1;
        token->length = 1;
        return true;
    }
    if (c == '[') {
        *pos = start + 1;
        token->length = 1;
        return true;
    }
    if (c == ']') {
        *pos = start + 1;
        token->length = 1;
        return true;
    }
    return false;
}

/* The copy ParseExpression expands where an operand is pushed: the original calls the
 * member at the precedence test and expands it here only. */
static __forceinline ShaderExprNode *AppendOperandInline(ShaderExprNode *node, ShaderExprNode *operand) {
    if (node->left != NULL) {
        if (node->right != NULL) {
            return NULL;
        }
        node->right = operand;
        return operand;
    }
    node->left = operand;
    return operand;
}

#define SHADER_IS_SPECIAL(s) ((SHADER_CLASS(*(s)) & 4) || strcmp((s), "defined") == 0)
