// from matohero src/nu2api/nu3d/pc/shader_dictionary.cpp
#include <stdio.h>
#include <string.h>

#include "nu2api/nu3d/shadercompiler.h"

/* The lexer's character classes (shader_lexical.cpp), read as bytes here. */
extern "C" unsigned char shader_lexical_table[128];
#define SHADER_CLASS(c) (shader_lexical_table[(c)])

/* The shader builder's dictionary (names after opensagadev/saga-pc's shader_dictionary.cpp,
 * written from our own assembly). */

ShaderCompilerDictionary::ShaderCompilerDictionary(VirtualStackAllocator &parent, int mode)
    : arena_a(parent, 0x3000), arena_b(parent, 0x2800), buffer(parent, 0x50), output(0) {
    program_count = 0;
    definition_count = 0;
    unknown_7a8 = 1;
    hide_definitions = 0;
    unknown_7aa = 0;
    profile_a = 4;
    profile_b = 8;
    profile_c = 2;
    if (--mode != 0) {
        shared_uniforms = 1;
        register_semantics = 1;
        register_format = ": register(c%d)";
    } else {
        shared_uniforms = 0;
        register_semantics = 0;
        register_format = ": c%d";
    }
}

ShaderCompilerDictionary::~ShaderCompilerDictionary(void) {
}

void ShaderCompilerDictionary::SetProfile(int a, int b, int c) {
    profile_a = a;
    profile_b = b;
    profile_c = c;
}

void ShaderCompilerDictionary::SetForceMode(int mode) {
    force_mode = mode;
}

/* True for an operator or `defined`. */
int ShaderLexicalTokenPredicate::IsSpecialToken(const char *token) {
    if ((SHADER_CLASS(*token) & 4) || strcmp(token, "defined") == 0) {
        return 1;
    }
    return 0;
}

static __inline bool IsDigitChar(char c) {
    return SHADER_CLASS(c) >> 1 & 1;
}

/* True for a token that is all digits. */
bool ShaderCompilerDictionary::IsNumericToken(const char *token) {
    if (!IsDigitChar(*token)) {
        return false;
    }
    token++;
    while (*token != 0) {
        if (!IsDigitChar(*token)) {
            return false;
        }
        token++;
    }
    return true;
}

void ShaderCompilerDictionary::ResetExpansionState(void) {
    int i;

    for (i = 0; i < definition_count; i++) {
        definitions[i]->uses = 0;
    }
}

/* Copies a string into an arena. */
char *ArenaCopyString(const char *s, VirtualStackAllocator *arena) {
    int n = (int)strlen(s);
    char *p = arena->top;

    arena->top = p + n + 1;
    memcpy(p, s, n + 1);
    return p;
}

/* The name of a variable's semantic. */
const char *ShaderSourceNode::SemanticName(void) {
    switch (semantic) {
        case 0:
            return custom_semantic;
        case 1:
            return "DEFAULT";
        case 2:
            return "POSITION";
        case 3:
            return "POSITION1";
        case 4:
            return "VPOS";
        case 5:
            return "NORMAL";
        case 6:
            return "TANGENT";
        case 7:
            return "BINORMAL";
        case 8:
            return "COLORX";
        case 9:
            return "COLOR0";
        case 10:
            return "COLOR1";
        case 11:
            return "FOG";
        case 12:
            return "TEXCOORDX";
        case 13:
            return "TEXCOORD0";
        case 14:
            return "TEXCOORD1";
        case 15:
            return "TEXCOORD2";
        case 16:
            return "TEXCOORD3";
        case 17:
            return "TEXCOORD4";
        case 18:
            return "TEXCOORD5";
        case 19:
            return "TEXCOORD6";
        case 20:
            return "TEXCOORD7";
        case 21:
            return "BLENDINDICES0";
        case 22:
            return "BLENDWEIGHT0";
        case 23:
            return "INDEX";
        default:
            return "INVALID";
    }
}

