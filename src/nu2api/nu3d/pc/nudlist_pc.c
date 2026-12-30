// from matohero src/nu2api/nu3d/pc/nudlist_pc.c
#include "nu2api/nu3d/nudlist.h"

#include "nu2api/nucore/nuthread.h"
#include "nu2api/nucore/numem.h"

#include <string.h>

/* PC counterpart of the PS2's nu3d/ps2/nudlistPS2.c (file name ours). */

VARIPTR *display_list_buffer;

VARIPTR display_list_buffer_end;

/* The PC's own item buffer and its end (names ours). */
VARIPTR render_buffer;

VARIPTR render_buffer_end;

void NuEmptyFolded(void);
NUDISPLAYLISTITEMFN DisplayListFnTable[40] = {
    (NUDISPLAYLISTITEMFN)NuEmptyFolded,
    NULL,
    (NUDISPLAYLISTITEMFN)NuEmptyFolded,
    (NUDISPLAYLISTITEMFN)NuEmptyFolded,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    (NUDISPLAYLISTITEMFN)NuEmptyFolded,
    (NUDISPLAYLISTITEMFN)NuEmptyFolded,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    (NUDISPLAYLISTITEMFN)NuEmptyFolded,
    (NUDISPLAYLISTITEMFN)NuEmptyFolded,
    NULL,
    NULL,
    NULL,
    (NUDISPLAYLISTITEMFN)NuEmptyFolded,
    (NUDISPLAYLISTITEMFN)NuEmptyFolded,
    (NUDISPLAYLISTITEMFN)NuEmptyFolded,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    (NUDISPLAYLISTITEMFN)NuEmptyFolded,
    NULL,
    (NUDISPLAYLISTITEMFN)NuEmptyFolded,
};

/* Resets the scene's material items to their unclipped type. On PC the two types share
 * the value 0x82, so the test and the store look redundant. */
void NuDisplaySceneAddPS(NUDISPLAYSCENE *ds) {
    int i;
    NUDISPLAYLISTITEM *item;

    for (i = 0; i < ds->nitems; i++) {
        item = &ds->items[i];
        if (item->type == 0x82) {
            item->type = 0x82;
        }
    }
}

/* Runs a display list with the PC handlers (name ours). */
void DisplayListExecutePS(NUDISPLAYLISTITEM *item) {
    NuDisplayListExecute(item, DisplayListFnTable);
}

/* PC: links items into the PC's own render buffer rather than the caller's. */
void NuDisplayListInit(VARIPTR *buff, VARIPTR buffend) {
    global_dlist_manager.dlist_2d.first = &global_dlist_manager.dlist_2d_first;
    DisplayListCreateDynMtlList(buff, buffend);
    display_list_buffer = &render_buffer;
    display_list_buffer_end = render_buffer_end;
    global_dlist_manager.loading_critical_section = NuThreadCreateCriticalSection();
}

/* Also NuDisplayListAddTexture, AddMicrocode and AddLightState (see nudlist.h). */
void NuDisplayListAddClut(NUDISPLAYLISTITEM *item, int tid) {
    item->type = 0x87;
    item->next = NULL;
    item->id = 0;
}

void NuDisplayListAddMaterialState(NUDISPLAYLISTITEM *item, NUMTL *mtl) {
    item->type = 0x80;
    item->next = mtl;
    item->id = 3;
}

/* Appends a call item and a jump back to the dynamic geometry to a material's list.
 * Without a call address the data follows in the buffer, which is returned. */
VARIPTR *NuDisplayListLinkItem(NUDISPLAYLIST *dl, unsigned char type, void *call_addr) {
    VARIPTR *buff;

    display_list_buffer->intaddr = (display_list_buffer->intaddr + 15) & ~15;
    buff = display_list_buffer;
    dl->mtl_last->next = buff->item;
    buff->item->type = type;
    buff->item->id = 3;
    if (call_addr != NULL) {
        buff->item->next = call_addr;
    } else {
        buff->item->next = buff->item + 2;
    }
    buff->item[1].type = 0x8d;
    buff->item[1].id = 1;
    buff->item[1].next = dl->dyn_geom + 1;
    dl->mtl_last = buff->item + 1;
    buff->intaddr = buff->intaddr + 0x20;
    return call_addr != NULL ? NULL : buff;
}

/* Appends room for n items to a material's list, then a jump back to the dynamic
 * geometry. */
