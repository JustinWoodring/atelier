#pragma once
#include "builders.h"

namespace curatorScene {
inline constexpr float radius = .255f; // body footprint, not the suspended coat and swinging elbows
inline constexpr float maxSight = 5.f;
inline constexpr float portalIn = FZ1 - radius - .04f, portalOut = EZ1 + radius + .04f;

inline float turn(float from,float to){ return std::remainder(to-from,2.f*PI); }
inline V3 mix(V3 a,V3 b,float t){ return a+(b-a)*t; }
inline float horizontal2(V3 d){ return d.x*d.x+d.z*d.z; }
inline bool inPortal(float z){ return z > portalIn && z < portalOut; }

struct Route {
    struct Sample { V3 pos; float s; };
    std::vector<Sample> samples;

    void build(V3 desk,V3 camp){
        desk.y = camp.y = 0.f;
        // Go around the tip of the open east door leaf before turning to the desk.
        // The west edge of the coffee table is the clear side on the camp approach.
        const V3 knots[]{desk,{.68f,0,1.78f},{.38f,0,1.88f},{.26f,0,2.21f},{.26f,0,4.76f},{0,0,5.54f},
                        {0,0,7.22f},{-.92f,0,8.18f},{-3.87f,0,9.62f},{-4.02f,0,10.05f},
                        {-4.02f,0,11.44f},{-3.80f,0,11.80f},camp};
        samples.clear();
        samples.reserve(2+8*(NP(knots)-2));
        samples.push_back({desk,0.f});
        const auto append = [&](V3 p){ samples.push_back({p,samples.back().s+len(p-samples.back().pos)}); };
        for (int i=1; i+1<NP(knots); ++i){
            const V3 p = knots[i], back = knots[i-1]-p, next = knots[i+1]-p;
            const V3 a = p + norm(back)*std::min(.28f,.38f*len(back));
            const V3 b = p + norm(next)*std::min(.28f,.38f*len(next));
            for (int j=0; j<8; ++j){
                const float t = j/7.f;
                append(mix(mix(a,p,t),mix(p,b,t),t));
            }
        }
        append(camp);
    }

    float length() const { return samples.back().s; }
    V3 at(float s) const {
        const auto b = std::upper_bound(samples.begin()+1,samples.end()-1,s,
            [](float d,const Sample& p){ return d < p.s; });
        const auto& a = b[-1];
        return mix(a.pos,b->pos,clampf((s-a.s)/(b->s-a.s),0.f,1.f));
    }

    float heading(float s,int direction) const {
        const V3 d = at(s+.12f)-at(s-.12f);
        return std::atan2(direction*d.x,direction*d.z);
    }
};

inline bool staticBlocked(const World& w,V3 pos){
    constexpr float reach = radius+.005f;
    for (const Collider& c : w.cols){
        const float x = pos.x-clampf(pos.x,c.x0,c.x1), z = pos.z-clampf(pos.z,c.z0,c.z1);
        if (x*x+z*z < reach*reach) return true;
    }
    return false;
}

inline bool visitorBlocks(V3 pos,const DynState& st){
    constexpr float reach = radius+VISITOR_RADIUS+.02f;
    return horizontal2(pos-st.player) < reach*reach || horizontal2(pos-st.eye) < reach*reach;
}

inline bool visitorAtPortal(const DynState& st){
    const auto inLane = [](V3 p){
        return p.z > portalIn-.23f && p.z < portalOut+.23f && std::fabs(p.x-.26f) < radius+VISITOR_RADIUS+.02f;
    };
    return inLane(st.player) || inLane(st.eye);
}

struct Bounds { V3 lo, hi; };
inline V3 lower(V3 a,V3 b){ return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)}; }
inline V3 upper(V3 a,V3 b){ return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)}; }
inline float axis(V3 p,int k){ return k == 0 ? p.x : k == 1 ? p.y : p.z; }