/* Writes the definitions that are shown (the debug build's output). */
void ShaderCompilerDictionary::BindOutputBuffer(ShaderCompilerBufferAllocator *out) {
    int i;
    ShaderMacroDefinition *def;
    const char *value;

    for (i = 0; i < program_count; i++) {
        def = programs[i];
        if (def->show) {
            value = def->value;
            if (value == NULL) {
                value = "";
            }
            out->AppendText("#define ");
            out->AppendText(def->name);
            out->AppendText(" ");
            out->AppendText(value);
            out->AppendText("\r\n");
        }
    }
}

/* The components of a register a variable of `count` floats takes from the component `first`. */
const char *ShaderRegisterComponents(int first, int count) {
    switch (first) {
        case 0:
            if (count == 1) {
                return ".x";
            }
            if (count == 2) {
                return ".xy";
            }
            if (count == 3) {
                return ".xyz";
            }
            if (count == 4) {
                return ".xyzw";
            }
            break;
        case 1:
            if (count == 1) {
                return ".y";
            }
            if (count == 2) {
                return ".yz";
            }
            if (count == 3) {
                return ".yzw";
            }
            return "????";
        case 2:
            if (count == 1) {
                return ".z";
            }
            if (count == 2) {
                return ".zw";
            }
            return "????";
        case 3:
            if (count == 1) {
                return ".w";
            }
            return "????";
        default:
            return "??????";
    }
    return "????";
}

/* The name a variable is defined under in the generated source (USE_..., written to the
 * dictionary's own buffer). */
const char *ShaderCompilerDictionary::RenderASTName(ShaderSourceNode *node) {
    buffer.length = 0;
    switch (node->kind) {
        case 0:
            buffer.AppendText("USE_");
            buffer.AppendText(node->name);
            break;
        case 1:
            buffer.AppendText("USE_");
            buffer.AppendText(node->name);
            break;
        case 2:
            buffer.AppendText("USE_");
            buffer.AppendText(node->name);
            break;
        case 3:
            buffer.AppendText("USE_attribute_");
            buffer.AppendText(node->name);
            break;
        case 4:
        case 5:
            buffer.AppendText("USE_uniform_");
            buffer.AppendText(node->name);
            break;
        default:
            break;
    }
    ShaderCompilerBufferAllocator *b = &buffer;
    if (b->length > 0 && b->buffer[b->length - 1] != 0) {
        if (b->length + 1 > b->capacity) {
            b->Resize((b->length * 3 + 3) / 2);
        }
        b->buffer[b->length] = 0;
        b->length++;
    }
    return b->buffer;
}

ShaderMacroDefinition *ShaderCompilerDictionary::FindDefinition(const char *name) {
    int i;

    for (i = 0; i < program_count; i++) {
        if (strcmp(programs[i]->name, name) == 0) {
            return programs[i];
        }
    }
    return NULL;
}

/* Inserts a variable before the first one that takes fewer registers. */
void ShaderCompilerDictionary::AddASTDefinition(ShaderSourceNode *node) {
    int i;
    int j;

    for (i = 0; i < definition_count; i++) {
        if (shader_type_order[definitions[i]->type] < shader_type_order[node->type]) {
            for (j = definition_count; j > i; j--) {
                definitions[j] = definitions[j - 1];
            }
            definitions[i] = node;
            definition_count++;
            return;
        }
    }
    definitions[definition_count] = node;
    definition_count++;
}

ShaderSourceNode *ShaderCompilerDictionary::FindASTExact(const char *name, int kind) {
    int i;
    ShaderSourceNode *d;

    for (i = 0; i < definition_count; i++) {
        d = definitions[i];
        if (d->kind == kind && strcmp(d->name, name) == 0) {
            return d;
        }
    }
    return NULL;
}