VARIPTR *NuDisplayListLinkItems(NUDISPLAYLIST *dlist, int n) {
    VARIPTR *buff;

    display_list_buffer->intaddr = (display_list_buffer->intaddr + 15) & ~15;
    buff = display_list_buffer;
    dlist->mtl_last->next = buff->item;
    dlist->add_item = buff->item;
    buff->item += n;
    buff->item->type = 0x8d;
    buff->item->id = 1;
    buff->item->next = dlist->dyn_geom + 1;
    dlist->mtl_last = buff->item;
    buff->intaddr += 0x10;
    return buff;
}

void *DisplayListCreateRigidSkinTransformPS(VARIPTR *buff, NUMTX *mtx) {
    NUMTX *rv;

    buff->intaddr = (buff->intaddr + 3) & ~3;
    rv = buff->mtx44;
    *rv = *mtx;
    buff->intaddr += sizeof(NUMTX);
    return rv;
}

/* Copies the matrices a skinned geometry uses (its index list at +8, ended by 0xff, at
 * most 8) after a count, and returns where they start. The bytes are read as
 * skingeom[mtxix + 8]: MSVC turns that into a pointer and recomputes the index from it,
 * as the original does (a pointer local for the list compiled differently). */
void *DisplayListCreateSkinTransformPS(VARIPTR *buff, NUMTX *mtx, DEFORMERWEIGHTSARRAY *blend, void *skingeom, void **geom,
                                       void *return_item) {
    VARIPTR skhdr;
    int mtxix;
    VARIPTR start;

    start = *buff;
    *geom = skingeom;
    skhdr = *buff;
    buff->intaddr += 4;
    *skhdr.s32 = 0;
    for (mtxix = 0; ((unsigned char *)skingeom)[mtxix + 8] != 0xff && mtxix < 8; mtxix++) {
        *buff->mtx44 = mtx[((unsigned char *)skingeom)[mtxix + 8]];
        buff->intaddr += sizeof(NUMTX);
        (*skhdr.s32)++;
    }
    return start.voidptr;
}

/* The two halves of the PC's item buffer, the bytes used of the current half, the most
 * ever used, the size of a half and which half is current (names ours). */
unsigned int render_buffer_a;

unsigned int render_buffer_used;

unsigned int render_buffer_peak;

static unsigned int render_buffer_b;

unsigned int render_buffer_size;

int render_buffer_current;

/* Points the item buffer at the current half, 16-byte aligned (name ours). */
static void RenderBufferSelect(void) {
    switch (render_buffer_current) {
        case 0:
            render_buffer.intaddr = render_buffer_a;
            render_buffer_end.intaddr = render_buffer_a + render_buffer_size;
            break;
        case 1:
            render_buffer.intaddr = render_buffer_b;
            render_buffer_end.intaddr = render_buffer_b + render_buffer_size;
            break;
    }
    if ((render_buffer.intaddr & 0xf) != 0) {
        render_buffer.intaddr = (render_buffer.intaddr + 0xf) & 0xfffffff0;
    }
}

/* End of the frame's items: records how much of the half was used (hanging if it overran)
 * and flips to the other half (name ours). */
void RenderBufferSwap(void) {
    switch (render_buffer_current) {
        case 0:
            render_buffer_used = (unsigned int)(render_buffer.intaddr - render_buffer_a);
            break;
        case 1:
            render_buffer_used = (unsigned int)(render_buffer.intaddr - render_buffer_b);
            break;
    }
    if (render_buffer_used > render_buffer_peak) {
        render_buffer_peak = render_buffer_used;
    }
    if (render_buffer_used > render_buffer_size) {
        for (;;) {
        }
    }
    render_buffer_current = (render_buffer_current + 1) % 2;
    RenderBufferSelect();
}

/* Makes the two halves of the item buffer (from buff when it is given, 32-byte aligned, else
 * from the heap), clears them and selects the first (name ours). */
void NuRndrStreamInit(int streambuffersize, VARIPTR *buff) {
    unsigned int b;

    if (buff == NULL) {
        render_buffer_a = (unsigned int)NuMemAllocFn(streambuffersize, ".\\pc\\nustream.c", 0x6a);
        b = (unsigned int)NuMemAllocFn(streambuffersize, ".\\pc\\nustream.c", 0x6b);
    } else {
        render_buffer_a = (buff->intaddr + 0x1f) & ~0x1f;
        b = (render_buffer_a + streambuffersize + 0x1f) & ~0x1f;
        buff->intaddr = ((render_buffer_a + streambuffersize + 0x1f) & ~0x1f) + streambuffersize;
    }
    memset((void *)render_buffer_a, 0, streambuffersize);
    memset((void *)(render_buffer_b = b), 0, streambuffersize);
    render_buffer_size = streambuffersize;
    render_buffer_current = 0;
    RenderBufferSelect();
}
