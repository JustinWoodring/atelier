#pragma once
#include "world.h"

bool siphonInit(const char* assetRoot);
void buildSiphon(MeshBuilder& mb, V3 table);
void addSiphonLight();
void siphonAction(bool tap, Host& host);
void siphonTick(float dt, Host& host);
void drawSiphon(MeshBuilder& mb, float t, const DynState& st);
void drawSiphonEffects(MeshBuilder& mb, float t, float yaw, const DynState& st);
