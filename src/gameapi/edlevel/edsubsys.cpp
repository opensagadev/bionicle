// from matohero src/gameapi/edlevel/edsubsys.cpp
#include "gameapi/edlevel/edsubsys.h"
#include "gameapi/edlevel/edcontrol.h"

void EdSystem::Reset(VARIPTR &mem, VARIPTR &end) {
    EdSubSystem *sub;

    for (sub = head; sub != NULL; sub = sub->next) {
        sub->Reset(mem, end);
    }
}

void EdSystem::Render() {
    EdSubSystem *sub;

    for (sub = head; sub != NULL; sub = sub->next) {
        sub->Render();
    }
}

void EdSystem::Initalise(VARIPTR &mem, VARIPTR &end, int editmode) {
    EdSubSystem *sub;
    EdSubSystem *link;

    link = &theSpecialObjectManager;
    link->next = NULL;
    link->prev = tail;
    if (tail != NULL) {
        tail->next = link;
    }
    tail = link;
    if (head == NULL) {
        head = link;
    }
    count++;
    for (sub = head; sub != NULL; sub = sub->next) {
        sub->Initialise(mem, end, editmode);
    }
}
