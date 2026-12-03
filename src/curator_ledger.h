#pragma once
#include <dessendre/dessendre.h>

void buildCuratorLedger(MeshBuilder& dst);

// Progress is normalized: 0 rests on the west stack, 1 on the east stack.
// Draw the leaf even when the Curator is away; the book stays on the desk.
void drawCuratorLedgerPage(MeshBuilder& dst, float progress);
V3 curatorLedgerGrip(float progress);
