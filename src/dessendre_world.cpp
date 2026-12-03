// dessendre_world.cpp — the house as Dessendre sees it (engine/world.h): where the visitor arrives, what the
// house is made of, what it reads, and the few verbs that are its own. Everything about the place is in
// the other files; this one only hands it to the engine.
#include "builders.h"
#include "siphon.h"
#include <cstring>

void prepareCuratorScene(const MeshBuilder& mesh);
void stepCurator(float dt, const DynState& st);

// ---------------------------------------------------------------- the house's own verbs
static void candleToggle(Host& host){
    for (Candle& c : g_house.candles){ c.lit = !c.lit; host.setLightBase(c.light, c.lit ? 0.9f : 0.f); if (c.lit) host.bell(); }
    const bool lit = !g_house.candles.empty() && g_house.candles[0].lit;
    host.toast(lit ? "The candle is lit." : "The candle is out.");
    for (Interact& it : theWorld().inters) if (it.type == AC_CUSTOM && it.arg == HA_CANDLE) it.label = lit ? "<b>E</b> &nbsp;·&nbsp; Snuff the candle" : "<b>E</b> &nbsp;·&nbsp; Light the candle";
    host.refreshPrompt();
}
static void pianoTake(Host& host){
    host.sit(SEAT_PIANO);
    static bool remarked = false; if (!remarked){ remarked = true; host.say(host.line("piano", ""), true); }
}
void houseAction(int arg, Host& host){
    if (arg >= HA_SIT_FIRST && arg < HA_SIT_FIRST + 7){ host.sit(arg - HA_SIT_FIRST + 1); return; }
    switch (arg){
        case HA_CANDLE: candleToggle(host); break;
        case HA_PIANO: pianoTake(host); break;
        case HA_PORTRAIT: { const char* l = host.line("portrait", ""); if (*l) host.say(l, true); break; }
        case HA_LUA: host.pageTurn(); host.openPanel("rune-journal"); break;
        case HA_SIPHON: siphonAction(false,host); break;
        case HA_SIPHON_TAP: siphonAction(true,host); break;
        case HA_SLATRON: host.openPanel("slatron-workbench"); break;
        default: break;
    }
}
void houseSeatKey(int seatId, int digit, Host& host){
    static const int NOTES[8] = {60, 62, 64, 65, 67, 69, 71, 72};
    if (seatId == SEAT_PIANO && digit >= 1 && digit <= 8) host.pianoNote(NOTES[digit - 1]);
}

// ---------------------------------------------------------------- what the visitor walks on
const char* footstepAt(float x, float z, int zone){
    const float ax = std::fabs(x);
    if ((ax <= 6.5f && z >= EZ1 && z <= 6.0f) ||
        (ax <= 1.8f && z > 6.0f && z <= 6.9f)) return "stone";    // terrace and stairs
    if (ax <= 0.75f && z > FZ1 && z < EZ1) return "marble";        // the hard front-door sill

    // Rugs use the same footprints as the quads in build_static, not the room's expanded zone.
    switch (zone){
        case 1:
            return ((ax <= 0.7f && z >= FZ0 && z <= FZ1) ||
                    (x >= -3.45f && x <= -.98f && z >= 0.35f && z <= 2.65f)) ? "carpet" : "marble";
        case 2:
            return (x >= SX0 + 1.f && x <= SX1 - 1.f && z >= SZ0 + 0.9f && z <= SZ1 - 0.6f) ? "carpet" : "wood";
        case 3: return "wood";
        case 4:
            return (ax <= 1.3f && z >= LZ0 + 1.02f && z <= LZ1 - 0.98f) ? "carpet" : "wood";
        default: return campFootstepAt(x, z);
    }
}

