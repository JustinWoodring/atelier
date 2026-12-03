#!/usr/bin/env python3
"""Export the camp's Belgian balance brewer as indexed glTF, in metres (Y up)."""
import json
from math import cos, hypot, pi, sin, sqrt
from pathlib import Path
import random
import struct

from PIL import Image


NAME = "belgian_balance_siphon"
OUT = Path(__file__).resolve().parents[1] / "assets" / "models" / NAME
TAU = 2 * pi
# sRGB only for the wood image; these factors and the packed ARM maps are linear.
MATERIALS = {
    "Mahogany": ((1, 1, 1, 1), .37, 0),
    "Polished copper": ((.84, .53, .25, 1), .24, .70),
    "Turned brass": ((.81, .60, .32, 1), .33, .64),
    "Blackened brass": ((.19, .125, .067, 1), .46, .53),
    "Handblown glass": ((.79, .91, .85, .24), .16, 0),
    "Ivory porcelain": ((.86, .78, .65, 1), .26, 0),
}


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def unit(v):
    length = sqrt(sum(x*x for x in v))
    return tuple(x / length for x in v)


class Surface:
    def __init__(self):
        self.vertices = []
        self.indices = []

    def strip(self, first, second):
        for a, b, c, d in zip(first, first[1:], second, second[1:]):
            self.indices.extend((a, c, b, b, c, d))

    def revolve(self, origin, profile, sides=32, axis="y"):
        """Closed ends are zero-radius vertices; the profile runs bottom to top."""
        def place(p, offset):
            x, y, z = p
            p = {"y": (x, y, z), "x": (y, -x, z), "z": (x, -z, y)}[axis]
            return tuple(a + b for a, b in zip(p, offset))

        last = None
        for i, (r, y) in enumerate(profile):
            if r == 0:
                ring = [len(self.vertices)]
                self.vertices.append((place((0, y, 0), origin),
                                      place((0, -1 if i == 0 else 1, 0), (0, 0, 0)), (.5, .5)))
            else:
                # Arc-length-independent average of the two neighboring segment normals.
                before = profile[max(0, i-1)]
                after = profile[min(i+1, len(profile)-1)]
                normals = []
                for (ra, ya), (rb, yb) in ((before, (r, y)), ((r, y), after)):
                    if (d := hypot(yb-ya, rb-ra)):
                        normals.append(((yb-ya)/d, (ra-rb)/d))
                nr, ny = (sum(v) for v in zip(*normals))
                d = hypot(nr, ny)
                ring = []
                for j in range(sides + 1):
                    a = TAU*j/sides
                    c, s = cos(a), sin(a)
                    ring.append(len(self.vertices))
                    self.vertices.append((place((r*c, y, r*s), origin),
                                          place((nr*c/d, ny/d, nr*s/d), (0, 0, 0)), (j/sides, i/(len(profile)-1))))
            if last:
                if len(last) == 1:
                    for a, b in zip(ring, ring[1:]):
                        self.indices.extend((last[0], a, b))
                elif len(ring) == 1:
                    for a, b in zip(last, last[1:]):
                        self.indices.extend((a, ring[0], b))
                else:
                    self.strip(last, ring)
            last = ring

    def turn(self, origin, radius, height, axis="y", sides=24):
        bevel = min(.002, height * .18, radius * .18)
        self.revolve(origin, [(0, 0), (radius-bevel, 0), (radius, bevel),
                              (radius, height-bevel), (radius-bevel, height), (0, height)], sides, axis)

    def pipe(self, points, radius, sides=10, depth=None):
        """Sweep a continuous tube. The fixed reference is normal to the bend plane."""
        depth = radius if depth is None else depth
        tangent = sub(points[1], points[0])
        reference = (0, 0, 1) if abs(unit(tangent)[2]) < .8 else (0, 1, 0)
        last = None
        for i, p in enumerate(points):
            direction = unit(sub(points[min(i+1, len(points)-1)], points[max(i-1, 0)]))
            u = unit(cross(reference, direction))
            v = cross(u, direction)
            ring = []
            for j in range(sides+1):
                a = TAU*j/sides
                normal = unit(tuple(x*cos(a)/radius + y*sin(a)/depth for x, y in zip(u, v)))
                position = tuple(q + x*radius*cos(a) + y*depth*sin(a) for q, x, y in zip(p, u, v))
                ring.append(len(self.vertices))
                self.vertices.append((position, normal, (j/sides, i/(len(points)-1))))
            if last:
                self.strip(last, ring)
            last = ring

    def plinth(self, profile, cap=True):
        """Stack rounded rectangular sections; project the long-grain veneer along X."""
        last = None
        for i, (x, y, z, radius) in enumerate(profile):
            a = profile[max(0, i-1)]
            b = profile[min(i+1, len(profile)-1)]
            ring = []
            for corner in range(4):
                middle = (corner + .5)*pi/2
                for k in range(7):
                    angle = corner*pi/2 + k*pi/12
                    c, s = cos(angle), sin(angle)
                    px = (x-radius)*(1 if cos(middle) > 0 else -1) + radius*c
                    pz = (z-radius)*(1 if sin(middle) > 0 else -1) + radius*s
                    n = unit((c*(b[1]-a[1]), (a[0]-b[0])*c*c + (a[2]-b[2])*s*s, s*(b[1]-a[1])))
                    ring.append(len(self.vertices))
                    self.vertices.append(((px, y, pz), n, (.5 + px/.74, .5 + pz*.75 + y*7)))
            ring.append(ring[0])
            if last:
                self.strip(last, ring)
            elif cap:
                self.deck(ring, y, -1)
            last = ring
        if cap:
            self.deck(last, profile[-1][1], 1)

    def deck(self, boundary, y, up):
        start = len(self.vertices)
        self.vertices.append(((0, y, 0), (0, up, 0), (.5, .5)))
        for index in boundary:
            x, _, z = self.vertices[index][0]
            self.vertices.append(((x, y, z), (0, up, 0), (.5 + x/.74, .5 + z/.32)))
        for i in range(start+1, len(self.vertices)-1):
            self.indices.extend((start, i+1, i) if up > 0 else (start, i, i+1))


