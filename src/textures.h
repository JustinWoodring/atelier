// atelier/textures.h — the patterns this house is made of: the manor's gold star lattice, the Curator's
// kintsugi, the expedition's flag, the rugs, the salon's papers, the cyclorama. Generic noise, cloth and
// sprite helpers come from engine/tex.h.
#pragma once
#include <dessendre/dessendre.h>

// ---------------- manor lacquer: near-black panels under an all-over gold star lattice ----------------
// One tile is LACQ_METRES wide. Big eight-point stars (two squares, one turned 45°) interlock across the
// tile borders; slim four-point stars fill the gaps; a hairline frames the tile.
inline constexpr float LACQ_METRES = 2.4f;
inline float lacquerGold(float u, float v){
    float x = u - 0.5f, y = v - 0.5f;
    float a = (x + y)*0.70710678f, b = (y - x)*0.70710678f;
    const float W = 0.0024f;                                             // half a line's width, in tile units (≈ 6 mm)
    float gold = 0.f;
    gold = std::fmax(gold, tline(std::fabs(std::fmax(std::fabs(x), std::fabs(y)) - 0.265f), W));
    gold = std::fmax(gold, tline(std::fabs(std::fmax(std::fabs(a), std::fabs(b)) - 0.265f), W));
    gold = std::fmax(gold, tline(std::fabs(a), W*0.55f) * tsmooth(0.40f, 0.36f, std::fabs(b)));
    gold = std::fmax(gold, tline(std::fabs(b), W*0.55f) * tsmooth(0.40f, 0.36f, std::fabs(a)));
    // connectors: the uprights run on to the edge midpoints
    gold = std::fmax(gold, tline(std::fabs(x), W*0.5f) * tsmooth(0.36f, 0.33f, std::fabs(y)));
    gold = std::fmax(gold, tline(std::fabs(y), W*0.5f) * tsmooth(0.36f, 0.33f, std::fabs(x)));
    // dots at the star's tips
    for (int sgn = 0; sgn < 8; sgn++){
        float ang = sgn*TPI/8.f, tx = std::cos(ang)*0.375f, ty = std::sin(ang)*0.375f;
        gold = std::fmax(gold, tline(std::sqrt((x-tx)*(x-tx) + (y-ty)*(y-ty)), 0.004f));
    }
    float dc = std::fmin(std::fabs(x), std::fabs(y));
    gold = std::fmax(gold, tline(std::fabs(dc - 0.5f), W*0.75f));        // the tile frame
    return tclamp01(gold);
}
inline float lacquerHeight(float u, float v){ return lacquerGold(u, v); }
inline void texLacquer(float u, float v, float* o){
    float g = lacquerGold(u, v);
    float k = 0.80f + 0.34f*tfbm(u, v, 3, 4) + 0.06f*tfbm(u, v, 48, 2);   // a brushed, painted panel
    float r = 0.030f*k, gg = 0.022f*k, b = 0.016f*k;
    float wear = 0.78f + 0.30f*tfbm(u, v, 24, 3);                          // the gilding is not uniform
    r += (0.86f*wear - r)*g; gg += (0.64f*wear - gg)*g; b += (0.28f*wear - b)*g;
    o[0] = r; o[1] = gg; o[2] = b; o[3] = 1.f;
}

// ---------------- kintsugi: pale stone in dark shards, the cracks filled with gold (the Curator) ----------------
inline float kintsugiGold(float u, float v){
    float n = tfbm(u, v, 2, 4) + 0.25f*tfbm(u + 0.3f, v + 0.7f, 6, 3);
    float crack = 1.f - tsmooth(0.0f, 0.028f, std::fabs(n - 0.52f));
    float n2 = tfbm(u + 0.7f, v + 0.2f, 3, 4);
    crack = std::fmax(crack, (1.f - tsmooth(0.f, 0.016f, std::fabs(n2 - 0.5f))) * 0.9f);
    return tclamp01(crack);
}
inline float kintsugiDark(float u, float v){ return tsmooth(0.46f, 0.54f, tfbm(u + 0.11f, v + 0.53f, 2, 4)); }
inline void texKintsugi(float u, float v, float* o){
    float g = kintsugiGold(u, v), d = kintsugiDark(u, v);
    float stone = 0.62f + 0.18f*tfbm(u, v, 16, 4);
    float r = stone*0.98f, gg = stone*0.95f, b = stone*0.90f;
    r += (0.29f - r)*d; gg += (0.25f - gg)*d; b += (0.21f - b)*d;
    r += (0.90f - r)*g; gg += (0.66f - gg)*g; b += (0.26f - b)*g;
    o[0] = r; o[1] = gg; o[2] = b; o[3] = 1.f;
}
inline float kintsugiRough(float u, float v){ return 0.48f - 0.3f*kintsugiGold(u, v) + 0.1f*kintsugiDark(u, v); }

