// from matohero src/nu2api/nu3d/pc/shader_parser.cpp
#include <stdlib.h>
#include <string.h>

extern "C" {
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nustring.h"
}
#include "nu2api/nu3d/shadercompiler.h"

extern "C" signed char shader_lexical_table[128];

#define SHADER_CLASS(c) (shader_lexical_table[(c)])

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

/* True for an operator or `defined`. */
static __inline bool IsSpecialToken(const char *token) {
    return (SHADER_CLASS(*token) & 4) || strcmp(token, "defined") == 0;
}

/* The shader builder's parser (names after opensagadev/saga-pc's shader_parser.cpp, written
 * from our own assembly). */

/* Binds the operands of a condition's operator: && and || loosest, then the comparisons, !,
 * defined; a bracket group (\x80) is 10 and an operand 1000. */
int ShaderConditionPrecedence(const char *op) {
    if (strcmp(op, "&&") == 0) {
        return 1;
    }
    if (strcmp(op, "||") == 0) {
        return 1;
    }
    if (strcmp(op, "==") == 0) {
        return 2;
    }
    if (strcmp(op, "<=") == 0) {
        return 2;
    }
    if (strcmp(op, ">=") == 0) {
        return 2;
    }
    if (strcmp(op, "<") == 0) {
        return 2;
    }
    if (strcmp(op, ">") == 0) {
        return 2;
    }
    if (strcmp(op, "!=") == 0) {
        return 2;
    }
    if (strcmp(op, "!") == 0) {
        return 3;
    }
    if (strcmp(op, "defined") == 0) {
        return 4;
    }
    return strcmp(op, "\x80") == 0 ? 10 : 1000;
}

/* The kind of declaration a word names: the semantic keywords of the shader source. */
int ShaderDeclarationSemantic(ShaderLexicalSlice *s) {
    if (s->Equals("default")) {
        return 1;
    } else if (s->Equals("strict")) {
        return 0xc;
    } else if (s->Equals("semantic_default")) {
        return 1;
    } else if (s->Equals("semantic_position")) {
        return 2;
    } else if (s->Equals("semantic_position1")) {
        return 3;
    } else if (s->Equals("semantic_vpos")) {
        return 4;
    } else if (s->Equals("semantic_normal")) {
        return 5;
    } else if (s->Equals("semantic_tangent")) {
        return 6;
    } else if (s->Equals("semantic_binormal")) {
        return 7;
    } else if (s->Equals("semantic_bitangent")) {
        return 7;
    } else if (s->Equals("semantic_colorx")) {
        return 8;
    } else if (s->Equals("semantic_color0")) {
        return 9;
    } else if (s->Equals("semantic_color1")) {
        return 10;
    } else if (s->Equals("semantic_fog")) {
        return 0xb;
    } else if (s->Equals("semantic_texcoordx")) {
        return 0xc;
    } else if (s->Equals("semantic_texcoord0")) {
        return 0xd;
    } else if (s->Equals("semantic_texcoord1")) {
        return 0xe;
    } else if (s->Equals("semantic_texcoord2")) {
        return 0xf;
    } else if (s->Equals("semantic_texcoord3")) {
        return 0x10;
    } else if (s->Equals("semantic_texcoord4")) {
        return 0x11;
    } else if (s->Equals("semantic_texcoord5")) {
        return 0x12;
    } else if (s->Equals("semantic_texcoord6")) {
        return 0x13;
    } else if (s->Equals("semantic_texcoord7")) {
        return 0x14;
    } else if (s->Equals("semantic_blendIndices0")) {
        return 0x15;
    } else if (s->Equals("semantic_blendWeight0")) {
        return 0x16;
    } else if (s->Equals("semantic_index")) {
        return 0x17;
    } else {
        return 0;
    }
}

void ShaderIncludeFile::Release(void) {
    if (name != NULL) {
        delete[] name;
        name = NULL;
    }
    data.~ShaderCompilerBufferAllocator();
}

/* Adds an operand to a condition's operator: the left one first. */
ShaderExprNode *ShaderExprNode::AppendOperand(ShaderExprNode *operand) {
    if (left != NULL) {
        if (right != NULL) {
            return NULL;
        }
        right = operand;
        return operand;
    }
    left = operand;
    return operand;
}