def curved(points, subdivisions=4):
    """Catmull–Rom centerline through measured locations of the tube fittings."""
    path = []
    for i, (b, c) in enumerate(zip(points, points[1:])):
        a, d = points[max(0, i-1)], points[min(len(points)-1, i+2)]
        for j in range(subdivisions):
            t = j/subdivisions
            path.append(tuple(.5*(2*y + (-x + z)*t + (2*x - 5*y + 4*z - w)*t*t
                                  + (-x + 3*y - 3*z + w)*t*t*t) for x, y, z, w in zip(a, b, c, d)))
    return path + points[-1:]


def model():
    def part(*names):
        return {name: Surface() for name in names}

    fixed = part("Mahogany", "Turned brass", "Blackened brass", "Handblown glass", "Ivory porcelain")
    wood, brass, dark, glass, porcelain = fixed.values()
    balance = part("Polished copper", "Turned brass", "Blackened brass")
    snuffer = part("Turned brass", "Blackened brass")
    tap = part("Turned brass", "Ivory porcelain")

    # Rounded mahogany plinth with a fine brass edge below the bead.
    wood.plinth([(.342,.014,.140,.028),(.353,.017,.151,.033),(.363,.022,.159,.037),
                 (.364,.027,.160,.037),(.358,.032,.154,.034),(.357,.047,.153,.034),
                 (.354,.054,.150,.032),(.346,.061,.142,.028),(.338,.063,.134,.025)])
    brass.plinth([(.358,.041,.154,.034),(.358,.044,.154,.034)], cap=False)
    for x in (-.291, .291):
        for z in (-.106, .106):
            brass.revolve((x, 0, z), [(0,0),(.023,0),(.029,.002),(.029,.006),
                                     (.024,.009),(.020,.011),(.020,.014),(.024,.017),(0,.017)], 20)
    brass.turn((0,.030,.158), .009, .004, axis="z", sides=22)
    dark.turn((0,.030,.162), .005, .002, axis="z", sides=16)

    # Front axle post and the tall open-loop carrying handle behind it.
    brass.revolve((0,.063,.027), [(0,0),(.029,0),(.028,.007),(.019,.011),(.012,.015),
                  (.011,.273),(.017,.286),(.019,.294),(.017,.308),(0,.316)], 24)
    brass.turn((0,.363,-.024), .019, .116, axis="z", sides=24)
    dark.turn((0,.363,.091), .014, .007, axis="z", sides=20)
    brass.turn((0,.363,.098), .010, .006, axis="z", sides=20)
    brass.turn((-.018,.063,-.085), .025, .012, sides=24)
    brass.pipe([(-.018,.072,-.085),(-.018,.472,-.085)], .011, 16)
    brass.pipe(curved([(-.018,.430,-.085),(-.019,.549,-.085),(-.013,.610,-.085),
                       (.005,.646,-.085),(.035,.657,-.085),(.065,.646,-.085),
                       (.081,.614,-.085),(.080,.566,-.085)], 4), .006, 12, depth=.020)

    # The left counterweight and vertical boiler rock together about the front axle.
    copper, arm, aged = balance.values()
    arm.pipe(curved([(-.324,.361,.153),(-.254,.351,.151),(-.146,.353,.136),
                     (-.066,.360,.092),(0,.363,.048),(.079,.373,.039),(.127,.391,.017)], 3), .011, 12)
    arm.revolve((-.323,.361,.151), [(0,-.035),(.022,-.027),(.032,-.014),(.034,0),
                                    (.032,.014),(.022,.027),(0,.035)], 24)
    arm.turn((-.298,.361,.151), .015, .030, axis="x", sides=16)
    arm.pipe(curved([(.126,.386,.018),(.126,.412,-.001),(.117,.462,-.021),
                     (.098,.495,-.022),(.066,.505,-.021),(.041,.486,-.020),
                     (.025,.422,-.019),(0,.363,-.020)], 3), .0085, 10)

    # Spun cylindrical boiler, domed lid, stacked finial and serving tap.
    copper.revolve((.204,.236,-.003), [(0,0),(.080,0),(.090,.005),(.095,.016),
                     (.095,.199),(.094,.209),(.098,.213),(.095,.218),(.089,.222),(0,.222)], 32)
    arm.revolve((.204,.454,-.003), [(0,0),(.090,0),(.102,.003),(.102,.007),
                    (.094,.011),(.072,.019),(.049,.026),(.026,.029),(0,.029)], 32)
    arm.revolve((.204,.481,-.003), [(0,0),(.024,0),(.025,.006),(.018,.009),(.016,.023),
                     (.020,.028),(.020,.032),(.011,.034),(.007,.041),(.011,.047),
                     (.008,.053),(0,.056)], 20)
    arm.turn((.122,.393,.019), .017, .018, axis="x", sides=18)
    arm.turn((.204,.281,.074), .024, .036, axis="z", sides=22)
    arm.pipe(curved([(.204,.281,.098),(.204,.281,.151),(.204,.268,.202),
                     (.204,.226,.222),(.204,.207,.222)], 3), .010, 10)
    arm.revolve((.204,.196,.222), [(.008,0),(.012,0),(.014,.003),(.013,.007),(.010,.016),(.008,.016)], 20)
    arm.turn((.204,.278,.150), .009, .030, sides=16)
    aged.turn((.160,.267,.088), .007, .076, sides=12)
    for y in (.261,.342):
        arm.turn((.160,y,.087), .010, .007, sides=14)

    knob, handle = tap.values()
    knob.turn((.174,.310,.150), .006, .060, axis="x", sides=12)
    for x in (.168,.224):
        handle.revolve((x,.310,.150), [(0,0),(.009,0),(.012,.005),(.011,.011),(.007,.015),(0,.016)], 14, "x")

    # Round ivory spirit jar and a separate spring-loaded cap beneath the boiler.
    porcelain.revolve((.203,.063,-.003), [(0,0),(.044,0),(.062,.004),(.069,.014),
                       (.070,.045),(.064,.062),(.048,.073),(.033,.077),(0,.077)], 32)
    brass.revolve((.203,.132,-.003), [(0,0),(.038,0),(.039,.004),(.034,.011),
                                      (.029,.026),(.018,.032),(0,.032)], 28)
    dark.turn((.203,.161,-.003), .004, .010, sides=12)
    brass.pipe(curved([(.140,.068,.040),(.140,.103,.040),(.146,.153,.040),(.150,.161,.018)], 3), .004, 8)
    brass.turn((.150,.161,-.023), .009, .046, axis="z", sides=16)
    cap, link = snuffer.values()
    link.pipe(curved([(.150,.161,-.003),(.167,.178,-.003),(.188,.176,-.003)], 3), .005, 8)
    cap.revolve((.203,.164,-.003), [(0,0),(.019,0),(.022,.004),(.020,.010),(.014,.015),(0,.017)], 22)
    arm.pipe(curved([(.115,.370,.017),(.112,.304,.035),(.116,.244,.047),(.127,.166,.029)], 3), .0035, 8)

    # The chamber, gauze filter and upper connection stay fixed on the plinth.
    vessel = (-.211,.063,.013)
    brass.revolve(vessel, [(0,0),(.067,0),(.075,.004),(.074,.011),(.067,.015),
                           (.062,.020),(.053,.023),(0,.023)], 36)
    glass.revolve(vessel, [(0,.010),(.048,.010),(.055,.015),(.053,.022),(.032,.028),
                           (.025,.034),(.030,.043),(.031,.053),(.025,.064),(.026,.071),
                           (.049,.080),(.075,.099),(.090,.129),(.096,.159),(.095,.192),
                           (.085,.225),(.080,.254),(.084,.272),(.088,.287),(.081,.289),
                           (.076,.272),(.072,.254),(.080,.222),(.090,.190),(.091,.160),
                           (.085,.130),(.070,.102),(.045,.080),(.024,.065),(0,.065)], 44)
    dark.revolve(vessel, [(0,.066),(.023,.066),(.036,.077),(.032,.079),(0,.079)], 28)
    dark.turn((-.211,.347,.013), .084, .005, sides=32)
    brass.revolve((-.211,.350,.013), [(0,0),(.084,0),(.091,.003),(.087,.008),(.075,.014),
                                     (.052,.021),(.028,.029),(.014,.032),(0,.033)], 36)
    brass.revolve((-.211,.381,.013), [(0,0),(.017,0),(.014,.006),(.009,.010),(.013,.015),
                                     (.012,.022),(.016,.026),(.010,.029),(.007,.036),
                                     (.010,.043),(.007,.048),(0,.050)], 20)
    brass.pipe([(-.211,.141,.013),(-.211,.361,.013)], .006, 10)
    dark.turn((-.211,.140,.013), .012, .008, sides=16)
    brass.pipe(curved([(0,.363,-.020),(-.021,.390,-.019),(-.037,.419,-.016),
                       (-.051,.438,-.014)], 3), .008, 10)
    brass.pipe(curved([(-.134,.438,-.014),(-.158,.432,-.009),(-.180,.416,-.005),
                       (-.192,.385,.004)], 3), .008, 10)
    glass.pipe([(-.134,.438,-.014),(-.051,.438,-.014)], .009, 16)
    for x in (-.139,-.056):
        brass.turn((x,.438,-.014), .012, .010, axis="x", sides=18)
    return {"Belgian balance siphon": fixed}, {"Balance": balance, "Snuffer": snuffer, "Tap": tap}


