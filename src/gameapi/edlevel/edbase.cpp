// from matohero src/gameapi/edlevel/edbase.cpp
#include "gameapi/edlevel/edbase.h"

extern "C" {
#include "nu2api/nucore/nufile.h"
}
#include "gameapi/edlevel/edcontrol.h"

/* The editors' base class (gameapi/edlevel/edbase.cpp on the PS2) and the level editor's
 * settings (edsettings.cpp): the helpers the editors write and read their blocks with. A
 * block is its type, a size patched in when it ends, and two spare words. */

int BaseEditor::blockStart[8];

int BaseEditor::blockDepth;

EditorSettings::EditorSettings() {
    Range = 1.0f;
    SnapTerrain = 1;
}

void EditorSettings::AddMenuItems(EDUIMENU *menu) {
    eduiMenuAddItem(
        menu, eduiItemSliderCreate((unsigned int)&Range, &EdLevelAttr, 0, cbEdLevelSetSliderFloat, 1.0f, 50.0f, Range, "Cursor Radius"));
    eduiMenuAddItem(menu,
                    eduiItemCheckCreate((unsigned int)&SnapTerrain, &EdLevelAttr, SnapTerrain, 0, cbEdLevelToggleInt, "Snap Terrain"));
    edui_last_item->highlight = SnapTerrain;
}

void EditorSettings::Serialise(EdStream &Stream) {
    Stream.Serialise(Range);
    Stream.Serialise(SnapTerrain);
}

void BaseEditor::Initialise(VARIPTR &mem, VARIPTR &end, int editmode) {
    EditMode = editmode;
}

void BaseEditor::WriteBeginBlock(NUFILE fh, int type) {
    blockStart[blockDepth++] = NuFilePos(fh);
    NuFileWriteInt(fh, type);
    NuFileWriteInt(fh, 0);
    NuFileWriteInt(fh, 0);
    NuFileWriteInt(fh, 0);
}

void BaseEditor::WriteEndBlock(NUFILE fh) {
    int pos;

    blockDepth--;
    NuFileAlign(fh, 0xf);
    pos = NuFilePos(fh);
    NuFileSeek(fh, blockStart[blockDepth] + 4, 0);
    NuFileWriteInt(fh, pos - blockStart[blockDepth]);
    NuFileSeek(fh, pos, 0);
}

void BaseEditor::WriteMetaData(NUFILE fh, int size, int count, int exdata) {
    NuFileWriteInt(fh, 1);
    NuFileWriteInt(fh, size);
    NuFileWriteInt(fh, count);
    NuFileWriteInt(fh, exdata);
}

void BaseEditor::ReadBuffer(void **buf, void *data, int size) {
    if (EditMode) {
        memcpy(*buf, data, size);
    } else {
        *buf = data;
    }
}
