// The engine reads the Atelier through this adapter. Geometry and asset placement live elsewhere.
#include "builders.h"
#include "siphon.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <utility>

void prepareCuratorScene(const MeshBuilder& mesh);
void stepCurator(float dt, const DynState& st);

namespace {

void toggle_candles(Host& host) {
    for (Candle& candle : g_house.candles) {
        candle.lit = !candle.lit;
        host.setLightBase(candle.light, candle.lit ? 0.9f : 0.f);
        if (candle.lit) {
            host.bell();
        }
    }
    const bool candle_is_lit = !g_house.candles.empty() && g_house.candles.front().lit;
    host.toast(candle_is_lit ? "The candle is lit." : "The candle is out.");
    dessendre::set_action_label(theWorld(), host, HA_CANDLE,
                                candle_is_lit ? "<b>E</b> &nbsp;·&nbsp; Snuff the candle"
                                              : "<b>E</b> &nbsp;·&nbsp; Light the candle");
}

void sit_at_piano(Host& host) {
    host.sit(SEAT_PIANO);
    static bool has_introduced_piano = false;
    if (!std::exchange(has_introduced_piano, true)) {
        host.say(host.line("piano", ""), true);
    }
}

} // namespace

void houseAction(int action_id, Host& host) {
    if (action_id >= HA_SIT_FIRST && action_id < HA_SIT_FIRST + 7) {
        host.sit(action_id - HA_SIT_FIRST + 1);
        return;
    }
    switch (action_id) {
    case HA_CANDLE:
        toggle_candles(host);
        break;
    case HA_PIANO:
        sit_at_piano(host);
        break;
    case HA_PORTRAIT:
        if (const char* portrait_line = host.line("portrait", ""); *portrait_line) {
            host.say(portrait_line, true);
        }
        break;
    case HA_LUA:
        host.pageTurn();
        host.openPanel("rune-journal");
        break;
    case HA_SIPHON:
        siphonAction(false, host);
        break;
    case HA_SIPHON_TAP:
        siphonAction(true, host);
        break;
    case HA_SLATRON:
        host.openPanel("slatron-workbench");
        break;
    default:
        break;
    }
}

void houseSeatKey(int seat_id, int digit, Host& host) {
    constexpr std::array piano_notes{60, 62, 64, 65, 67, 69, 71, 72};
    if (seat_id == SEAT_PIANO && digit >= 1 && digit <= std::ssize(piano_notes)) {
        const auto note_index = static_cast<std::size_t>(digit - 1);
        host.pianoNote(piano_notes[note_index]);
    }
}

// ---------------------------------------------------------------- what the visitor walks on
const char* footstepAt(float x, float z, int zone) {
    const float ax = std::fabs(x);
    if ((ax <= 6.5f && z >= EZ1 && z <= 6.0f) || (ax <= 1.8f && z > 6.0f && z <= 6.9f))
        return "stone"; // terrace and stairs
    if (ax <= 0.75f && z > FZ1 && z < EZ1)
        return "marble"; // the hard front-door sill

    // Rugs use the same footprints as the quads in build_static, not the room's expanded zone.
    switch (zone) {
    case 1:
        return ((ax <= 0.7f && z >= FZ0 && z <= FZ1) ||
                (x >= -3.45f && x <= -.98f && z >= 0.35f && z <= 2.65f))
                   ? "carpet"
                   : "marble";
    case 2:
        return (x >= SX0 + 1.f && x <= SX1 - 1.f && z >= SZ0 + 0.9f && z <= SZ1 - 0.6f) ? "carpet"
                                                                                        : "wood";
    case 3:
        return "wood";
    case 4:
        return (ax <= 1.3f && z >= LZ0 + 1.02f && z <= LZ1 - 0.98f) ? "carpet" : "wood";
    default:
        return campFootstepAt(x, z);
    }
}

