// atelier/world.h — the house (Foyer, Salon d'honneur, Atelier, Library), its terrace and camp, and
// everything a visitor can touch. Built on Dessendre (engine/world.h): fills one World and keeps only what
// is its own. Knows nothing of GL, the DOM or emscripten.
#pragma once
#include <dessendre/dessendre.h>
#include "content.h"
#include <string>
#include <vector>

// the house's own verbs, handed to houseAction through AC_CUSTOM
enum HouseAct : int { HA_CANDLE = 1, HA_PIANO, HA_PORTRAIT, HA_LUA, HA_SIPHON, HA_SIPHON_TAP, HA_SLATRON, HA_SIT_FIRST = 100 };
inline constexpr int SEAT_PIANO = 0;        // the named seat at the keys (World::seats)

struct Candle { V3 pos; bool lit; int light; };
struct PlateRect { float u0, v0, u1, v1; };
struct Painting { std::string id, title, artist, year; int mat; };
// what the house keeps beyond the contract
struct House { std::vector<Candle> candles; int candleLight = -1; V3 curatorFire{0,0,0}, curatorDesk{0,0,0}; std::vector<Painting> paintings; };
extern House g_house;

enum ModelId : int {
    MD_CLOCK, MD_CHAIR_GOTHIC, MD_CHAIR_ARM, MD_CHAIR_GREEN, MD_SOFA, MD_OTTOMAN, MD_CHANDELIER, MD_CONSOLE,
    MD_NIGHTSTAND, MD_TABLE_ROUND, MD_TABLE_SMALL, MD_TABLE_LOW, MD_CABINET, MD_MANTEL_CLOCK, MD_LANTERN, MD_CHESS,
    MD_VASE_BRASS, MD_COMPASS, MD_CANDLEHOLDERS, MD_OIL_LAMP, MD_SIPHON, MD_FALLEN_LOG, MD_WINE_BARREL, MD_COUNT
};
inline constexpr const char* MODEL_DIRS[MD_COUNT] = {
    "vintage_grandfather_clock_01", "WoodenChair_01", "ArmChair_01", "GreenChair_01", "Sofa_01", "Ottoman_01",
    "Chandelier_03", "ClassicConsole_01", "ClassicNightstand_01", "round_wooden_table_01", "small_wooden_table_01",
    "WoodenTable_01", "vintage_cabinet_01", "mantel_clock_01", "wooden_lantern_01", "chess_set", "brass_vase_01",
    "seadogs_compass", "brass_candleholders", "vintage_oil_lamp",
    "belgian_balance_siphon", "dead_tree_trunk_02", "wine_barrel_01" };

extern Content g_content;
extern const V3 g_firePos;          // the campfire's light
extern const V3 g_hearthPos;        // the foyer hearth's light
extern const V3 g_moonDir;          // toward the moon
extern const Zone* const g_zones;   // index 0 is the outdoors
extern const int g_nZones;

inline World& theWorld(){ return dessendreWorld(); }

// registers materials, loads content, plates and paintings: the World's init calls this
bool atelierWorldInit(const char* assetRoot);
void build_static(MeshBuilder& mb);
void build_camp_details(std::vector<DetailGroup>& groups, DetailPass pass);
void buildCampStudy(MeshBuilder& mb);
void buildLuaJournal(MeshBuilder& mb);
V3 campStudyLamp();
void build_dynamic(MeshBuilder& dst, float t, float camYaw, const DynState& st, DynRanges& ranges);
void dyn_reserve();
float groundY(float x, float z);         // the floor under a visitor's feet
int zoneAt(V3 p);                        // 0 = outdoors
const char* footstepAt(float x, float z, int zone);
const char* campFootstepAt(float x, float z);      // the material of the terrain or stepping stone
void houseAction(int arg, Host& host);   // HouseAct
void houseSeatKey(int seatId, int digit, Host& host);
const PlateRect* plateRect(const char* id);
int paintingMat(const char* idPrefix);   // the material of a painting by id, or -1