void ShaderCompilerParser::SetIncludeDirectories(const char *dirs) {
    strcpy(include_dirs, dirs);
}

/* Frees the files #include has read. */
void ShaderCompilerParser::ClearIncludes(void) {
    typedef std::vector<ShaderIncludeFile *> IncludeList;
    IncludeList::iterator it;

    for (it = includes.begin(); it < includes.end(); it++) {
        ShaderIncludeFile *file = *it;
        if (file != NULL) {
            file->Release();
            operator delete(file);
        }
    }
    includes.~IncludeList();
}

ShaderCompilerParser::ShaderCompilerParser(void) : text(0x800, true) {
    include_dirs[0] = 0;
    head = NULL;
    tail = NULL;
    emit = 0;
    arena = NULL;
    memset(branches, 0, sizeof(branches));
    branch_count = 0;
    memset(scopes, 0, sizeof(scopes));
    scope_count = 0;
}

ShaderCompilerParser::~ShaderCompilerParser(void) {
    ClearIncludes();
}

/* Moves the text read since the last node into a node of its own. */
void ShaderCompilerParser::FlushText(void) {
    int length = text.length;
    char *copy;
    ShaderNodeText *node;

    if (length > 0) {
        copy = arena->top;
        arena->top = copy + length;
        memcpy(copy, text.buffer, length);
        node = new (*arena) ShaderNodeText(copy, length);
        if (tail == NULL) {
            text.length = 0;
            head = node;
            tail = &node->next;
            return;
        }
        *tail = node;
        text.length = 0;
        tail = &node->next;
    }
}

/* Parses a source into nodes (the list's head), reading from the offset. */
ShaderNode *ShaderCompilerParser::Parse(ShaderCompilerBufferAllocator *source, int offset, char emit_text, VirtualStackAllocator *memory) {
    arena = memory;
    emit = emit_text;
    head = NULL;
    tail = NULL;
    branch_count = 0;
    scope_count = 0;
    LoadSourceLines(source, offset);
    FlushText();
    arena = NULL;
    emit = 0;
    return head;
}

/* Reads the source a line at a time: directives are handled, the rest is text. */
static __inline bool ReadLine(const ShaderCompilerBufferAllocator *text, int *position, ShaderCompilerBufferAllocator *line) {
    if (*position >= text->length) {
        return false;
    }
    const char *buf = text->buffer;
    const char *c = buf + *position;
    const char *end = buf + text->length;
    int count = 0;
    while (c < end) {
        ++count;
        if (*c == '\n') {
            break;
        }
        ++c;
    }
    line->AppendBytes(text->buffer + *position, count);
    *position += count;
    return true;
}

static __inline bool ShaderLineIsDirective(ShaderCompilerBufferAllocator *line, int *position) {
    for (int i = 0; i < line->length; ++i) {
        char c = line->buffer[i];
        if (c != ' ' && c != '\t') {
            if (c == '#') {
                *position = i;
                return true;
            }
            return false;
        }
    }
    return false;
}

void ShaderCompilerParser::LoadSourceLines(ShaderCompilerBufferAllocator *source, int pos) {
    char block[300];
    VirtualStackAllocator scratch(block, 300);
    ShaderCompilerBufferAllocator line(scratch, 300);
    while (ReadLine(source, &pos, &line)) {
        int cursor = 0;
        if (ShaderLineIsDirective(&line, &cursor)) {
            ++cursor;
            ProcessDirective(&line, &cursor);
        } else if (emit) {
            text.AppendBytes(line.buffer, line.length);
        }
        line.length = 0;
    }
}

/* Copies a string into the parser's arena. */
static __inline char *ArenaString(VirtualStackAllocator *arena, const char *s) {
    int n = (int)strlen(s);
    char *p = arena->top;

    arena->top = p + n + 1;
    memcpy(p, s, n + 1);
    return p;
}

void ShaderCompilerParser::DefineMacro(const char *name, const char *value) {
    char *n;
    char *v;
    ShaderNodeDefine *node;

    FlushText();
    n = ArenaString(arena, name);
    if (value != NULL) {
        v = ArenaString(arena, value);
    } else {
        v = NULL;
    }
    node = new (*arena) ShaderNodeDefine(n, v);
    if (tail == NULL) {
        head = node;
        tail = &node->next;
        return;
    }
    *tail = node;
    tail = &node->next;
}

