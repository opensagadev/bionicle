// from matohero src/gameapi/edlevel/edstream.cpp
#include "gameapi/edlevel/edbase.h"

extern "C" {
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nustring.h"
}

/* The level editor's streams (gameapi/edlevel/edstream.cpp on the PS2): the base classes'
 * string serialisers and the file streams. A file is a tree of blocks: a name and a size
 * (patched in by EndBlock) in front of the data. */

EdInputStream::EdInputStream(MemoryBuffer *mem, MemoryBuffer *temp) : EdStream(mem, temp) {
    Direction = 1;
}

int EdInputStream::SerialiseString(char **String, int Size) {
    if (*String) {
        return SerialiseString(*String, Size);
    }
    return SerialiseString(String);
}

int EdInputStream::SerialiseString(char *String, int Size) {
    int len;
    char temp[256];

    SerialiseBuffer(&len, 4, 1);
    if (len > Size) {
        SerialiseBuffer(temp, 1, 256);
        NuStrNCpy(String, temp, Size);
        String[Size - 1] = 0;
        return Size;
    }
    return SerialiseBuffer(String, 1, len);
}

int EdInputStream::SerialiseString(char **String) {
    int len;
    unsigned int Size;
    void *Mem;
    MemoryBuffer *buf;

    SerialiseBuffer(&len, 4, 1);
    buf = this->Mem;
    Size = len;
    Mem = 0;
    if (Size < buf->MemEnd->intaddr - buf->MemPtr->intaddr) {
        buf->MemPtr->intaddr = (buf->MemPtr->intaddr + 15) & ~15;
        Mem = buf->MemPtr->voidptr;
        buf->MemPtr->intaddr += Size;
        memset(Mem, 0, Size);
        buf->Allocated += Size;
        buf->Remaining -= Size;
    }
    *String = (char *)Mem;
    return SerialiseBuffer(Mem, 1, len);
}

int EdOutputStream::SerialiseString(char **String) {
    return SerialiseString(*String, 0);
}

int EdOutputStream::SerialiseString(char **String, int Size) {
    return SerialiseString(*String, 0);
}

int EdOutputStream::SerialiseString(char *String, int Size) {
    int len;
    int bytes;

    len = NuStrLen(String) + 1;
    bytes = SerialiseBuffer(&len, 4, 1);
    return bytes + SerialiseBuffer(String, 1, len);
}

int EdFileInputStream::Eat(int Size, int Count) {
    return NuFileSeek(fh, Size * Count, 1);
}

int EdFileInputStream::SerialiseBuffer(void *Data, int Size, int Count) {
    return NuFileRead(fh, Data, Size * Count);
}

void EdFileInputStream::Open(int FileHandle, int StreamVersion) {
    fh = FileHandle;
    Version = 0;
    if (BeginBlock("StreamInfo")) {
        Serialise(Version);
        EndBlock();
    }
}

char *EdFileInputStream::BeginBlock(const char *name) {
    char *buff;
    int filepos;

    filepos = NuFilePos(fh);
    if (BlockInfo.Size() > 0) {
        ReadBlockInfo *t = BlockInfo.Top();
        if (filepos >= t->start + t->size) {
            return 0;
        }
    }
    if (!NextBlockPending) {
        NextBlock.start = filepos;
        NextBlock.pos = NameBufferPos;
        NextBlockPending = 1;
        SerialiseBuffer(&NextBlock.size, 4, 1);
        buff = &NameBuffer[NameBufferPos];
        SerialiseString(buff, 256 - NameBufferPos);
        NameBufferPos += NuStrLen(buff) + 1;
    } else {
        buff = &NameBuffer[NextBlock.pos];
    }
    if (name && NuStrICmp((char *)name, buff)) {
        return 0;
    }
    BlockInfo.Push(NextBlock);
    NextBlockPending = 0;
    return buff;
}

void EdFileInputStream::EndBlock() {
    ReadBlockInfo blk;

    blk = BlockInfo.Pop();
    if (NuFilePos(fh) != blk.start + blk.size) {
        NuFileSeek(fh, blk.start + blk.size, 0);
    }
    NameBufferPos = blk.pos;
}

int EdFileOutputStream::Eat(int Size, int Count) {
    return 0;
}

int EdFileOutputStream::SerialiseBuffer(void *Data, int Size, int Count) {
    return NuFileWrite(fh, Data, Size * Count);
}

void EdFileOutputStream::Open(int FileHandle, int StreamVersion) {
    fh = FileHandle;
    Version = StreamVersion;
    if (BeginBlock("StreamInfo")) {
        Serialise(Version);
        EndBlock();
    }
}

char *EdFileOutputStream::BeginBlock(const char *name) {
    int start;

    start = NuFilePos(fh);
    BlockStart.Push(start);
    SerialiseBuffer(&start, 4, 1);
    SerialiseString((char *)name, 0);
    return (char *)name;
}

void EdFileOutputStream::EndBlock() {
    int pos;
    int start;

    start = BlockStart.Pop();
    pos = NuFilePos(fh);
    NuFileSeek(fh, start, 0);
    NuFileWriteInt(fh, pos - start);
    NuFileSeek(fh, pos, 0);
}