/* Adds a #define (or sets the value of one already there). */
static __inline char *ArenaStringInline(const char *s, VirtualStackAllocator *arena) {
    int n = (int)strlen(s);
    char *p = arena->top;

    arena->top = p + n + 1;
    memcpy(p, s, n + 1);
    return p;
}

void ShaderCompilerDictionary::AddDefinition(const char *name, const char *value, char show) {
    ShaderMacroDefinition *def;
    char *n;
    char *v;

    def = FindDefinition(name);
    if (def != NULL) {
        if (value != NULL) {
            v = ArenaStringInline(value, &arena_a);
        } else {
            v = NULL;
        }
        def->value = v;
        def->show = show;
        return;
    }
    n = ArenaStringInline(name, &arena_a);
    if (value != NULL) {
        v = ArenaStringInline(value, &arena_a);
    } else {
        v = NULL;
    }
    programs[program_count] = new (arena_a) ShaderMacroDefinition(n, v, show);
    program_count++;
}

extern "C" int NuAToI(const char *s);

/* The condition of an #if: false if it isn't something the dictionary can work out. */
bool ShaderCompilerDictionary::EvaluateCondition(ShaderExprNode *node, int *result) {
    ShaderMacroDefinition *last;
    int a;
    int b;
    const char *text;
    const char *value;
    ShaderMacroDefinition *def;

    while (strcmp(node->text, "defined") != 0) {
        if (strcmp(node->text, "\x80") != 0) {
            goto other;
        }
        node = node->left;
    }
    def = FindDefinition(node->left->left->text);
    *result = def != NULL;
    return true;

other:
    if (strcmp(node->text, "!") == 0) {
        if (EvaluateCondition(node->left, result)) {
            *result = *result == 0;
            return true;
        }
        return false;
    }
    if (strcmp(node->text, "&&") == 0) {
        if (EvaluateCondition(node->left, &a) && EvaluateCondition(node->right, &b)) {
            *result = a != 0 && b != 0;
            return true;
        }
        return false;
    }
    if (strcmp(node->text, "||") == 0) {
        if (EvaluateCondition(node->left, &a) && a != 0) {
            *result = a;
            return true;
        }
        if (EvaluateCondition(node->right, &b)) {
            *result = b;
            return true;
        }
        return false;
    }
    if (strcmp(node->text, "==") == 0) {
        if (EvaluateCondition(node->left, &a) && EvaluateCondition(node->right, &b)) {
            *result = a == b;
            return true;
        }
        return false;
    }
    if (strcmp(node->text, "<=") == 0) {
        if (EvaluateCondition(node->left, &a) && EvaluateCondition(node->right, &b)) {
            *result = a <= b;
            return true;
        }
        return false;
    }
    if (strcmp(node->text, ">=") == 0) {
        if (EvaluateCondition(node->left, &a) && EvaluateCondition(node->right, &b)) {
            *result = a >= b;
            return true;
        }
        return false;
    }
    if (strcmp(node->text, "<") == 0) {
        if (EvaluateCondition(node->left, &a) && EvaluateCondition(node->right, &b)) {
            *result = a < b;
            return true;
        }
        return false;
    }
    if (strcmp(node->text, ">") == 0) {
        if (EvaluateCondition(node->left, &a) && EvaluateCondition(node->right, &b)) {
            *result = a > b;
            return true;
        }
        return false;
    }
    if (strcmp(node->text, "!=") == 0) {
        if (EvaluateCondition(node->left, &a) && EvaluateCondition(node->right, &b)) {
            *result = a != b;
            return true;
        }
        return false;
    }
    ((ShaderLexicalTokenPredicate *)&reader)->IsSpecialToken(node->text);
    text = node->text;
    def = FindDefinition(text);
    if (def != NULL) {
    again:
        last = FindDefinition(def->value);
        while (last != NULL) {
            def = last;
            goto again;
        }
    }
    value = def != NULL ? def->value : text;
    if (value != NULL && IsNumericToken(value)) {
        *result = NuAToI(value);
        return true;
    }
    return false;
}