void ShaderCompilerParser::UndefineMacro(const char *name) {
    char *n;
    ShaderNodeUndef *node;

    FlushText();
    n = ArenaString(arena, name);
    node = new (*arena) ShaderNodeUndef(n);
    if (tail == NULL) {
        head = node;
        tail = &node->next;
        return;
    }
    *tail = node;
    tail = &node->next;
}

void ShaderCompilerParser::BeginIf(ShaderExprNode *condition) {
    ShaderNodeBranch *node;

    FlushText();
    node = new (*arena) ShaderNodeBranch(condition);
    if (tail == NULL) {
        head = node;
        tail = &node->next;
    } else {
        *tail = node;
        tail = &node->next;
    }
    branches[branch_count] = node;
    branch_count++;
    scopes[scope_count] = node;
    scope_count++;
    tail = &node->if_true;
}

void ShaderCompilerParser::BeginElse(void) {
    FlushText();
    tail = &((ShaderNodeBranch *)branches[branch_count - 1])->if_false;
}

void ShaderCompilerParser::BeginElseIf(ShaderExprNode *condition) {
    ShaderNodeBranch *node;

    FlushText();
    tail = &((ShaderNodeBranch *)branches[branch_count - 1])->if_false;
    node = new (*arena) ShaderNodeBranch(condition);
    if (tail == NULL) {
        head = node;
        tail = &node->next;
    } else {
        *tail = node;
        tail = &node->next;
    }
    branches[branch_count] = node;
    branch_count++;
    tail = &node->if_true;
}

void ShaderCompilerParser::EndIf(void) {
    FlushText();
    while (branches[branch_count - 1] != scopes[scope_count - 1]) {
        branch_count--;
    }
    branch_count--;
    tail = &branches[branch_count]->next;
    scope_count--;
}

void ShaderCompilerParser::SetShowDefinitions(bool show) {
    ShaderNodeShow *node;

    FlushText();
    node = new (*arena) ShaderNodeShow(show);
    if (tail == NULL) {
        head = node;
        tail = &node->next;
        return;
    }
    *tail = node;
    tail = &node->next;
}

void ShaderCompilerParser::UseDeclaration(int flags, int depth, const char *name) {
    char *n;
    ShaderNodeUse *node;

    FlushText();
    n = ArenaString(arena, name);
    node = new (*arena) ShaderNodeUse(flags, depth, n);
    if (tail == NULL) {
        head = node;
        tail = &node->next;
        return;
    }
    *tail = node;
    tail = &node->next;
}

void ShaderCompilerParser::AddDeclaration(int a, int b, int c, const char *name, int d, const char *semantic, int e) {
    char *n;
    char *sem;
    ShaderNodeDeclare *node;

    FlushText();
    n = ArenaString(arena, name);
    if (semantic != NULL) {
        sem = ArenaString(arena, semantic);
    } else {
        sem = NULL;
    }
    node = new (*arena) ShaderNodeDeclare(a, b, c, n, d, sem, e);
    if (tail == NULL) {
        head = node;
        tail = &node->next;
        return;
    }
    *tail = node;
    tail = &node->next;
}

void ShaderCompilerParser::EmitDeclarations(int flags) {
    ShaderNodeEmit *node;

    FlushText();
    node = new (*arena) ShaderNodeEmit(flags);
    if (tail == NULL) {
        head = node;
        tail = &node->next;
        return;
    }
    *tail = node;
    tail = &node->next;
}

/* Reads a condition's tokens into a tree of ShaderExprNodes (the operator binding the
 * tightest at the bottom). A bracket group's "(" becomes \x80 once it is closed. */