// ---------------- the expedition's flag: a wine field, and in gold an armillary sphere within a laurel wreath ----------------
// Everything is drawn in metres on the cloth (1.2 × 0.72, its centre the origin), so it reads the same at any resolution:
// the sphere's rings as ellipses, the leaves as short tapered capsules, the whole as one signed distance.
inline float flagWeave(float u, float v){                     // the cloth's weave, for its normal map
    return 0.5f + 0.06f*std::sin(u*6.28318f*260.f)*std::sin(v*6.28318f*160.f) + 0.06f*tfbm(u*5.f, v*5.f, 40, 2);
}
inline void texFlag(float u, float v, float* o){
    const float W = 1.2f, H = 0.72f;
    float xm = (u - 0.5f)*W, ym = (v - 0.5f)*H;                 // metres on the cloth
    auto rot = [&](float x, float y, float a){ float c = std::cos(a), s = std::sin(a); return V2{x*c - y*s, x*s + y*c}; };
    auto seg = [&](V2 p, V2 a, V2 b){ V2 pa{p.x - a.x, p.y - a.y}, ba{b.x - a.x, b.y - a.y}; float h = tclamp01((pa.x*ba.x + pa.y*ba.y)/(ba.x*ba.x + ba.y*ba.y)); V2 d{pa.x - ba.x*h, pa.y - ba.y*h}; return std::sqrt(d.x*d.x + d.y*d.y); };
    auto ring = [&](V2 p, float rx, float ry, float th){ float dd = std::sqrt((p.x/rx)*(p.x/rx) + (p.y/ry)*(p.y/ry)); return std::fabs(dd - 1.f)*ry - th; };   // an ellipse's ring, th its half thickness
    auto unit = [&](V2 a){ float l = std::sqrt(a.x*a.x + a.y*a.y); return V2{a.x/l, a.y/l}; };
    auto along = [&](V2 dir, float k){ return V2{dir.x*k, dir.y*k}; };
    V2 P{xm, ym};
    float d = 1.f;                                              // the gold drawing's signed distance
    const float R = 0.155f;
    d = std::fmin(d, std::fabs(std::sqrt(xm*xm + ym*ym) - R) - 0.005f);              // the meridian ring
    d = std::fmin(d, ring(rot(xm, ym, 0.9f), R, R*0.36f, 0.005f));                     // the ecliptic: a ring seen in perspective
    d = std::fmin(d, ring(rot(xm, ym, -0.55f), R*1.08f, R*0.30f, 0.006f));             // the horizon band
    d = std::fmin(d, seg(P, V2{0.f, -R*1.2f}, V2{0.f, R*1.2f}) - 0.0035f);             // the axis through the poles
    d = std::fmin(d, std::sqrt(xm*xm + (ym - R*1.22f)*(ym - R*1.22f)) - 0.012f);      // its finials
    d = std::fmin(d, std::sqrt(xm*xm + (ym + R*1.22f)*(ym + R*1.22f)) - 0.012f);
    for (int sgn = -1; sgn <= 1; sgn += 2){                     // the laurel: a branch climbing each side from a tie below, widening as it rises
        auto pt = [&](float a){ float ang = -1.5707963f + sgn*a, rr = 0.205f + 0.03f*a; return V2{std::cos(ang)*rr, std::sin(ang)*rr}; };
        for (int k = 0; k < 16; k++){                        // pairs of leaves, angled off the stem, narrower toward the top
            float a = 0.32f + 0.125f*(float)k; V2 c = pt(a); V2 pa = pt(a + 0.05f), pb = pt(a - 0.05f); V2 up = unit(V2{pa.x - pb.x, pa.y - pb.y});
            float lf = 0.042f - 0.008f*(float)k/15.f, rf = 0.0075f - 0.0025f*(float)k/15.f;
            for (int side = -1; side <= 1; side += 2){
                V2 dir = rot(up.x, up.y, 0.72f*(float)side); V2 mid{c.x + dir.x*lf*0.55f, c.y + dir.y*lf*0.55f}, tip{c.x + dir.x*lf, c.y + dir.y*lf};
                d = std::fmin(d, seg(P, c, mid) - rf); d = std::fmin(d, seg(P, mid, tip) - rf*0.5f);
            }
        }
        for (int k = 0; k < 23; k++){ float a0 = 0.25f + 0.095f*(float)k; d = std::fmin(d, seg(P, pt(a0), pt(a0 + 0.095f)) - 0.0032f); }   // the stem
    }
    d = std::fmin(d, std::sqrt(xm*xm + (ym + 0.225f)*(ym + 0.225f)) - 0.011f);        // the tie
    float gold = tclamp01(tsmooth(0.0022f, -0.0022f, d));
    float inner = tclamp01(tsmooth(0.007f, 0.002f, std::fabs(d)));                    // just inside the gold's edge: its shadow line
    // the field: wine, worn, with a sleeve at the pole and a gold line inset from its edges
    float wear = 0.80f + 0.24f*tfbm(u*3.f, v*3.f, 24, 3);
    float r = 0.30f*wear, g = 0.055f*wear, b = 0.085f*wear;
    float sleeve = tclamp01(tsmooth(0.f, -0.006f, xm + W*0.5f - 0.028f));
    r *= 1.f - 0.35f*sleeve; g *= 1.f - 0.35f*sleeve; b *= 1.f - 0.35f*sleeve;
    float exd = std::fmin(std::fabs(xm) - (W*0.5f - 0.042f), std::fabs(ym) - (H*0.5f - 0.036f));
    float border = tclamp01(tsmooth(0.0015f, -0.0015f, std::fabs(exd) - 0.0035f));
    float light = tclamp01(0.55f - xm*1.4f + ym*2.2f);                                 // the gold, lit from the upper left
    float k = std::fmax(gold, border*0.9f), shade = 1.f - 0.5f*inner;
    r += ((0.64f + 0.34f*light)*shade - r)*k; g += ((0.45f + 0.30f*light)*shade - g)*k; b += ((0.17f + 0.15f*light)*shade - b)*k;
    float orb = std::sqrt(xm*xm + ym*ym);                                               // the sun at the heart
    float oc = tclamp01(tsmooth(0.032f, 0.026f, orb)), shine = tclamp01(tsmooth(0.032f, 0.0f, orb));
    r += (0.95f*shade + 0.05f*shine - r)*oc; g += (0.78f*shade + 0.1f*shine - g)*oc; b += (0.40f*shade + 0.1f*shine - b)*oc;
    o[0] = r; o[1] = g; o[2] = b; o[3] = 1.f;
}