def export(parts, name, materials, textures, images):
    OUT.mkdir(parents=True, exist_ok=True)
    meshes = []
    binary = bytearray()
    views, accessors = [], []

    material_ids = {m["name"]: i for i, m in enumerate(materials)}

    def accessor(values, kind, fmt="f", bounds=False):
        binary.extend(b"\0" * (-len(binary) % 4))
        start = len(binary)
        for v in values:
            binary.extend(struct.pack("<" + fmt*len(v), *v))
        views.append({"buffer": 0, "byteOffset": start, "byteLength": len(binary)-start,
                      "target": 34963 if fmt == "H" else 34962})
        desc = {"bufferView": len(views)-1, "componentType": 5123 if fmt == "H" else 5126,
                "count": len(values), "type": kind}
        if bounds:
            desc["min"] = [min(c) for c in zip(*values)]
            desc["max"] = [max(c) for c in zip(*values)]
        accessors.append(desc)
        return len(accessors)-1
    for part in parts.values():
        primitives = []
        for finish, surface in part.items():
            p, n, uv = zip(*surface.vertices)
            primitives.append({"attributes": {"POSITION": accessor(p, "VEC3", bounds=True),
                                              "NORMAL": accessor(n, "VEC3"), "TEXCOORD_0": accessor(uv, "VEC2")},
                               "indices": accessor([(j,) for j in surface.indices], "SCALAR", "H"),
                               "material": material_ids[finish]})
        meshes.append({"primitives": primitives})

    nodes = [{"name": label, "mesh": i} for i, label in enumerate(parts)]
    document = {"asset": {"version": "2.0", "generator": "Atelier tools/make_siphon.py", "copyright": "CC0 1.0"},
                "scene": 0, "scenes": [{"nodes": list(range(len(nodes)))}], "nodes": nodes,
                "meshes": meshes, "materials": materials, "textures": textures, "images": images,
                "buffers": [{"uri": name + ".bin", "byteLength": len(binary)}],
                "bufferViews": views, "accessors": accessors}
    (OUT / (name + ".bin")).write_bytes(binary)
    (OUT / (name + "_1k.gltf")).write_text(json.dumps(document, indent=2) + "\n")