ShaderExprNode *ShaderCompilerParser::ParseExpression(ShaderCompilerBufferAllocator *line, int *pos) {
    ShaderExprNode *stack[100];
    int count = 0;
    ShaderExprNode *current = NULL;
    ShaderLexicalSlice token;

    token.text = NULL;
    token.length = 0;
    while (reader.Next((ShaderLexicalSlice *)line, pos, &token)) {
        char *text = token.ArenaCopy(arena);
        ShaderExprNode *node = new (*arena) ShaderExprNode(text);
        if (current == NULL) {
            current = node;
        } else if (strcmp(text, "(") == 0) {
            stack[count++] = current;
            current = AppendOperandInline(current, node);
        } else if (strcmp(text, ")") == 0) {
            do {
                if (strcmp(current->text, "(") == 0) {
                    break;
                }
                if (count == 0) {
                    current = NULL;
                    break;
                }
                current = stack[--count];
            } while (current != NULL);
            current->text[0] = '\x80';
        } else if (IsSpecialToken(text)) {
            if (strcmp(current->text, "(") == 0) {
                stack[count++] = current;
            } else if (IsSpecialToken(current->text) && ShaderConditionPrecedence(text) > ShaderConditionPrecedence(current->text)) {
                stack[count++] = current;
                current = current->AppendOperand(node);
            } else {
                bool attached = false;
                while (count != 0) {
                    ShaderExprNode *parent = stack[count - 1];
                    if (strcmp(parent->text, "(") == 0) {
                        node->left = current;
                        parent->left = node;
                        current = node;
                        attached = true;
                        break;
                    }
                    if (ShaderConditionPrecedence(text) > ShaderConditionPrecedence(parent->text)) {
                        node->left = current;
                        parent->right = node;
                        current = node;
                        attached = true;
                        break;
                    }
                    current = stack[--count];
                }
                if (!attached) {
                    node->left = current;
                    current = node;
                }
            }
        } else if (strcmp(current->text, "(") == 0 || IsSpecialToken(current->text)) {
            stack[count++] = current;
            current = AppendOperandInline(current, node);
        }
    }
    return stack[0];
}

/* Reads a #pragma's declaration into the node it makes: nu2_use, nu2_declare, nu2_anchorPoint
 * and nu2_showDefine, each with its arguments in brackets (the state is where in the
 * arguments it is). */