// ---------------- the rugs ----------------
inline constexpr float RUG_A = 1.179f;   // the big rug's proportion, 6.6 m × 5.6 m
inline void texRug(float u, float v, float* o){
    static const float NAVY[3] = {0.11f,0.12f,0.21f}, GOLD[3] = {0.70f,0.50f,0.21f},
                       IVORY[3] = {0.82f,0.74f,0.58f}, CRIMSON[3] = {0.48f,0.10f,0.11f};
    float x = u*RUG_A, y = v;
    float c[3] = {0.085f, 0.075f, 0.105f};
    auto mixc = [&](const float* t, float kk){ kk = tclamp01(kk); for (int i = 0; i < 3; i++) c[i] += (t[i] - c[i]) * kk; };
    float ex = std::fmin(x, RUG_A - x), ey = std::fmin(y, 1.f - y), e = std::fmin(ex, ey);
    float along = (ex < ey) ? y : x;
    float pitch = 0.30f, s = (x + y)/pitch, t = (x - y)/pitch;
    float fs = std::fabs(s - std::round(s)), ft = std::fabs(t - std::round(t));
    mixc(GOLD, (1.f - tsmooth(0.f, 0.026f, std::fmin(fs, ft))) * 0.9f);
    float ns = s - std::round(s), nt = t - std::round(t), nr = std::sqrt(ns*ns + nt*nt)*pitch, na = std::atan2(nt, ns);
    mixc(IVORY, tsmooth(0.012f, 0.f, std::fabs(nr - (0.028f + 0.010f*std::cos(na*8.f))))*0.85f);
    float mx = x - RUG_A*0.5f, my = y - 0.5f, mr = std::sqrt(mx*mx + my*my), ma = std::atan2(my, mx);
    float lobed = 0.26f * (1.f + 0.06f*std::cos(ma*16.f));
    float inMed = tsmooth(0.006f, -0.006f, mr - lobed);
    if (inMed > 0.f){
        mixc(NAVY, inMed);
        mixc(GOLD, (1.f - tsmooth(0.f, 0.012f, std::fabs(mr - 0.165f*(1.f + 0.12f*std::cos(ma*16.f)))))*inMed);
        mixc(CRIMSON, (1.f - tsmooth(0.05f, 0.065f, mr))*inMed);
        mixc(IVORY, tsmooth(0.006f, 0.f, std::fabs(mr - 0.09f))*inMed);
    }
    mixc(GOLD, tsmooth(0.009f, 0.f, std::fabs(mr - lobed)) + tsmooth(0.005f, 0.f, std::fabs(mr - lobed + 0.03f))*0.8f);
    for (int sgn = -1; sgn <= 1; sgn += 2){
        float px = mx, py = my - sgn*0.39f, pr = std::sqrt(px*px + py*py), pa = std::atan2(py, px);
        float pl = 0.08f*(1.f + 0.12f*std::cos(pa*8.f)), inp = tsmooth(0.005f, -0.005f, pr - pl);
        if (inp > 0.f){
            mixc(NAVY, inp);
            mixc(GOLD, tsmooth(0.005f, 0.f, std::fabs(pr - pl + 0.018f))*inp);
            mixc(CRIMSON, (1.f - tsmooth(0.015f, 0.025f, pr))*inp);
        }
    }
    float w = 0.30f, X = std::fabs(mx) - (RUG_A*0.5f - 0.165f - w), Y = std::fabs(my) - (0.5f - 0.165f - w);
    if (X > 0.f && Y > 0.f){
        float rad = std::sqrt(X*X + Y*Y);
        mixc(NAVY, tsmooth(-0.004f, 0.004f, rad - w));
        mixc(GOLD, tsmooth(0.008f, 0.f, std::fabs(rad - w))*0.9f);
        mixc(GOLD, tsmooth(0.005f, 0.f, std::fabs(rad - w - 0.04f))*0.6f);
    }
    if (e < 0.012f) mixc(CRIMSON, 1.f);
    else if (e < 0.120f){
        mixc(NAVY, 1.f);
        float ph = std::fmod(along, 0.06f)/0.06f, q = (e - 0.018f)/(0.120f - 0.018f);
        if (ph < 0.f) ph += 1.f;
        float d = 1e9f;
        for (int kk = -1; kk <= 1; kk++){
            float pp = ph + kk;
            d = std::fmin(d, tseg(pp,q, 0.f,0.12f, 1.f,0.12f)); d = std::fmin(d, tseg(pp,q, 0.10f,0.12f, 0.10f,0.75f));
            d = std::fmin(d, tseg(pp,q, 0.10f,0.75f, 0.80f,0.75f)); d = std::fmin(d, tseg(pp,q, 0.80f,0.75f, 0.80f,0.35f));
            d = std::fmin(d, tseg(pp,q, 0.80f,0.35f, 0.40f,0.35f)); d = std::fmin(d, tseg(pp,q, 0.40f,0.35f, 0.40f,0.55f));
        }
        mixc(GOLD, 1.f - tsmooth(0.030f, 0.05f, d));
        mixc(IVORY, tsmooth(0.012f, 0.f, std::fabs(e - 0.018f))*0.9f);
    }
    else if (e < 0.130f) mixc(IVORY, 1.f);
    else if (e < 0.140f) mixc(CRIMSON, 1.f);
    else if (e < 0.148f) mixc(IVORY, 1.f);
    else if (e < 0.165f) mixc(NAVY, 1.f);
    float kk = (0.94f + 0.06f*std::sin(x*760.f)*std::sin(y*760.f)) * (0.90f + 0.16f*tnoise(x*40.f, y*5.f, 4096)) * (0.95f + 0.10f*tnoise(x*260.f, y*260.f, 4096));
    o[0] = c[0]*kk; o[1] = c[1]*kk; o[2] = c[2]*kk; o[3] = 1.f;
}
inline void texRunner(float u, float v, float* o){
    static const float NAVY[3] = {0.10f,0.10f,0.19f}, GOLD[3] = {0.72f,0.53f,0.22f},
                       IVORY[3] = {0.84f,0.76f,0.60f}, CRIMSON[3] = {0.44f,0.08f,0.09f}, DEEP[3] = {0.30f,0.05f,0.06f};
    float c[3] = {CRIMSON[0], CRIMSON[1], CRIMSON[2]};
    auto mixc = [&](const float* t, float kk){ kk = tclamp01(kk); for (int i = 0; i < 3; i++) c[i] += (t[i] - c[i]) * kk; };
    float e = std::fmin(u, 1.f - u), yy = v*3.f/2.2f;
    float s = (u + yy)/0.3409f, t = (u - yy)/0.3409f;
    float fs = std::fabs(s - std::round(s)), ft = std::fabs(t - std::round(t));
    mixc(IVORY, (1.f - tsmooth(0.f, 0.012f, std::fmin(fs, ft)))*0.30f);
    for (int kk = 0; kk < 2; kk++){
        float cy = 0.3409f + kk*0.6818f, dx = u - 0.5f, dy = yy - cy;
        float adx = std::fabs(dx), ady = std::fabs(dy);
        float oct = std::fmax(adx, ady) + 0.4142f*std::fmin(adx, ady);
        if (oct < 0.31f){
            mixc(NAVY, tsmooth(0.006f, -0.006f, oct - 0.26f));
            mixc(GOLD, tsmooth(0.010f, 0.f, std::fabs(oct - 0.26f)));
            float rr = std::sqrt(dx*dx + dy*dy), aa = std::atan2(dy, dx);
            mixc(GOLD, tsmooth(0.010f, 0.f, std::fabs(rr - (0.13f + 0.03f*std::cos(aa*8.f))))*0.95f);
            mixc(CRIMSON, 1.f - tsmooth(0.035f, 0.05f, rr));
        }
    }
    for (int kk = 0; kk < 2; kk++){
        float cy = kk*0.6818f, dx = u - 0.5f, dy = yy - cy;
        float dd = std::fabs(dx) + std::fabs(dy)*0.6f;
        mixc(GOLD, 1.f - tsmooth(0.045f, 0.052f, dd));
        mixc(NAVY, 1.f - tsmooth(0.025f, 0.03f, dd));
    }
    if (e < 0.012f) mixc(DEEP, 1.f);
    else if (e < 0.016f) mixc(IVORY, 1.f);
    else if (e < 0.030f) mixc(CRIMSON, 1.f);
    else if (e < 0.040f) mixc(IVORY, 1.f);
    else if (e < 0.105f){
        mixc(NAVY, 1.f);
        float q = (e - 0.040f)/0.065f, ph = std::fmod(yy, 0.17045f)/0.17045f;
        if (ph < 0.f) ph += 1.f;
        float zig = std::fabs(ph*2.f - 1.f);
        float d = std::fabs(q - 0.5f - 0.30f*(zig - 0.5f)*2.f);
        mixc(GOLD, 1.f - tsmooth(0.05f, 0.10f, d));
        mixc(IVORY, tsmooth(0.03f, 0.f, std::fabs(ph - 0.5f))*tsmooth(0.10f, 0.f, std::fabs(q - 0.5f)));
    }
    else if (e < 0.115f) mixc(IVORY, 1.f);
    else if (e < 0.120f) mixc(GOLD, 1.f);
    float kk = (0.94f + 0.06f*std::sin(u*560.f)*std::sin(v*1900.f)) * (0.92f + 0.12f*tnoise(u*40.f, v*60.f, 4096));
    o[0] = c[0]*kk; o[1] = c[1]*kk; o[2] = c[2]*kk; o[3] = 1.f;
}