def make_materials():
    (OUT / "textures").mkdir(parents=True, exist_ok=True)
    materials, images, textures = [], [], []

    def image(filename):
        images.append({"uri": f"textures/{filename}"})
        textures.append({"source": len(images)-1})
        return {"index": len(textures)-1}
    # Dessendre and standard glTF viewers both consume these linear roughness/metallic maps.
    Image.new("RGB", (4, 4), "white").save(OUT / "textures/neutral.png")
    white = image("neutral.png")
    rng = random.Random(61)
    grain = Image.new("RGB", (256, 128))
    for y in range(grain.height):
        for x in range(grain.width):
            v = y + 2.4*sin(x/38 + y/16) + 1.9*sin(x/67-y/13)
            rings = 6*sin(v*.47 + .52*sin(v*.36)) + 4*cos(v*1.32) + 2*sin(v*2.36)
            shade = rings + 8*sin(v*.098+x*.009) + 5*sin(v*.24-x*.016) + rng.uniform(-3,3)
            grain.putpixel((x,y), (int(126+shade), int(67+.72*shade), int(40+.52*shade)))
    grain.save(OUT / "textures/walnut.jpg", quality=87, optimize=True)
    walnut = image("walnut.jpg")

    for i, (name, (color, rough, metal)) in enumerate(MATERIALS.items()):
        filename = f"finish_{i}.png"
        Image.new("RGB", (4, 4), (255, round(rough*255), round(metal*255))).save(OUT / "textures" / filename)
        arm = image(filename)
        m = {"name": name, "pbrMetallicRoughness": {"baseColorFactor": color,
             "baseColorTexture": walnut if i == 0 else white, "metallicRoughnessTexture": arm},
             "occlusionTexture": arm}
        if color[3] < 1:
            m["alphaMode"] = "BLEND"
        materials.append(m)
    return materials, textures, images


if __name__ == "__main__":
    fixed, moving = model()
    points = [p for surface in next(iter(fixed.values())).values() for p, _, _ in surface.vertices]
    bounds = tuple((round(min(axis), 6), round(max(axis), 6)) for axis in zip(*points))
    # Dessendre normalizes static props against this box. Keep the metre-authored
    # moving parts and fixed body in the same coordinate system (src/siphon.cpp).
    assert bounds == ((-.364,.364), (0.,.663), (-.160,.164)), bounds
    finishes = make_materials()
    export(fixed, NAME, *finishes)
    export(moving, "rig", *finishes)