void ShaderCompilerParser::ParseDeclaration(ShaderCompilerBufferAllocator *line, int *pos) {
    char block[200];
    VirtualStackAllocator scratch(block, 200);
    char buf[16];
    bool show;
    int type = 0;
    int kind = 4;
    int array_size = -1;
    int depth = 0;
    char *name = NULL;
    char *semantic = NULL;
    int semantic_id = 1;
    int unknown = -1;
    int state = 0;
    ShaderLexicalSlice token;
    token.text = NULL;
    token.length = 0;
    while (state != 0x1a && reader.Next((ShaderLexicalSlice *)line, pos, &token)) {
        switch (state) {
            case 0:
                if (token.Equals("nu2_use")) {
                    state = 2;
                } else if (token.Equals("nu2_declare")) {
                    state = 7;
                } else if (token.Equals("nu2_anchorPoint")) {
                    state = 0x16;
                } else if (token.Equals("nu2_showDefine")) {
                    state = 1;
                } else {
                    token.Equals("nu2_debug");
                    state = 0x1a;
                }
                break;
            case 1:
                if (token.Equals("true")) {
                    show = true;
                } else if (token.Equals("false")) {
                    show = false;
                }
                SetShowDefinitions(show);
                state = 0x1a;
                break;
            case 2:
                if (token.Equals("(")) {
                    state = 3;
                } else {
                    state = 0x1a;
                }
                break;
            case 3:
                if (token.Equals("vs_local")) {
                    kind = 0;
                    state = 4;
                } else if (token.Equals("fs_local")) {
                    kind = 1;
                    state = 4;
                } else if (token.Equals("varying")) {
                    kind = 2;
                    state = 4;
                } else if (token.Equals("attribute")) {
                    kind = 3;
                    state = 4;
                } else if (token.Equals("uniform")) {
                    kind = 4;
                    state = 4;
                } else {
                    state = 0x1a;
                }
                break;
            case 4:
                token.Equals(",");
                state = 5;
                break;
            case 5:
                if (token.Equals("*")) {
                    depth++;
                } else {
                    name = token.ArenaCopy(&scratch);
                    state = 6;
                }
                break;
            case 6:
                if (token.Equals(")")) {
                    UseDeclaration(kind, depth, name);
                }
                state = 0x1a;
                break;
            case 7:
                token.Equals("(");
                state = 8;
                break;
            case 8:
                if (token.Equals("vs_local")) {
                    kind = 0;
                    state = 10;
                } else if (token.Equals("fs_local")) {
                    kind = 1;
                    state = 10;
                } else if (token.Equals("varying")) {
                    kind = 2;
                    state = 10;
                } else if (token.Equals("attribute")) {
                    kind = 3;
                    state = 10;
                } else if (token.Equals("uniform")) {
                    kind = 4;
                    state = 10;
                } else if (token.Equals("shared")) {
                    state = 9;
                } else {
                    state = 0x1a;
                }
                break;
            case 9:
                if (token.Equals("uniform")) {
                    kind = 5;
                    state = 10;
                } else {
                    state = 0x1a;
                }
                break;
            case 10:
                token.Equals(",");
                state = 11;
                break;
            case 11:
                type = 0;
                if (token.Equals("1")) {
                    type = 1;
                } else if (token.Equals("2")) {
                    type = 3;
                } else if (token.Equals("3")) {
                    type = 4;
                } else if (token.Equals("4")) {
                    type = 5;
                } else if (token.Equals("float")) {
                    type = 1;
                } else if (token.Equals("float1")) {
                    type = 2;
                } else if (token.Equals("float2")) {
                    type = 3;
                } else if (token.Equals("float3")) {
                    type = 4;
                } else if (token.Equals("float4")) {
                    type = 5;
                } else if (token.Equals("float3x3")) {
                    type = 6;
                } else if (token.Equals("float4x4")) {
                    type = 7;
                } else if (token.Equals("bool")) {
                    type = 8;
                } else if (token.Equals("hook")) {
                    type = 0xe;
                } else if (token.Equals("int")) {
                    type = 9;
                } else if (token.Equals("sampler")) {
                    type = 0xb;
                } else if (token.Equals("sampler1D")) {
                    type = 10;
                } else if (token.Equals("sampler2D")) {
                    type = 0xb;
                } else if (token.Equals("sampler3D")) {
                    type = 0xc;
                } else if (token.Equals("samplerCUBE")) {
                    type = 0xd;
                }
                state = (type != 0) ? 12 : 0x1a;
                break;
            case 12:
                if (token.Equals("[")) {
                    state = 13;
                } else if (token.Equals(",")) {
                    state = 16;
                } else {
                    state = 0x1a;
                }
                break;
            case 13:
                array_size = token.AsInteger();
                state = 14;
                break;
            case 14:
                if (token.Equals("]")) {
                    state = 15;
                } else {
                    state = 0x1a;
                }
                break;
            case 15:
                if (token.Equals(",")) {
                    state = 16;
                } else {
                    state = 0x1a;
                }
                break;
            case 16:
                name = token.ArenaCopy(&scratch);
                state = 17;
                break;
            case 17:
                token.Equals(",");
                state = 18;
                break;
            case 18:
                semantic_id = ShaderDeclarationSemantic(&token);
                if (semantic_id == 0) {
                    semantic = token.ArenaCopy(&scratch);
                }
                state = 19;
                break;
            case 19:
                if (!token.Equals(",")) {
                    if (token.Equals(")")) {
                        AddDeclaration(kind, type, array_size, name, semantic_id, semantic, unknown);
                    }
                    state = 0x1a;
                    break;
                }
                state = 20;
                break;
            case 20:
                if (token.length < 2 || (token.text[0] & 0x7f) != 'c') {
                    state = 0x1a;
                    break;
                }
                strncpy(buf, token.text + 1, token.length - 1);
                buf[token.length - 1] = 0;
                unknown = NuAToI(buf);
                state = 21;
                break;
            case 21:
                if (token.Equals(")")) {
                    AddDeclaration(kind, type, array_size, name, semantic_id, semantic, unknown);
                }
                state = 0x1a;
                break;
            case 22:
                token.Equals("(");
                state = 23;
                break;
            case 23:
                if (token.Equals("uniform")) {
                    kind = 4;
                    state = 24;
                } else if (token.Equals("attribute")) {
                    kind = 3;
                    state = 24;
                } else if (token.Equals("varying")) {
                    kind = 2;
                    state = 24;
                } else if (token.Equals("vs_local")) {
                    kind = 0;
                    state = 24;
                } else if (token.Equals("fs_local")) {
                    kind = 1;
                    state = 24;
                } else {
                    state = 0x1a;
                }
                break;
            case 24:
                if (token.Equals(")")) {
                    EmitDeclarations(kind);
                }
                state = 0x1a;
                break;
        }
    }
}

