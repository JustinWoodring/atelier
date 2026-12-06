// atelier/materials.h — the surfaces of this house. Ids are stable: the enum is the registration order.
#pragma once
#include <dessendre/dessendre.h>
#include "textures.h"

enum AtelierMat : int {
    M_MARBLE_W = 0, M_MARBLE_B, M_MARBLE_STAR, M_PARQUET, M_WOOD_FLOOR,
    M_WALNUT, M_WALNUT_DARK, M_BARK, M_PLANKS, M_PLANKS_BROWN, M_SLATE, M_PLASTER, M_PLASTER_G, M_SANDSTONE, M_COBBLE,
    M_GROUND, M_ROCK, M_LEAVES, M_GRASS,
    M_VELVET_WINE, M_VELVET_GREEN, M_JACQUARD, M_LACQUER, M_LEATHER_RED, M_LEATHER, M_BOOKCLOTH,
    M_PAPER, M_WAX, M_BRASS, M_IRON, M_WOOL, M_SUIT, M_CANVAS, M_CANVAS_TENT, M_KINTSUGI, M_OBSIDIAN, M_RUG, M_RUNNER,
    M_ENAMEL, M_PAGES, M_BREVET, M_WIP,
    M_TINT_0, M_TINT_1, M_TINT_2, M_TINT_3, M_TINT_4, M_TINT_5, M_TINT_6, M_TINT_7,
    M_TINT_8, M_TINT_9, M_TINT_10, M_TINT_11, M_TINT_12, M_TINT_13, M_TINT_14,
    M_GLASS, M_PLATE, M_PORTRAIT, M_DOC_BS, M_DOC_MS, M_DOC_PHD, M_DOC_CHARTER, M_DOC_POSTER,
    M_PAINT_0, M_PAINT_1, M_PAINT_2, M_PAINT_3, M_PAINT_4, M_PAINT_5, M_PAINT_6, M_PAINT_7,
    M_PAINT_8, M_PAINT_9, M_PAINT_10, M_PAINT_11, M_PAINT_12, M_PAINT_13, M_PAINT_14, M_PAINT_15,
    // sky, distant scenery, sprites and camp foliage
    M_SKY, M_BACKDROP, M_FLAME, M_GLOW_WARM, M_GLOW_COOL, M_GLOW_ROSE, M_SMOKE, M_BLOSSOM, M_LEAF, M_CYPRESS,
    M_FLAG, M_CONTACT, M_EMBER, M_CHROMA, M_LUMINA, M_SNOW, M_MOONGLOW, M_CAMP_BLADES, M_BOOK_EDGE, M_CURATOR_LAPEL,
    M_TERRAIN, M_HOLIDAY_RED, M_HOLIDAY_BULB, M_HOLIDAY_POWDER,
    M_CURATOR_LEATHER, M_CURATOR_SOLE,
    M_COBBLE_FOLDED, M_SANDSTONE_COLUMN,
    M_DOC_CV,
    M_DESSENDRE_PARLOUR, M_DESSENDRE_MARK, M_DESSENDRE_PLAQUE,
    M_DAHLIA_PORTRAIT,
    M_COUNT
};
inline constexpr int NPAINT = 16;

// the eight-point star set into every black floor tile, in tile-local coordinates
inline float starMask(float fx, float fz){
    float x = fx - 0.5f, z = fz - 0.5f;
    float a = (x + z)*0.70710678f, b = (z - x)*0.70710678f;
    float s1 = std::fmax(std::fabs(x), std::fabs(z)), s2 = std::fmax(std::fabs(a), std::fabs(b));
    float d = std::fmin(s1 - 0.21f, s2 - 0.21f);
    float line = 1.f - tsmooth(0.016f, 0.026f, std::fabs(d));
    float ring = 1.f - tsmooth(0.010f, 0.018f, std::fabs(std::sqrt(x*x + z*z) - 0.055f));
    float dot = 1.f - tsmooth(0.012f, 0.02f, std::sqrt(x*x + z*z));
    return tclamp01(std::fmax(std::fmax(line, ring), dot));
}
inline float starInlay(V3 p, V3 n){ (void)n; return starMask(p.x - std::floor(p.x), p.z - std::floor(p.z)); }

// registers every material (once) and resolves the paintings and documents from their manifests;
// call before matLoadAll. Returns the number of registered materials.
int atelierMaterialsRegister(const char* assetRoot);