// ---------------------------------------------------------------- init: materials, content, the contract's lists
static bool houseInit(const char* assetRoot){
    atelierMaterialsRegister(assetRoot);
    if (!atelierWorldInit(assetRoot) || !siphonInit(assetRoot)) return false;
    World& w = theWorld();
    // the library: the keeper's writing, exactly as the shelves list it
    w.entries = g_content.entries;
    w.readEntries.assign(w.entries.size(), false);
    // the exhibits: the Salon's objects, from the honours' front matter; the documents' images by id
    std::map<std::string, std::string> images;
    { J docs; std::string root(assetRoot); if (root.empty() || root.back() != '/') root += '/';
      if (jsonParseFile(root + "docs/manifest.json", docs)) if (const J* ds = docs.find("documents")) for (auto& d : ds->a) images[d.strOr("id", "")] = std::string("/assets/") + d.strOr("image", ""); }
    w.exhibits.clear();
    for (const Honour& H : g_content.honours){
        Exhibit E; E.id = H.id; E.title = H.title;
        E.subtitle = !H.plateSub.empty() ? H.plateSub : H.institution + (H.field.empty() ? "" : " · " + H.field);
        E.caption = H.plate; E.md = H.body; E.image = images.count(H.id) ? images[H.id] : "";
        if (!H.link.empty()){
            const char* label = H.kind == "cv" ? "Open the résumé (PDF)"
                              : H.kind == "publication" ? "The paper (DOI)" : "Open";
            E.links.push_back({label, H.link});
        }
        if (H.kind == "degree") E.speak = H.plate + ". " + E.subtitle + ".";
        else if (H.kind == "cv") E.lineKey = "cv_link";
        else if (H.link.size()) E.lineKey = "doi_link";
        w.exhibits.push_back(E);
    }
    // the Curator: his brief, his lines, his tray, his questions — all from curator.md
    std::string why;
    if (!personaParse(g_content.curatorPrompt, w.persona, &why)) printf("atelier: curator.md: %s\n", why.c_str());
    w.persona.clerkName = "The Clerk"; w.persona.visitorName = "Visitor"; w.persona.askPlaceholder = "Ask the Curator…"; w.persona.endName = "Justin Woodring";
    return true;
}
static void houseTick(float dt, Host& host){
    static bool first = true;
    if (first){
        first = false;
        if (g_house.candleLight >= 0) host.setLightBase(g_house.candleLight, 0.f);
    }
    siphonTick(dt,host);
}

World& dessendreWorld(){
    static World w = []{
        World w;
        w.id = "atelier"; w.title = "The Atelier — the house of Justin Woodring";
        w.spawn = V3{0.2f, 0.f, 17.2f}; w.spawnYaw = 0.06f;             // by the campfire, facing the house
        w.envHdr = "env/satara_night_2k.hdr";
        w.grade.exposure = 2.0f; w.grade.probeGain = 1.3f; w.grade.skyGain = 0.11f;   // the night sky: the bake saw 0.06; the eye wants the stars
        w.grade.aurora = .67f;
        w.grade.kuwahara = 0.22f; w.grade.grain = 0.018f;  // keep the distant brushwork without smearing the palace's fine edges
        w.grade.moonDir = g_moonDir;
        w.zones = g_zones; w.nZones = g_nZones;
        // The chandelier must not shadow its own light; camp barrels and logs use separate casters.
        for (int i = 0; i < MD_COUNT; i++)
            w.models.push_back({MODEL_DIRS[i], i != MD_CHANDELIER && i != MD_FALLEN_LOG && i != MD_WINE_BARREL});
        w.shelves = {{"notebook", "Camp field notebooks"}, {"journal", "Journals"}, {"research", "Research"}, {"essay", "Essays"}};
        w.init = houseInit; w.buildDynamic = build_dynamic; w.dynReserve = dyn_reserve;
        w.buildStatic = [](MeshBuilder& mb){ build_static(mb); buildLuaJournal(mb); addSiphonLight(); };
        w.prepareActors = prepareCuratorScene; w.stepActors = stepCurator;
        w.buildDetails = build_camp_details;
        w.groundY = groundY; w.zoneAt = zoneAt; w.footstep = footstepAt; w.onAction = houseAction; w.onSeatKey = houseSeatKey; w.tick = houseTick;
        return w;
    }();
    return w;
}
