// from matohero src/nu2api/nu3d/pc/shader_buffer_allocator.cpp
#include <stdio.h>
#include <string.h>

#include "nu2api/nu3d/nushader.h"

/* The shader builder's allocators (names after opensagadev/saga-pc's
 * shader_buffer_allocator.cpp, written from our own assembly). */

VirtualStackAllocator::VirtualStackAllocator(void) {
    owned = false;
    top = NULL;
    base = NULL;
    end = NULL;
}

VirtualStackAllocator::~VirtualStackAllocator(void) {
    if (owned && base) {
        delete base;
    }
}

void VirtualStackAllocator::Reset(char *block, int size) {
    if (owned && base) {
        delete base;
    }
    top = block;
    base = block;
    owned = false;
    end = block + size;
}

VirtualStackAllocator::VirtualStackAllocator(char *block, int size) {
    top = block;
    base = block;
    owned = false;
    end = block + size;
}

VirtualStackAllocator::VirtualStackAllocator(VirtualStackAllocator &parent, int size) {
    char *start;
    char *stop;

    owned = false;
    top = NULL;
    base = NULL;
    end = NULL;
    start = parent.top;
    stop = start + size;
    parent.top = stop;
    if (owned && base) {
        delete base;
    }
    top = start;
    base = start;
    end = stop;
    owned = false;
}

ShaderCompilerBufferAllocator::ShaderCompilerBufferAllocator(int size, bool owns) {
    buffer = new char[size];
    capacity = size;
    owned = owns;
    length = 0;
}

ShaderCompilerBufferAllocator::ShaderCompilerBufferAllocator(VirtualStackAllocator &parent, int size) {
    char *start = parent.top;

    parent.top = start + size;
    buffer = start;
    capacity = size;
    length = 0;
    owned = false;
}

ShaderCompilerBufferAllocator::~ShaderCompilerBufferAllocator(void) {
    if (buffer && owned) {
        delete buffer;
        buffer = NULL;
    }
}

void ShaderCompilerBufferAllocator::Resize(int size) {
    char *fresh = new char[size];
    int n = length < size ? length : size;

    memcpy(fresh, buffer, n);
    delete buffer;
    buffer = fresh;
    capacity = size;
    if (length > size) {
        length = size;
    }
}

void ShaderCompilerBufferAllocator::AppendBytes(const char *data, int n) {
    int total = length + n;

    if (total > capacity) {
        Resize(total * 3 / 2);
    }
    strncpy(buffer + length, data, n);
    length += n;
}

void ShaderCompilerBufferAllocator::WriteBytes(int offset, const char *data, int n) {
    memcpy(buffer + offset, data, n);
}

void ShaderCompilerBufferAllocator::AppendText(const char *text) {
    int n = (int)strlen(text);
    int total = length + n;

    if (total > capacity) {
        Resize(total * 3 / 2);
    }
    strncpy(buffer + length, text, n);
    length += n;
}

void ShaderCompilerBufferAllocator::AppendInt(int value) {
    char text[64];

    sprintf(text, "%d", value);
    AppendText(text);
}