// ---------------- papers: an open book, a patent sheet, the work on the easel ----------------
inline void texPages(float u, float v, float* o){
    float n = 0.6f*tfbm(u, v, 6, 4) + 0.4f*tfbm(u, v, 90, 2);
    float k = 0.88f + 0.14f*n;
    float page = u < 0.5f ? 0.f : 1.f, x = u*2.f - page;
    float row = v*22.f, line = std::floor(row);
    float ink = 0.f;
    if (line >= 4 && line <= 18 && line != 9 && line != 14){
        float left = line == 4 || line == 10 || line == 15 ? 0.20f : 0.12f;
        float right = line == 8 || line == 13 || line == 18 ? 0.53f + 0.23f*tnoise(line, page, 37) : 0.88f;
        float syllable = (x - left)*16.f, word = std::floor(syllable);
        float gap = 0.10f + 0.24f*tnoise(word, line + page*23.f, 41);
        ink = tsmooth(0.f, 0.07f, syllable - word) * (1.f - tsmooth(1.f - gap, 1.04f - gap, syllable - word));
        ink *= (1.f - tsmooth(0.075f, 0.16f, std::fabs(row - line - 0.5f))) * tsmooth(left, left + 0.012f, x) * tsmooth(right, right - 0.012f, x);
    }
    float rule = (1.f - tsmooth(0.001f, 0.003f, std::fabs(v - 0.135f))) * tsmooth(0.12f, 0.14f, x) * tsmooth(0.88f, 0.86f, x);
    float r = 0.93f*k, g = 0.89f*k, b = 0.78f*k;
    ink = 0.8f*std::fmax(ink, rule*0.6f);
    r += (0.22f - r)*ink; g += (0.18f - g)*ink; b += (0.16f - b)*ink;
    o[0] = r; o[1] = g; o[2] = b; o[3] = 1.f;
}
inline void texBrevet(float u, float v, float* o){
    float n = 0.6f*tfbm(u, v, 6, 4) + 0.4f*tfbm(u, v, 90, 2);
    float k = 0.90f + 0.12f*n;
    float r = 0.92f*k, g = 0.87f*k, b = 0.74f*k;
    float col = tsmooth(0.12f, 0.16f, u) * tsmooth(0.88f, 0.84f, u) * tsmooth(0.16f, 0.20f, v) * tsmooth(0.80f, 0.76f, v);
    float line = 1.f - tsmooth(0.003f, 0.006f, std::fabs(std::fmod(v, 0.045f) - 0.0225f));
    float print = col * line * stepT(tnoise(u*20.f + 7.f, v*50.f, 4096), 0.38f) * 0.55f;
    float head = tsmooth(0.06f, 0.08f, v) * tsmooth(0.10f, 0.08f, v) * tsmooth(0.18f, 0.22f, u) * tsmooth(0.82f, 0.78f, u);
    float seal = 1.f - tsmooth(0.035f, 0.045f, std::sqrt((u-0.5f)*(u-0.5f) + (v-0.86f)*(v-0.86f)));
    float m = std::fmax(print, head);
    r += (0.20f - r)*m; g += (0.17f - g)*m; b += (0.14f - b)*m;
    r += (0.55f - r)*seal; g += (0.10f - g)*seal; b += (0.10f - b)*seal;
    o[0] = r; o[1] = g; o[2] = b; o[3] = 1.f;
}
inline void texWIP(float u, float v, float* o){
    const float x = (u - 0.5f)*1.25f; // The canvas is 1.00 × 0.80 m.
    const float grain = canvasWeave(u, v);
    const float wash = tfbm(u + 0.34f*v, v, 5, 4);
    const float rag = tnoise(u*8.f - 3.f*v, v*24.f, 29);
    const float umber = tsmooth(0.38f, 0.92f, wash*0.7f + rag*0.3f);
    V3 col = V3{0.10f, 0.19f, 0.27f}*(0.76f + 0.26f*grain + 0.47f*wash)
           + V3{0.26f, 0.13f, 0.04f}*umber;
    const float tooth = 0.86f + 0.14f*grain + 0.10f*tnoise(u*122.f, v*118.f, 41);
    auto stroke = [](float d, float w){ return 1.f - tsmooth(0.66f*w, w, d); };
    auto paint = [&](V3 pigment, float m){ col = col*(1.f - m) + pigment*(tooth*m); };
    auto segment = [&](float x0, float y0, float x1, float y1, float w = 0.009f){
        return stroke(tseg(x, v, x0, y0, x1, y1), w);
    };
    const float inner = std::fmax(std::fabs(x) - 0.535f, std::fabs(v - 0.5f) - 0.365f);
    const float outer = std::fmax(std::fabs(x) - 0.560f, std::fabs(v - 0.5f) - 0.390f);
    float gilt = std::fmax(stroke(std::fabs(inner), 0.004f), stroke(std::fabs(outer), 0.007f));
    for (float y : {0.24f, 0.76f}){
        gilt = std::fmax(gilt, segment(-0.20f, y, -0.034f, y, 0.004f));
        gilt = std::fmax(gilt, segment(0.034f, y, 0.20f, y, 0.004f));
        gilt = std::fmax(gilt, stroke(std::fabs(std::fabs(x) + std::fabs(v - y) - 0.026f), 0.006f));
    }
    paint({0.83f, 0.58f, 0.25f}, gilt);

    // |0> enters each wire. H on the upper wire prepares the superposition;
    // the subsequent upper-control CNOT produces (|00> + |11>)/sqrt(2).
    constexpr float upper = 0.40f, lower = 0.60f, h = -0.18f, gate = 0.064f, cx = 0.19f;
    const float box = std::fmax(std::fabs(x - h), std::fabs(v - upper)) - gate;
    paint({0.47f, 0.20f, 0.13f}, tsmooth(0.004f, -0.004f, box));
    float ink = stroke(std::fabs(box), 0.008f);
    auto draw = [&](float x0, float y0, float x1, float y1){ ink = std::fmax(ink, segment(x0, y0, x1, y1)); };
    draw(-0.375f, upper, h - gate, upper);
    draw(h + gate, upper, 0.46f, upper);
    draw(-0.375f, lower, 0.46f, lower);
    draw(h - 0.026f, upper - 0.033f, h - 0.026f, upper + 0.033f);
    draw(h + 0.026f, upper - 0.033f, h + 0.026f, upper + 0.033f);
    draw(h - 0.026f, upper, h + 0.026f, upper);
    draw(cx, upper, cx, lower + 0.047f);
    const float control = std::sqrt((x - cx)*(x - cx) + (v - upper)*(v - upper));
    ink = std::fmax(ink, 1.f-tsmooth(0.025f,0.030f,control));
    const float target = std::sqrt((x - cx)*(x - cx) + (v - lower)*(v - lower));
    ink = std::fmax(ink, stroke(std::fabs(target - 0.047f), 0.009f));
    for (float y : {upper, lower}){
        draw(-0.505f, y - 0.043f, -0.505f, y + 0.043f);
        const float dx = (x + 0.463f)*1.45f, dy = v - y;
        ink = std::fmax(ink, stroke(std::fabs(std::sqrt(dx*dx + dy*dy) - 0.033f), 0.009f));
        draw(-0.426f, y - 0.043f, -0.406f, y);
        draw(-0.406f, y, -0.426f, y + 0.043f);
    }
    paint({0.95f, 0.86f, 0.67f}, ink);
    o[0] = col.x; o[1] = col.y; o[2] = col.z; o[3] = 1.f;
}