/* Copies the next directory of a list with semicolons; false at the end. */
static __inline bool NextIncludeDirectory(const char *paths, int *cursor, char *directory) {
    if (*cursor >= (int)strlen(paths)) {
        return false;
    }
    paths += *cursor;
    while (*paths != 0 && *paths != ';') {
        *directory = *paths;
        directory++;
        paths++;
        (*cursor)++;
    }
    *directory = 0;
    if (*paths == ';') {
        (*cursor)++;
    }
    return true;
}

/* The text of an #include'd file: one already read, or the first of the include directories
 * (separated by ';') that has it. NULL if it isn't found. */
ShaderCompilerBufferAllocator *ShaderCompilerParser::LoadInclude(const char *name) {
    for (std::vector<ShaderIncludeFile *>::iterator i = includes.begin(); i < includes.end(); i++) {
        ShaderIncludeFile *include = *i;
        if (strcmp(include->name, name) == 0) {
            return &include->data;
        }
    }
    char directory[256];
    char path[256];
    NUFILE file = 0;
    int cursor = 0;

    while (NextIncludeDirectory(include_dirs, &cursor, directory)) {
        if (file != 0) {
            break;
        }
        sprintf(path, "%s\\%s", directory, name);
        file = NuFileOpen(path, NUFILE_READ);
    }
    int size = NuFileOpenSize(file);
    if (size <= 0) {
        return NULL;
    }
    ShaderIncludeFile *include = new ShaderIncludeFile(name, size);
    ShaderCompilerBufferAllocator *buffer = &include->data;
    if (buffer->capacity < size) {
        buffer->Resize(size);
    }
    buffer->length = size;
    includes.push_back(include);
    NuFileRead(file, buffer->buffer, include->data.length);
    NuFileClose(file);
    return buffer;
}

/* Handles a # line: the keyword is the first token, then #define's name and value, #undef's
 * name, #include's file, #if and #elif's expression or #pragma's declaration. */
void ShaderCompilerParser::ProcessDirective(ShaderCompilerBufferAllocator *line, int *pos) {
    char block[200];
    VirtualStackAllocator scratch(block, 200);
    ShaderLexicalSlice token;
    char *name;
    int state;
    char *file;
    ShaderCompilerBufferAllocator *included;

    state = 0;
    name = NULL;
    token.text = NULL;
    token.length = 0;
top:
    for (;;) {
        if (!reader.Next((ShaderLexicalSlice *)line, pos, &token)) {
            goto done;
        }
        switch (state) {
            case 0:
                if (token.Equals("define")) {
                    state = 1;
                    break;
                }
                if (token.Equals("ifdef")) {
                    goto top;
                }
                if (token.Equals("ifndef")) {
                    break;
                }
                if (token.Equals("undef")) {
                    state = 3;
                    break;
                }
                if (token.Equals("include")) {
                    state = 4;
                    break;
                }
                if (token.Equals("pragma")) {
                    ParseDeclaration(line, pos);
                    return;
                }
                if (token.Equals("if")) {
                    BeginIf(ParseExpression(line, pos));
                    return;
                }
                if (token.Equals("else")) {
                    BeginElse();
                    return;
                }
                if (token.Equals("elif")) {
                    BeginElseIf(ParseExpression(line, pos));
                    return;
                }
                if (token.Equals("endif")) {
                    EndIf();
                }
                return;
            case 1:
                name = token.ArenaCopy(&scratch);
                state = 2;
                break;
            case 2:
                DefineMacro(name, token.ArenaCopy(&scratch));
                return;
            case 3:
                UndefineMacro(token.ArenaCopy(&scratch));
                return;
            case 4:
                file = token.HeapCopy();
                included = LoadInclude(file + 1);
                if (included != NULL) {
                    LoadSourceLines(included, 0);
                }
                operator delete(file);
                return;
            default:
                if (state == 5) {
                    goto done;
                }
                break;
        }
    }
done:
    if (state == 2) {
        DefineMacro(name, NULL);
    }
}