struct Segment {
    V3 from, delta;
    float inverse[3];
    Segment(V3 a,V3 b) : from(a), delta(b-a) {
        for (int k=0; k<3; ++k){
            const float d = axis(delta,k);
            inverse[k] = std::fabs(d) < 1.e-6f ? 0.f : 1.f/d;
        }
    }
    bool hits(const Bounds& b) const {
        float enter = .007f, exit = .993f;
        for (int k=0; k<3; ++k){
            const float x = axis(from,k), a = axis(b.lo,k)-x, z = axis(b.hi,k)-x;
            if (inverse[k] == 0.f){ if (a > 0.f || z < 0.f) return false; }
            else {
                const float t = a*inverse[k], u = z*inverse[k];
                enter = std::max(enter,std::min(t,u)); exit = std::min(exit,std::max(t,u));
                if (enter > exit) return false;
            }
        }
        return true;
    }
};

// A small local BVH of opaque static triangles preserves actual wall apertures, at eye height.
// Furniture uses its existing placed glTF bounds; detail LOD, glass and dynamic effects are excluded.
class Sight {
    struct Triangle { V3 a, ab, ac; Bounds bounds; };
    struct Node { Bounds bounds; size_t first, last, right = 0; }; // branch children are first and right
    std::vector<Triangle> triangles;
    std::vector<Node> nodes;

    size_t build(size_t first,size_t last){
        Bounds bounds = triangles[first].bounds;
        for (size_t i=first+1; i<last; ++i){
            bounds.lo = lower(bounds.lo,triangles[i].bounds.lo); bounds.hi = upper(bounds.hi,triangles[i].bounds.hi);
        }
        const size_t i = nodes.size();
        nodes.push_back({bounds,first,last});
        if (last-first > 8){
            const V3 span = bounds.hi-bounds.lo;
            const int k = span.x > span.z ? (span.x > span.y ? 0 : 1) : (span.z > span.y ? 2 : 1);
            const size_t mid = (first+last)/2;
            std::nth_element(triangles.begin()+first,triangles.begin()+mid,triangles.begin()+last,
                [k](const Triangle& a,const Triangle& b){
                    return axis(a.bounds.lo+a.bounds.hi,k) < axis(b.bounds.lo+b.bounds.hi,k);
                });
            const size_t a = build(first,mid), b = build(mid,last);
            nodes[i].first = a; nodes[i].right = b;
        }
        return i;
    }

    static bool hits(const Segment& ray,const Triangle& t){
        const V3 p = cross(ray.delta,t.ac), d = ray.from-t.a, q = cross(d,t.ab);
        const float det = dot(t.ab,p);
        if (std::fabs(det) < 1.e-9f) return false;
        const float inv = 1.f/det, u = dot(d,p)*inv, v = dot(ray.delta,q)*inv;
        if (u < -.00001f || v < -.00001f || u+v > 1.00001f) return false;
        const float s = dot(t.ac,q)*inv;
        return s > .007f && s < .993f;
    }

    bool occluded(const Segment& ray,size_t i) const {
        const Node& n = nodes[i];
        if (!ray.hits(n.bounds)) return false;
        if (n.right) return occluded(ray,n.first) || occluded(ray,n.right);
        for (size_t j=n.first; j<n.last; ++j) if (hits(ray,triangles[j])) return true;
        return false;
    }

public:
    void prepare(const MeshBuilder& mesh){
        triangles.clear(); nodes.clear();
        const auto pos = [](const Vert& v){ return V3{v.px,v.py,v.pz}; };
        for (size_t i=0; i+2<mesh.v.size(); i+=3){
            const auto& v = mesh.v[i];
            const int material = (int)v.mt;
            if (material == M_CONTACT) continue;
            const auto mode = matDef(material).mode;
            if (mode == MM_GLASS || mode == MM_CARD || mode == MM_SKY || mode == MM_UNLIT) continue;
            const V3 a = pos(v), b = pos(mesh.v[i+1]), c = pos(mesh.v[i+2]);
            const V3 lo = lower(lower(a,b),c), hi = upper(upper(a,b),c);
            if (lo.x > 7.f || hi.x < -10.f || lo.z > 18.f || hi.z < -4.f || lo.y > 2.45f || hi.y < .35f) continue;
            triangles.push_back({a,b-a,c-a,{lo,hi}});
        }
        if (!triangles.empty()) build(0,triangles.size());
    }

    bool clear(V3 mask,V3 eye,const World& w) const {
        const Segment ray(mask,eye);
        if (!nodes.empty() && occluded(ray,0)) return false;
        for (const PropBounds& b : w.propBounds) if (ray.hits({b.lo,b.hi})) return false;
        return true;
    }
};
}