// ---------------- the camp's sprites ----------------
inline void texBlossom(float u, float v, float* o){
    float x = u*2.f - 1.f, y = v*2.f - 1.f;
    float a = 0.f, glow = std::pow(tclamp01(1.f - std::sqrt(x*x*0.9f + y*y*1.4f)), 2.f) * 0.35f;
    for (int k = 0; k < 9; k++){
        float ang = k*2.399f, rad = 0.16f + 0.07f*k;
        float fx = std::cos(ang)*rad*0.9f, fy = std::sin(ang)*rad*0.75f + 0.05f;
        float dx = x - fx, dy = y - fy, d = std::sqrt(dx*dx + dy*dy);
        float petal = std::fabs(std::sin(std::atan2(dy, dx)*2.5f));
        a = std::fmax(a, tsmooth(0.11f + 0.04f*petal, 0.04f, d));
    }
    o[0] = 0.86f; o[1] = 0.80f; o[2] = 1.0f; o[3] = tclamp01(a + glow);
}

// Solid foliage uses opaque, mottled albedo. The grass atlas is a palette: u varies per blade, v is height.
inline void texCypress(float u, float v, float* o){
    const float branching = tnoise(u*24.f + v*13.f,v*17.f,58)*.6f + tnoise(u*29.f - v*22.f,v*21.f,74)*.4f;
    const float comb = tnoise(u*75.f + 19.f*v, v*29.f, 58);
    const float k = (.46f+.49f*branching+.23f*comb)*mixfT(.69f,1.f,tsmooth(.03f,.63f,v));
    o[0] = .14f*k + .035f*branching; o[1] = .32f*k; o[2] = .215f*k; o[3] = 1.f;
}
inline float cypressHeight(float u, float v){
    const float sprays = tnoise(u*45.f + v*9.f, v*23.f, 45);
    const float needles = tnoise(u*90.f - v*15.f, v*63.f, 90);
    return .45f*sprays + .18f*needles;
}
inline float cypressRough(float u, float v){ return .72f + .19f*tnoise(u*17.f,v*25.f,17); }
inline void texCampBlades(float u, float v, float* o){
    const float straw = tsmooth(.73f,.96f,u), light = mixfT(.51f,1.f,tsmooth(.03f,.86f,v));
    const float band = .91f+.09f*tsmooth(.24f,.78f,tnoise(u*20.f,v*3.f,25));
    o[0] = mixfT(.14f+.16f*u,.50f,straw)*light*band;
    o[1] = mixfT(.31f+.17f*u,.48f,straw)*light*band;
    o[2] = mixfT(.18f+.07f*u,.27f,straw)*light;
    o[3] = 1.f;
}