/* The uniforms (kind 4 and 5) the source uses, as #defines and declarations. */
void ShaderCompilerDictionary::EmitProgram(ShaderCompilerBufferAllocator *out) {
    char reg[64];
    char array[64];
    int i;
    ShaderSourceNode *n;
    const char *name;
    const char *shared;
    const char *colon;
    const char *semantic;
    const char *type_name;
    PCSHADERSEMANTIC *found;

    for (i = 0; i < definition_count; i++) {
        n = definitions[i];
        if (n->kind == 5 || (n->kind == 4 && n->uses > 0 && FindDefinition(n->name) == NULL)) {
            name = RenderASTName(n);
            out->AppendText("#define ");
            out->AppendText(name);
            out->AppendText("\r\n");
            AddDefinition(name, 0, 0);
            if (n->type != 14) {
                if (shared_uniforms && n->kind == 5) {
                    shared = "shared ";
                } else {
                    shared = "";
                }
                if (n->array_size >= 0) {
                    sprintf(array, "[%d] ", n->array_size);
                } else {
                    array[0] = 0;
                }
                if (register_semantics) {
                    colon = ": ";
                    semantic = n->SemanticName();
                } else {
                    colon = "";
                    semantic = "";
                }
                if (n->semantic == 0 && (found = ShaderManagerFindSemanticByName(n->name)) != NULL && found->unknown_10 >= 0 &&
                    (profile_a == 4 || profile_a == 5)) {
                    sprintf(reg, register_format, found->unknown_10);
                } else {
                    reg[0] = 0;
                }
                type_name = shader_type_names[n->type];
                out->AppendText(shared);
                out->AppendText("uniform ");
                out->AppendText(type_name);
                out->AppendText(" ");
                out->AppendText(n->name);
                out->AppendText(array);
                out->AppendText(colon);
                out->AppendText(semantic);
                out->AppendText(reg);
                out->AppendText(";\r\n");
            }
        }
    }
}

/* The vertex shader's input structure. */
void ShaderCompilerDictionary::EmitVertexInput(ShaderCompilerBufferAllocator *out) {
    char array[64];
    int i;
    ShaderSourceNode *n;
    const char *name;

    out->AppendText("struct VertexInput { \r\n");
    for (i = 0; i < definition_count; i++) {
        n = definitions[i];
        if (n->kind == 3 && n->uses > 0) {
            if (n->array_size >= 0) {
                sprintf(array, "[%d] ", n->array_size);
            } else {
                array[0] = 0;
            }
            name = RenderASTName(n);
            out->AppendText("\t#define ");
            out->AppendText(name);
            out->AppendText("\r\n");
            AddDefinition(name, 0, 0);
            name = shader_type_names[n->type];
            out->AppendText("\t");
            out->AppendText(name);
            out->AppendText(" ");
            out->AppendText(n->name);
            out->AppendText(array);
            out->AppendText(": ");
            out->AppendText(n->SemanticName());
            out->AppendText(";\r\n");
        }
    }
    out->AppendText("};\r\n");
}

void ShaderCompilerDictionary::EmitType(ShaderCompilerBufferAllocator *out) {
    int i;
    ShaderSourceNode *n;
    const char *name;

    for (i = 0; i < definition_count; i++) {
        n = definitions[i];
        if (n->kind == 0 && n->uses > 0) {
            name = RenderASTName(n);
            out->AppendText("#define ");
            out->AppendText(name);
            out->AppendText("\r\n");
            AddDefinition(name, 0, 0);
            out->AppendText(shader_type_names[n->type]);
            out->AppendText(" ");
            out->AppendText(n->name);
            out->AppendText(";\r\n");
        }
    }
}

