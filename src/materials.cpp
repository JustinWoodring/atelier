// atelier/materials.cpp — the list behind atelier/materials.h
#include "materials.h"

int atelierMaterialsRegister(const char* assetRoot){
    if (matCount()) return (int)matCount();
    const V3 WHITE{1,1,1};
    auto push = [&](MatDef d){ matRegister(d); };
    // ---- floors and stone
    push(matDefFiles("marble_white", "tex/marble_white_diff.jpg", "tex/marble_white_nor_gl.jpg", "tex/marble_white_arm.jpg", V3{0.92f,0.88f,0.80f}, 0.16f, 0.f, 0.5f, PR_WORLD, MM_SURF, 0.f, false));
    push(matDefFiles("marble_dark",  "tex/marble_dark_diff.jpg",  "tex/marble_dark_nor_gl.jpg",  "tex/marble_dark_arm.jpg",  V3{0.38f,0.35f,0.32f}, 0.14f, 0.f, 0.5f, PR_WORLD, MM_SURF));
    { MatDef d = matDef(M_MARBLE_B); d.name = "marble_star"; d.inlay = starInlay; push(d); }
    matDefMut(M_MARBLE_W).reflection = .42f;
    matDefMut(M_MARBLE_STAR).reflection = .52f;
    push(matDefFiles("parquet",      "tex/parquet_diff.jpg",      "tex/parquet_nor_gl.jpg",      "tex/parquet_arm.jpg",      V3{0.62f,0.52f,0.42f}, -1.f, 0.f, 0.22f, PR_WORLD, MM_SURF));
    push(matDefFiles("wood_floor",   "tex/wood_floor_diff.jpg",   "tex/wood_floor_nor_gl.jpg",   "tex/wood_floor_arm.jpg",   V3{0.70f,0.62f,0.52f}, -1.f, 0.f, 0.4f, PR_WORLD, MM_SURF));
    // ---- woods
    push(matDefFiles("walnut",       "tex/walnut_diff.jpg",       "tex/walnut_nor_gl.jpg",       "tex/walnut_arm.jpg",       V3{0.46f,0.34f,0.24f}, -1.f, 0.f, 0.55f, PR_WORLD, MM_SURF));
    push(matDefFiles("walnut_dark",  "tex/walnut_dark_diff.jpg",  "tex/walnut_dark_nor_gl.jpg",  "tex/walnut_dark_arm.jpg",  V3{0.50f,0.38f,0.28f}, -1.f, 0.f, 0.55f, PR_WORLD, MM_SURF));
    push(matDefFiles("bark",         "tex/walnut_dark_diff.jpg",  "tex/walnut_dark_nor_gl.jpg",  "tex/walnut_dark_arm.jpg",  V3{0.40f,0.30f,0.22f}, -1.f, 0.f, 0.11f, PR_WORLD, MM_SURF));   // the same grain five times coarser: a log seat's ridges, which resolve where the fine grain moirés
    push(matDefFiles("planks",       "tex/planks_diff.jpg",       "tex/planks_nor_gl.jpg",       "tex/planks_arm.jpg",       V3{0.80f,0.76f,0.70f}, -1.f, 0.f, 0.45f, PR_WORLD, MM_SURF));
    push(matDefFiles("planks_brown", "tex/planks_brown_diff.jpg", "tex/planks_brown_nor_gl.jpg", "tex/planks_brown_arm.jpg", V3{0.85f,0.80f,0.72f}, -1.f, 0.f, 0.45f, PR_WORLD, MM_SURF));
    push(matDefFiles("slate",        "tex/slate_floor_diff.jpg",  "tex/slate_floor_nor_gl.jpg",  "tex/slate_floor_arm.jpg",  V3{0.70f,0.72f,0.78f}, -1.f, 0.f, 0.4f, PR_WORLD, MM_SURF));
    push(matDefFiles("plaster",      "tex/plaster_diff.jpg",      "tex/plaster_nor_gl.jpg",      "tex/plaster_arm.jpg",      V3{0.80f,0.74f,0.62f}, -1.f, 0.f, 0.35f, PR_WORLD, MM_SURF));
    push(matDefFiles("plaster_grey", "tex/plaster_grey_diff.jpg", "tex/plaster_grey_nor_gl.jpg", "tex/plaster_grey_arm.jpg", V3{0.78f,0.76f,0.70f}, -1.f, 0.f, 0.35f, PR_WORLD, MM_SURF));
    push(matDefFiles("sandstone",    "tex/sandstone_diff.jpg",    "tex/sandstone_nor_gl.jpg",    "tex/sandstone_arm.jpg",    V3{0.70f,0.64f,0.54f}, -1.f, 0.f, 0.22f, PR_WORLD, MM_SURF));
    push(matDefFiles("cobble",       "tex/cobble_diff.jpg",       "tex/cobble_nor_gl.jpg",       "tex/cobble_arm.jpg",       V3{0.62f,0.60f,0.56f}, -1.f, 0.f, 0.4f, PR_WORLD, MM_SURF));
    push(matDefFiles("ground",       "tex/ground_diff.jpg",       "tex/ground_nor_gl.jpg",       "tex/ground_arm.jpg",       V3{0.34f,0.31f,0.27f}, 0.96f, 0.f, 0.22f, PR_XZ, MM_SURF));   // no gravel sparkle: the fire would light every facet
    push(matDefFiles("rock",         "tex/rock_diff.jpg",         "tex/rock_nor_gl.jpg",         "tex/rock_arm.jpg",         V3{0.85f,0.88f,0.95f}, -1.f, 0.f, 0.35f, PR_WORLD, MM_SURF));
    push(matDefFiles("leaves",       "tex/leaves_diff.jpg",       "tex/leaves_nor_gl.jpg",       "tex/leaves_arm.jpg",       V3{0.34f,0.32f,0.26f}, 0.96f, 0.f, 0.3f, PR_XZ, MM_SURF));
    push(matDefFiles("grass",        "tex/grass_diff.jpg",        "tex/grass_nor_gl.jpg",        "tex/grass_arm.jpg",        V3{0.47f,0.53f,0.32f}, -1.f, 0.f, 0.35f, PR_XZ, MM_SURF));
    // ---- fabrics and panels
    { MatDef d = matDefFiles("velvet_wine", "tex/velvet_diff.jpg", "tex/velvet_nor_gl.jpg", "tex/velvet_arm.jpg", V3{0.42f,0.10f,0.12f}, 0.75f, 0.f, 0.55f, PR_WORLD, MM_SURF); d.sheen = 0.6f; push(d); }
    { MatDef d = matDefFiles("velvet_green", "tex/velvet_diff.jpg", "tex/velvet_nor_gl.jpg", "tex/velvet_arm.jpg", V3{0.07f,0.17f,0.12f}, 0.75f, 0.f, 0.55f, PR_WORLD, MM_SURF); d.sheen = 0.6f; push(d); }
    push(matDefFiles("jacquard",     "tex/jacquard_diff.jpg",     "tex/jacquard_nor_gl.jpg",     "tex/jacquard_arm.jpg",     V3{0.36f,0.22f,0.30f}, 0.7f, 0.f, 0.45f, PR_WORLD, MM_SURF, 0.f, true));
    push(matDefSynth("lacquer",     SynthSet{texLacquer, lacquerHeight, nullptr, nullptr, 1024, 1024, true}, WHITE, -1.f, -1.f, 1.f/LACQ_METRES, PR_WORLD, MM_SURF));
    push(matDefFiles("leather_red",  "tex/leather_red_diff.jpg",  "tex/leather_red_nor_gl.jpg",  "tex/leather_red_arm.jpg",  V3{0.70f,0.55f,0.55f}, -1.f, 0.f, 0.7f, PR_WORLD, MM_SURF));
    push(matDefSynth("leather",     SynthSet{texLeather, leatherHeight, nullptr, nullptr, 512, 512, true}, WHITE, 0.55f, 0.f, 2.f, PR_WORLD, MM_SURF));
    push(matDefFiles("bookcloth",    "tex/bookcloth_diff.jpg",    "tex/bookcloth_nor_gl.jpg",    "tex/bookcloth_arm.jpg",    WHITE, -1.f, 0.f, 2.f, PR_WORLD, MM_SURF, 0.f, true));
    push(matDefSynth("paper",       SynthSet{texPaper, paperHeight, nullptr, nullptr, 512, 512, true}, WHITE, 0.85f, 0.f, 1.5f, PR_WORLD, MM_SURF));
    push(matDefSynth("wax",         SynthSet{texWax, nullptr, nullptr, nullptr, 256, 256, true}, WHITE, 0.45f, 0.f, 4.f, PR_WORLD, MM_SURF));
    push(matDefSynth("brass",       SynthSet{texBrass, brassHeight, brassRough, nullptr, 512, 512, true}, WHITE, -1.f, 1.f, 3.f, PR_WORLD, MM_SURF));
    push(matDefSynth("iron",        SynthSet{texIron, ironHeight, nullptr, nullptr, 256, 256, true}, WHITE, 0.5f, 0.85f, 3.f, PR_WORLD, MM_SURF));
    push(matDefSynth("wool",        SynthSet{texWool, woolHeight, nullptr, nullptr, 512, 512, true}, WHITE, 0.95f, 0.f, 2.f, PR_WORLD, MM_SURF));
    { auto fd = matDefSynth("suit", SynthSet{texWool, woolHeight, nullptr, nullptr, 512, 512, true}, V3{0.13f,0.15f,0.18f}, 0.83f, 0.f, 2.f, PR_WORLD, MM_SURF); fd.sheen = .18f; push(fd); }
    push(matDefSynth("canvas",      SynthSet{texCanvas, canvasHeight, nullptr, nullptr, 512, 512, true}, V3{0.56f,0.51f,0.43f}, 0.9f, 0.f, 1.2f, PR_WORLD, MM_SURF));
    push(matDefSynth("canvas_tent", SynthSet{texCanvas,canvasHeight,nullptr,nullptr,512,512,true}, V3{.80f,.74f,.62f},.91f,0.f,1.4f,PR_UV,MM_SURF));
    push(matDefSynth("kintsugi",    SynthSet{texKintsugi, kintsugiGold, kintsugiRough, kintsugiGold, 512, 256, false}, WHITE, -1.f, -1.f, 1.f, PR_UV, MM_SURF, .025f));
    push(matDefSynth("obsidian",    SynthSet{texIron, nullptr, nullptr, nullptr, 128, 128, true}, V3{0.9f,0.9f,1.0f}, 0.08f, 0.55f, 1.f, PR_WORLD, MM_SURF));
    push(matDefSynth("rug",         SynthSet{texRug, nullptr, nullptr, nullptr, 1024, 870, false}, WHITE, 0.95f, 0.f, 1.f, PR_UV, MM_SURF));
    push(matDefSynth("runner",      SynthSet{texRunner, nullptr, nullptr, nullptr, 256, 1024, true}, WHITE, 0.95f, 0.f, 1.f, PR_UV, MM_SURF));
    push(matDefSynth("enamel",      SynthSet{texIron, ironHeight, nullptr, nullptr, 128, 128, true}, V3{0.10f,0.40f,0.28f}, 0.22f, 0.35f, 3.f, PR_WORLD, MM_SURF));
    push(matDefSynth("pages",       SynthSet{texPages, nullptr, nullptr, nullptr, 512, 512, true}, WHITE, 0.8f, 0.f, 1.f, PR_UV, MM_SURF));
    push(matDefSynth("brevet",      SynthSet{texBrevet, nullptr, nullptr, nullptr, 256, 320, false}, WHITE, 0.8f, 0.f, 1.f, PR_UV, MM_SURF));
    push(matDefSynth("wip",         SynthSet{texWIP, canvasHeight, nullptr, nullptr, 512, 512, false}, WHITE, 0.8f, 0.f, 1.f, PR_UV, MM_SURF));
    for (int k = 0; k < 15; k++) push(matDefSynth("tint", SynthSet{texPaper, nullptr, nullptr, nullptr, 128, 128, true}, WHITE, 0.6f, 0.f, 4.f, PR_WORLD, MM_SURF));
    // ---- glass, plates, documents
    push(matDefSynth("glass",       SynthSet{nullptr, nullptr, nullptr, nullptr, 4, 4, true}, V3{0.85f,0.90f,0.95f}, 0.04f, 0.f, 1.f, PR_UV, MM_GLASS, 0.f, true));
    push(matDefFiles("plate",        "tex/atlas.png", "", "", WHITE, 0.35f, 0.55f, 1.f, PR_UV, MM_SURF));
    push(matDefFiles("portrait",     "art/portrait.jpg", "", "", WHITE, .72f, 0.f, 1.f, PR_UV, MM_EMISSIVE, .14f));
    push(matDefFiles("doc_bs",       "docs/bs.jpg", "", "", WHITE, 0.7f, 0.f, 1.f, PR_UV, MM_SURF, 0.f, false));
    push(matDefFiles("doc_ms",       "docs/ms.jpg", "", "", WHITE, 0.7f, 0.f, 1.f, PR_UV, MM_SURF, 0.f, false));
    push(matDefFiles("doc_phd",      "docs/phd.jpg", "", "", WHITE, 0.7f, 0.f, 1.f, PR_UV, MM_SURF, 0.f, false));
    push(matDefFiles("doc_charter",  "docs/quantumbr.jpg", "", "", WHITE, 0.7f, 0.f, 1.f, PR_UV, MM_SURF, 0.f, false));
    push(matDefFiles("doc_poster",   "docs/qattack_poster.jpg", "", "", WHITE, 0.75f, 0.f, 1.f, PR_UV, MM_SURF, 0.f, false));
    for (int i = 0; i < NPAINT; i++){ char n[32]; snprintf(n, sizeof n, "painting_%d", i); push(matDefFiles(n, "", "", "", WHITE, 0.62f, 0.f, 1.f, PR_UV, MM_SURF)); }
    // ---- sky, distant scenery and sprites
    push(matDefSynth("sky",         SynthSet{nullptr, nullptr, nullptr, nullptr, 4, 4, true}, WHITE, 1.f, 0.f, 1.f, PR_UV, MM_SKY, 1.f));
    push(matDefSynth("backdrop",    SynthSet{texBackdrop, nullptr, nullptr, nullptr, 1024, 384, false}, WHITE, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 1.f));
    push(matDefSynth("flame",       SynthSet{texFlame, nullptr, nullptr, nullptr, 128, 256, false}, WHITE, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 1.25f, true));   // under 1.6 the tongues clipped white and the brush cut them into paper cones
    push(matDefSynth("glow_warm",   SynthSet{texGlow, nullptr, nullptr, nullptr, 128, 128, false}, V3{1.f,0.72f,0.40f}, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 0.16f, true));
    push(matDefSynth("glow_cool",   SynthSet{texGlow, nullptr, nullptr, nullptr, 128, 128, false}, V3{0.55f,0.75f,1.f}, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 0.16f, true));
    push(matDefSynth("glow_rose",   SynthSet{texGlow, nullptr, nullptr, nullptr, 128, 128, false}, V3{1.f,0.55f,0.65f}, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 0.22f, true));
    push(matDefSynth("smoke",       SynthSet{texSmoke, nullptr, nullptr, nullptr, 128, 128, false}, WHITE, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 0.10f, true));
    push(matDefSynth("blossom",     SynthSet{texBlossom, nullptr, nullptr, nullptr, 256, 256, false}, V3{0.52f,0.58f,1.f}, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 0.24f, true));
    push(matDefSynth("leaf",        SynthSet{texLeaf, nullptr, nullptr, nullptr, 64, 64, false}, WHITE, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 1.f, true));
    push(matDefSynth("cypress", SynthSet{texCypress, cypressHeight, cypressRough, nullptr, 256, 384, false}, WHITE, -1.f, 0.f, 1.f, PR_UV, MM_SURF, 0.065f));
    { MatDef fd = matDefSynth("flag", SynthSet{texFlag, flagWeave, nullptr, nullptr, 1024, 640, false}, WHITE, 0.82f, 0.f, 1.f, PR_UV, MM_SURF, 0.14f, false); fd.sheen = 0.35f; push(fd); }   // the expedition's flag: cloth, lit by the fire and the moon, with a sheen
    push(matDefSynth("contact",     SynthSet{texGlow, nullptr, nullptr, nullptr, 64, 64, false}, WHITE, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 1.f, true));
    push(matDefSynth("ember",       SynthSet{texGlow, nullptr, nullptr, nullptr, 32, 32, false}, V3{1.f,0.55f,0.20f}, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 1.f, true));
    push(matDefSynth("chroma",      SynthSet{texGlow, nullptr, nullptr, nullptr, 64, 64, false}, V3{0.55f,0.85f,1.f}, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 1.f, true));
    push(matDefSynth("lumina",      SynthSet{texGlow, nullptr, nullptr, nullptr, 64, 64, false}, V3{0.95f,0.90f,1.f}, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 1.f, true));
    push(matDefSynth("snow",        SynthSet{texGlow, nullptr, nullptr, nullptr, 32, 32, false}, V3{0.80f,0.86f,1.f}, 0.35f, 0.f, 1.f, PR_UV, MM_UNLIT, 0.7f, true));
    push(matDefSynth("moonglow",    SynthSet{texGlow, nullptr, nullptr, nullptr, 256, 256, false}, V3{0.75f,0.82f,1.f}, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 1.f, true));
    { auto fd = matDefSynth("camp_blades", SynthSet{texCampBlades, nullptr, nullptr, nullptr, 64, 64, false}, WHITE, 0.94f, 0.f, 1.f, PR_UV, MM_SURF, 0.15f); fd.wind = .068f; push(fd); }
    push(matDefSynth("book_edge", SynthSet{texPages, nullptr, nullptr, nullptr, 64, 64, false}, V3{0.85f,0.77f,0.62f}, 0.95f, 0.f, 1.f, PR_UV, MM_SURF));
    { auto fd = matDefSynth("curator_lapel", SynthSet{texWool, woolHeight, nullptr, nullptr, 512, 512, true}, V3{0.27f,0.105f,0.125f}, .68f, 0.f, 2.f, PR_WORLD, MM_SURF); fd.sheen = .24f; push(fd); }
    { auto fd = matDef(M_GROUND); fd.name = "painted_terrain"; fd.scale = .43f;
      fd.terrainGrass = M_GRASS; fd.terrainRock = M_ROCK; push(fd); }
    const SynthSet solid{[](float, float, float* rgba){ rgba[0]=rgba[1]=rgba[2]=rgba[3]=1.f; }, nullptr, nullptr, nullptr, 4, 4, true};
    push(matDefSynth("holiday_red", solid, V3{.53f,.035f,.045f}, .22f, .28f, 1.f, PR_UV, MM_SURF));
    push(matDefSynth("holiday_bulb", solid, V3{1.f,.72f,.35f}, 1.f, 0.f, 1.f, PR_UV, MM_UNLIT, 1.65f));
    push(matDefSynth("holiday_powder", solid, V3{.74f,.83f,.94f}, .96f, 0.f, 1.f, PR_UV, MM_SURF));
    push(matDefSynth("curator_leather", SynthSet{texLeather, leatherHeight, nullptr, nullptr, 256, 256, true},
                     {.128f,.098f,.078f}, .55f, 0.f, 3.f, PR_WORLD, MM_SURF));
    push(matDefSynth("curator_sole", solid, {.040f,.034f,.031f}, .83f, 0.f, 1.f, PR_UV, MM_SURF));
    { auto d = matDef(M_COBBLE); d.name = "cobble_folded";
      d.proj = PR_UV; d.textureSource = M_COBBLE; push(d); }
    { auto d = matDef(M_SANDSTONE); d.name = "sandstone_column";
      d.proj = PR_UV; d.textureSource = M_SANDSTONE; push(d); }
    push(matDefFiles("doc_cv", "docs/cv.png", "", "", WHITE, .72f, 0.f, 1.f, PR_UV, MM_SURF, 0.f, false));
    push(matDefFiles("dessendre_parlour", "art/dessendre-parlour.jpg", "", "", WHITE, .9f, 0.f, 1.f, PR_UV, MM_EMISSIVE, .28f, false));
    push(matDefFiles("dessendre_mark", "art/dessendre-mark.png", "", "", WHITE, .9f, 0.f, 1.f, PR_UV, MM_EMISSIVE, .46f, false));
    { auto plaque = matDef(M_PLATE); plaque.name = "dessendre_plaque";
      plaque.textureSource = M_PLATE; plaque.mode = MM_EMISSIVE; plaque.emis = .32f; push(plaque); }
    push(matDefFiles("dahlia_portrait", "art/dahlia-portrait.jpg", "", "", WHITE, .72f, 0.f, 1.f, PR_UV, MM_EMISSIVE, .14f));

    for (int m : {M_FLAME, M_GLOW_WARM, M_GLOW_COOL, M_GLOW_ROSE, M_SMOKE, M_EMBER, M_CHROMA, M_LUMINA, M_MOONGLOW, M_SNOW}) matDefMut(m).additive = true;
    matDefMut(M_SMOKE).emis = 0.022f; matDefMut(M_SMOKE).tint = V3{1.f, 0.86f, 0.72f};   // lit from below by the fire it leaves; at 0.045 it read as a cloud bank behind the chimney
    matDefMut(M_FLAME).emis = 1.2f;
    // the lacquer's gilding is metal and smoother than the panel: an arm map from the gold mask
    // (registered through the def so the engine builds it)
    MatDef& lac = matDefMut(M_LACQUER);
    lac.synth.rough = [](float u, float v){ return 0.68f - 0.46f*lacquerGold(u, v); };   // the panels take a broad sheen; the gilding a tight one
    lac.synth.metal = lacquerGold;
    lac.reflection = .29f;

    // paintings and documents arrive from their manifests
    std::string root(assetRoot); if (root.empty() || root.back() != '/') root += '/';
    for (int i = 0; i < NPAINT; i++){ MatDef& d = matDefMut(M_PAINT_0 + i); d.optional = true; }
    for (int id : {M_DOC_BS, M_DOC_MS, M_DOC_PHD, M_DOC_CHARTER, M_DOC_POSTER, M_PORTRAIT, M_JACQUARD}) matDefMut(id).optional = true;
    J art; jsonParseFile(root + "art/manifest.json", art);
    if (const J* works = art.find("works")){ int i = 0; for (auto& w : works->a){ if (i >= NPAINT) break; matDefMut(M_PAINT_0 + i).albedoFile = "art/" + w.strOr("id", "") + ".jpg"; i++; } }
    J docs; jsonParseFile(root + "docs/manifest.json", docs);
    if (const J* ds = docs.find("documents")) for (auto& d : ds->a){
        std::string id = d.strOr("id", ""), img = d.strOr("image", "");
        if (img.empty()) continue;
        int m = id == "bs" ? M_DOC_BS : id == "ms" ? M_DOC_MS : id == "phd" ? M_DOC_PHD : (id == "quantumbr" || id == "charter") ? M_DOC_CHARTER : (id == "qattack" || id == "poster") ? M_DOC_POSTER : -1;
        if (m >= 0) matDefMut(m).albedoFile = img;
    }
    return (int)matCount();
}