// Five opaque swatches: three angular mountain profiles, valley conifers, then the river.
inline void texBackdrop(float u, float v, float* o){
    int band = std::min(4, (int)(v*5.f));
    float y = v*5.f - band;
    V3 col;
    if (band < 3){
        constexpr float DUSK[3][3] = {{0.105f,0.131f,0.150f}, {0.132f,0.148f,0.178f}, {0.155f,0.171f,0.204f}};
        V3 shade{DUSK[band][0], DUSK[band][1], DUSK[band][2]};
        float faults = tnoise(u*48.f, y*2.7f + band*13.f, 48);
        float strata = tnoise(u*96.f + y*4.f, y*27.f + 6.f*faults, 96);
        float scree = tnoise(u*192.f - y*17.f, y*73.f + 9.f*faults, 192);
        float ribs = tsmooth(0.30f, 0.78f, faults*0.63f + strata*0.37f);
        float relief = 0.78f + (band == 0 ? 0.30f : 0.21f)*ribs + 0.14f*scree;
        float air = 1.f - tsmooth(0.08f, 0.68f, y);
        col = shade*relief + V3{0.047f,0.050f,0.065f}*air;
        col += V3{0.023f,0.023f,0.029f}*tsmooth(0.46f, 1.f, y)*strata;
    } else if (band == 3){
        float k = (0.72f + 0.36f*tsmooth(0.03f, 0.8f, y))*(0.84f + 0.23f*tnoise(u*51.f, y*2.7f, 51));
        col = V3{0.096f,0.126f,0.138f}*k;
    } else {
        float ripples = tnoise(u*146.f, y*9.f, 146)*0.64f + tnoise(u*65.f, y*2.f, 65)*0.36f;
        float bank = tsmooth(0.26f, 0.46f, std::fabs(y - 0.50f));
        V3 stream = V3{0.118f,0.151f,0.177f} + V3{0.055f,0.056f,0.052f}*ripples - V3{0.025f,0.031f,0.028f}*bank;
        col = V3{0.032f,0.043f,0.061f} + (stream - V3{0.032f,0.043f,0.061f})*tsmooth(0.f, 0.14f, u);
    }
    o[0] = col.x; o[1] = col.y; o[2] = col.z; o[3] = 1.f;
}