void ShaderCompilerDictionary::EmitRegister(ShaderCompilerBufferAllocator *out) {
    int i;
    ShaderSourceNode *n;
    const char *name;

    for (i = 0; i < definition_count; i++) {
        n = definitions[i];
        if (n->kind == 1 && n->uses > 0) {
            name = RenderASTName(n);
            out->AppendText("#define ");
            out->AppendText(name);
            out->AppendText("\r\n");
            AddDefinition(name, 0, 0);
            out->AppendText(shader_type_names[n->type]);
            out->AppendText(" ");
            out->AppendText(n->name);
            if (n->semantic != 1) {
                out->AppendText(":");
                out->AppendText(n->SemanticName());
            }
            out->AppendText(";\r\n");
        }
    }
}

/* Walks the parsed nodes: #define and #if are worked out, text and declarations written to
 * `out`. */
void ShaderCompilerDictionary::Expand(ShaderNode *nodes, ShaderCompilerBufferAllocator *out) {
    ShaderCompilerBufferAllocator *saved;
    saved = output;
    ShaderNode *n;
    int result;
    ShaderMacroDefinition *def;
    ShaderSourceNode *ast;
    const char *name;
    const char *value;
    int depth;

    output = out;
    if (nodes != NULL) {
        for (n = nodes;;) {
            switch (n->kind) {
                case SHNODE_BRANCH: {
                    ShaderNodeBranch *b = (ShaderNodeBranch *)n;

                    if (!EvaluateCondition(b->condition, &result) || result == 0) {
                        if (b->if_false != NULL) {
                            Expand(b->if_false, out);
                        }
                    } else {
                        Expand(b->if_true, out);
                    }
                    break;
                }
                case SHNODE_DEFINE: {
                    ShaderNodeDefine *d = (ShaderNodeDefine *)n;

                    AddDefinition(d->name, d->value, 0);
                    if (!hide_definitions && out != NULL) {
                        value = d->value ? d->value : "";
                        out->AppendText("#define ");
                        out->AppendText(d->name);
                        out->AppendText(" ");
                        out->AppendText(value);
                        out->AppendText("\r\n");
                    }
                    break;
                }
                case SHNODE_UNDEF:
                    if (out != NULL) {
                        out->AppendText("#undef ");
                        out->AppendText(((ShaderNodeUndef *)n)->name);
                        out->AppendText("\r\n");
                    }
                    break;
                case SHNODE_DECLARE: {
                    ShaderNodeDeclare *d = (ShaderNodeDeclare *)n;

                    if (FindASTExact(d->name, d->var_kind) == NULL) {
                        char *copy_name = ArenaCopyString(d->name, &arena_b);
                        char *copy_sem;

                        if (d->semantic != NULL) {
                            copy_sem = ArenaCopyString(d->semantic, &arena_b);
                        } else {
                            copy_sem = NULL;
                        }
                        ShaderSourceNode *fresh = new (arena_b)
                            ShaderSourceNode(d->var_kind, d->type, d->array_size, copy_name, d->semantic_id, copy_sem, d->unknown_20);

                        AddASTDefinition(fresh);
                    }
                    break;
                }
                case SHNODE_USE: {
                    ShaderNodeUse *u = (ShaderNodeUse *)n;

                    name = u->name;
                    for (depth = u->depth; depth > 0; depth--) {
                        def = FindDefinition(name);
                        name = def->value;
                    }
                    ast = FindASTExact(name, u->flags);
                    if (ast == NULL && u->flags == 4) {
                        ast = FindASTExact(name, 5);
                    }
                    if (ast != NULL) {
                        ast->uses++;
                        const char *rendered = RenderASTName(ast);
                        AddDefinition(rendered, 0, 0);
                    }
                    break;
                }
                case SHNODE_SHOW:
                    hide_definitions = ((ShaderNodeShow *)n)->show == 0;
                    break;
                case SHNODE_EMIT:
                    if (out != NULL) {
                        if (((ShaderNodeEmit *)n)->flags == 4) {
                            EmitProgram(out);
                        } else if (((ShaderNodeEmit *)n)->flags == 3) {
                            EmitVertexInput(out);
                        } else if (((ShaderNodeEmit *)n)->flags == 2) {
                            EmitAttribute(out);
                        } else if (((ShaderNodeEmit *)n)->flags == 0) {
                            EmitType(out);
                        } else if (((ShaderNodeEmit *)n)->flags == 1) {
                            EmitRegister(out);
                        }
                    }
                    break;
                case SHNODE_TEXT:
                    if (out != NULL) {
                        out->AppendBytes(((ShaderNodeText *)n)->text, ((ShaderNodeText *)n)->length);
                    }
                    break;
            }
            n = n->next;
            if (n == NULL) {
                break;
            }
        }
    }
    output = saved;
}