namespace {

using DocumentImages = std::map<std::string, std::string>;

DocumentImages load_document_images(const char* asset_root) {
    std::string root{asset_root};
    if (root.empty() || root.back() != '/') {
        root += '/';
    }

    DocumentImages images;
    J manifest;
    if (!jsonParseFile(root + "docs/manifest.json", manifest)) {
        return images;
    }
    if (const J* documents = manifest.find("documents")) {
        for (const J& document : documents->a) {
            images.insert_or_assign(document.strOr("id", ""),
                                    "/assets/" + document.strOr("image", ""));
        }
    }
    return images;
}

Exhibit make_exhibit(const Honour& honour, const DocumentImages& images) {
    Exhibit exhibit;
    exhibit.id = honour.id;
    exhibit.title = honour.title;
    exhibit.subtitle = honour.plateSub.empty() ? honour.institution : honour.plateSub;
    if (honour.plateSub.empty() && !honour.field.empty()) {
        exhibit.subtitle += " · ";
        exhibit.subtitle += honour.field;
    }
    exhibit.caption = honour.plate;
    exhibit.md = honour.body;
    if (const auto image = images.find(honour.id); image != images.end()) {
        exhibit.image = image->second;
    }
    if (!honour.link.empty()) {
        const char* link_label = honour.kind == "cv"            ? "Open the résumé (PDF)"
                                 : honour.kind == "publication" ? "The paper (DOI)"
                                                                : "Open";
        exhibit.links.emplace_back(link_label, honour.link);
    }
    if (honour.kind == "degree") {
        exhibit.speak = honour.plate + ". " + exhibit.subtitle + ".";
    } else if (honour.kind == "cv") {
        exhibit.lineKey = "cv_link";
    } else if (!honour.link.empty()) {
        exhibit.lineKey = "doi_link";
    }
    return exhibit;
}

bool initialise_house(const char* asset_root) {
    atelierMaterialsRegister(asset_root);
    if (!atelierWorldInit(asset_root) || !siphonInit(asset_root)) {
        return false;
    }
    World& world = theWorld();
    world.entries = g_content.entries; // Scene builders still use the catalog's IDs and titles.
    world.readEntries.assign(world.entries.size(), false);

    const DocumentImages images = load_document_images(asset_root);
    world.exhibits.clear();
    world.exhibits.reserve(g_content.honours.size() + 1);
    for (const Honour& honour : g_content.honours) {
        world.exhibits.push_back(make_exhibit(honour, images));
    }
    world.exhibits.push_back(Exhibit{
        .id = "dahlia-portrait",
        .title = "Dahlia Alkadi",
        .subtitle = "Biology educator",
        .image = "/assets/art/dahlia-portrait.jpg",
        .caption = "Dahlia Alkadi in her graduation regalia.",
        .md = "Dahlia is a biology educator and Justin Woodring’s wife.",
        .lineKey = "dahlia_portrait",
        .links = {{"Dahlia Alkadi on LinkedIn", "https://www.linkedin.com/in/dahlia-alkadi/"}},
    });

    std::string parse_error;
    if (!personaParse(g_content.curatorPrompt, world.persona, &parse_error)) {
        std::printf("atelier: curator.md: %s\n", parse_error.c_str());
    }
    world.persona.clerkName = "The Clerk";
    world.persona.visitorName = "Visitor";
    world.persona.askPlaceholder = "Ask the Curator…";
    world.persona.endName = "Justin Woodring";
    return true;
}

void step_house(float seconds, Host& host) {
    static bool needs_initial_light_state = true;
    if (std::exchange(needs_initial_light_state, false) && g_house.candleLight >= 0) {
        host.setLightBase(g_house.candleLight, 0.f);
    }
    siphonTick(seconds, host);
}

} // namespace

World& dessendreWorld() {
    static World world = [] {
        World house;
        house.id = "atelier";
        house.title = "The Atelier — the house of Justin Woodring";
        house.spawn = V3{0.2f, 0.f, 17.2f}; // At the campfire, facing the house.
        house.spawnYaw = 0.06f;
        house.envHdr = "env/satara_night_2k.hdr";
        house.grade.exposure = 2.0f;
        house.grade.probeGain = 1.3f;
        house.grade.skyGain = 0.11f;
        house.grade.aurora = .67f;
        house.grade.kuwahara = 0.22f;
        house.grade.grain = 0.018f;
        house.grade.moonDir = g_moonDir;
        house.zones = g_zones;
        house.nZones = g_nZones;

        // The chandelier must not shadow its own light; camp barrels and logs use separate casters.
        house.models.reserve(MD_COUNT);
        int model_index = 0;
        for (const char* model_directory : MODEL_DIRS) {
            const bool casts_shadow = model_index != MD_CHANDELIER &&
                                      model_index != MD_FALLEN_LOG && model_index != MD_WINE_BARREL;
            house.models.push_back({model_directory, casts_shadow});
            ++model_index;
        }
        house.shelves = {{"notebook", "Camp field notebooks"},
                         {"journal", "Journals"},
                         {"research", "Research"},
                         {"essay", "Essays"}};
        house.init = initialise_house;
        house.buildStatic = [](MeshBuilder& mesh) {
            build_static(mesh);
            buildLuaJournal(mesh);
            addSiphonLight();
        };
        house.buildDetails = build_camp_details;
        house.buildDynamic = build_dynamic;
        house.dynReserve = dyn_reserve;
        house.prepareActors = prepareCuratorScene;
        house.stepActors = stepCurator;
        house.groundY = groundY;
        house.zoneAt = zoneAt;
        house.footstep = footstepAt;
        house.onAction = houseAction;
        house.onSeatKey = houseSeatKey;
        house.tick = step_house;
        return house;
    }();
    return world;
}
