#include "curator_ledger.h"
#include "materials.h"

namespace {
// World placement on the flat, curved-front top of the foyer console.
constexpr float Spine = 1.34f, Desktop = .800f;
constexpr float Near = 2.688f, Far = 2.868f;
constexpr float Width = .093f, StackTop = .821f, Hinge = .822f;
constexpr float HalfLeaf = .00045f;

struct Leaf {
    float y;
    V3 across, normal;

    V3 point(float u, float z, float offset = 0.f) const {
        return V3{Spine, y, z} + across*u + normal*offset;
    }

    void face(MeshBuilder& dst, float u0, float u1, float z0, float z1,
              float offset, bool front, int material) const {
        const V3 a = point(u0, z1, offset), b = point(u1, z1, offset);
        const V3 c = point(u1, z0, offset), d = point(u0, z0, offset);
        if (front) dst.quad(a, b, c, d, normal, 0, 0, 1, 1, material);
        else dst.quad(d, c, b, a, -normal, 0, 0, 1, 1, material);
    }
};

Leaf turningLeaf(float progress){
    if (progress <= 0.f) return {Hinge, {-1,0,0}, {0,1,0}};
    if (progress >= 1.f) return {Hinge, {1,0,0}, {0,-1,0}};
    const float theta = 3.14159265359f*progress;
    const float c = std::cos(theta), s = std::sin(theta);
    return {Hinge, {-c,s,0}, {s,c,0}};
}

// Ruled accounting columns with uneven lengths of brown-ink entries. The page
// faces have different numbers of entries, so the new spread reads as a change.
void entries(MeshBuilder& dst, const Leaf& leaf, float offset, bool front, int rows){
    const auto mark = [&](float u0, float u1, float z0, float z1, int mat){
        constexpr float InkScale = Width/.123f;
        leaf.face(dst, u0*InkScale, u1*InkScale, Near + z0, Near + z1, offset, front, mat);
    };
    mark(.018f, .105f, .148f, .150f, M_LEATHER_RED);
    mark(.078f, .079f, .022f, .150f, M_LEATHER_RED);
    mark(.021f, .064f, .159f, .162f, M_WALNUT_DARK);
    for (int i = 0; i < rows; ++i){
        const float z = .136f - i*.014f;
        const float width = .031f + .004f*((i*5 + rows)%6);
        mark(.021f, .021f + width, z, z + .0016f, M_WALNUT_DARK);
        mark(.089f + .003f*(i%3), .105f, z, z + .0016f, M_WALNUT_DARK);
    }
}
} // namespace

void buildCuratorLedger(MeshBuilder& dst){
    constexpr float Edge = Width + .008f;
    dst.box({Spine - Edge, Desktop - .0002f, Near - .006f},
            {Spine + Edge, .806f, Far + .006f}, M_LEATHER_RED);
    for (float side : {-1.f, 1.f}){
        const float inner = Spine + side*.003f, outer = Spine + side*(Width + .002f);
        dst.boxFaces({std::min(inner, outer), .806f, Near - .001f},
                     {std::max(inner, outer), StackTop, Far + .001f}, M_BOOK_EDGE, 15);
        const Leaf stack{StackTop, {side,0,0}, {0,-side,0}};
        const bool front = side < 0.f;
        stack.face(dst, .003f, Width + .002f, Near - .001f, Far + .001f, 0.f, front, M_PAPER);
        entries(dst, stack, front ? .0002f : -.0002f, front, front ? 5 : 8);
    }
    dst.box({Spine - .003f, .806f, Near - .001f}, {Spine + .003f, .818f, Far + .001f}, M_LEATHER);
}

void drawCuratorLedgerPage(MeshBuilder& dst, float progress){
    const Leaf leaf = turningLeaf(progress);
    leaf.face(dst, 0.f, Width, Near, Far, HalfLeaf, true, M_PAPER);
    leaf.face(dst, 0.f, Width, Near, Far, -HalfLeaf, false, M_PAPER);
    entries(dst, leaf, HalfLeaf + .0002f, true, 8);
    entries(dst, leaf, -HalfLeaf - .0002f, false, 6);
}

V3 curatorLedgerGrip(float progress){
    return turningLeaf(progress).point(Width - .009f, Near + .010f);
}