/* The whole of the generated declarations: #defines, the uniforms, the vertex input, the
 * attributes, the fragment output and the type and register definitions. */
void ShaderCompilerDictionary::EmitDeclarations(ShaderCompilerBufferAllocator *out) {
    int i;
    ShaderMacroDefinition *def;
    const char *value;

    for (i = 0; i < program_count; i++) {
        def = programs[i];
        value = def->value ? def->value : "";
        out->AppendText("#define ");
        out->AppendText(def->name);
        out->AppendText(" ");
        out->AppendText(value);
        out->AppendText("\r\n");
    }
    EmitProgram(out);
    EmitVertexInput(out);
    EmitAttribute(out);
    out->AppendText("struct FragmentOutput {\r\n");
    out->AppendText("\tfloat4 color[RENDER_TARGET_COUNT_VAR]\t:COLOR0;\r\n");
    out->AppendText("};\r\n");
    out->AppendText("VertexInput vin;\r\n");
    out->AppendText("VertexOutput vout;\r\n");
    out->AppendText("FragmentOutput fout;\r\n");
    EmitType(out);
    EmitRegister(out);
}

/* The vertex shader's output structure: position, colours, fog and the texture coordinate
 * registers the variables are packed into. */
void ShaderCompilerDictionary::EmitAttribute(ShaderCompilerBufferAllocator *out) {
    int slots[16] = {0};
    const char *texcoord[16];
    const char *floats[4];
    int colour;
    int count;
    bool wrapped;
    int i;
    int j;
    int slot;
    int regs;
    ShaderSourceNode *n;
    const char *name;
    const char *tname;

    colour = 0;
    count = 0;
    wrapped = false;
    texcoord[0] = "texcoord0";
    texcoord[1] = "texcoord1";
    texcoord[2] = "texcoord2";
    texcoord[3] = "texcoord3";
    texcoord[4] = "texcoord4";
    texcoord[5] = "texcoord5";
    texcoord[6] = "texcoord6";
    texcoord[7] = "texcoord7";
    texcoord[8] = "texcoord8";
    texcoord[9] = "texcoord9";
    texcoord[10] = "texcoord10";
    texcoord[11] = "texcoord11";
    texcoord[12] = "texcoord12";
    texcoord[13] = "texcoord13";
    texcoord[14] = "texcoord14";
    texcoord[15] = "texcoord15";
    out->AppendText("struct VertexOutput { \r\n");
    for (i = 0; i < definition_count; i++) {
        n = definitions[i];
        if (n->kind != 2 || n->uses <= 0) {
            continue;
        }
        name = RenderASTName(n);
        out->AppendText("\t#define ");
        out->AppendText(name);
        out->AppendText("\r\n");
        AddDefinition(name, 0, 0);
        switch (n->semantic) {
            case 0xb:
                out->AppendText("\t#define ");
                out->AppendText(n->name);
                out->AppendText(" vout._");
                out->AppendText(n->name);
                out->AppendText("\r\n");
                out->AppendText("\tfloat _");
                out->AppendText(n->name);
                out->AppendText(": FOG;\r\n");
                AddDefinition(n->name, n->name, 0);
                count++;
                break;
            case 8:
                if (colour < profile_c) {
                    out->AppendText("\t#define ");
                    out->AppendText(n->name);
                    out->AppendText(" vout._");
                    out->AppendText(n->name);
                    out->AppendText("\r\n");
                    tname = shader_type_names[n->type];
                    out->AppendText("\t");
                    out->AppendText(tname);
                    out->AppendText(" _");
                    out->AppendText(n->name);
                    out->AppendText(": COLOR");
                    out->AppendInt(colour);
                    colour++;
                    out->AppendText(";\r\n");
                    AddDefinition(n->name, n->name, 0);
                    count++;
                    continue;
                }
                goto texcoord_x;
            case 0xc:
            texcoord_x:
                slot = -1;
                for (j = 0; j < profile_b; j++) {
                    if (slots[j] == 0) {
                        slots[j] += shader_type_order[n->type];
                        count++;
                        slot = j;
                        break;
                    }
                }
                regs = shader_type_order[n->type];
                out->AppendText("\t#define ");
                out->AppendText(n->name);
                out->AppendText(" vout.");
                out->AppendText(texcoord[slot]);
                out->AppendText(ShaderRegisterComponents(slots[slot] - regs, regs));
                out->AppendText("\r\n");
                AddDefinition(n->name, n->name, 0);
                continue;
            case 2:
                out->AppendText("\t#define ");
                out->AppendText(n->name);
                out->AppendText(" vout._");
                out->AppendText(n->name);
                out->AppendText("\r\n");
                out->AppendText("\tfloat4 _");
                out->AppendText(n->name);
                out->AppendText(": POSITION;\r\n");
                AddDefinition(n->name, n->name, 0);
                count++;
                continue;
            case 4:
                out->AppendText("\t#define ");
                out->AppendText(n->name);
                out->AppendText(" vout._");
                out->AppendText(n->name);
                out->AppendText("\r\n");
                out->AppendText("\tfloat4 _");
                out->AppendText(n->name);
                out->AppendText(": VPOS;\r\n");
                AddDefinition(n->name, n->name, 0);
                continue;
            default:
                continue;
        }
    }
    for (i = 0; i < definition_count; i++) {
        n = definitions[i];
        if (n->kind == 2 && n->uses > 0 && n->semantic == 1) {
            int slot = -1;
            if (!wrapped) {
                for (j = 0; j < profile_b; j++) {
                    if (slots[j] == 0) {
                        slots[j] += shader_type_order[n->type];
                        count++;
                        slot = j;
                        if (j != -1) {
                            wrapped = false;
                            if (count < 0xb) {
                                goto check_slot;
                            }
                        }
                        break;
                    }
                }
                wrapped = true;
            }
        check_slot:
            if (slot == -1) {
                for (j = 0; j < 16; j++) {
                    if (4 - slots[j] >= shader_type_order[n->type]) {
                        slots[j] += shader_type_order[n->type];
                        slot = j;
                        break;
                    }
                }
            }
            regs = shader_type_order[n->type];
            out->AppendText("\t#define ");
            out->AppendText(n->name);
            out->AppendText(" vout.");
            out->AppendText(texcoord[slot]);
            out->AppendText(ShaderRegisterComponents(slots[slot] - regs, regs));
            out->AppendText("\r\n");
            AddDefinition(n->name, texcoord[slot], 0);
        }
    }
    floats[0] = "float1";
    floats[1] = "float2";
    floats[2] = "float3";
    floats[3] = "float4";
    for (i = 0; i < 16; i++) {
        if (slots[i] > 0) {
            out->AppendText("\t");
            out->AppendText(floats[slots[i] - 1]);
            out->AppendText(" texcoord");
            out->AppendInt(i);
            out->AppendText(": TEXCOORD");
            out->AppendInt(i);
            out->AppendText(";\r\n");
        }
    }
    out->AppendText("};\r\n");
}
