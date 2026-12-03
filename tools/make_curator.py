#!/usr/bin/env python3
"""Original Curator control cages, in metres (+Y up, +Z front).

Used only to seed the editable Blender source. Normal exports read the .blend.
"""
from collections import defaultdict
from math import cos, pi, sin, sqrt

vertices, faces = [], defaultdict(list)

JOINTS = ('Pelvis','Chest','Neck','MantleHem','RightSkirt','LeftSkirt',
          'RightShoulder','RightElbow','RightWrist','LeftShoulder','LeftElbow','LeftWrist',
          'RightHip','RightKnee','RightFoot','LeftHip','LeftKnee','LeftFoot')
JOINT_ID = {name:i for i,name in enumerate(JOINTS)}

def sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def cross(a, b):
    return a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]


def mean(items):
    items = list(items)
    return tuple(sum(col)/len(items) for col in zip(*items))


def subdivide(points, quads):
    """One Catmull–Clark pass, including open sewn edges and holes."""
    edges, rings, around = {}, defaultdict(set), defaultdict(list)
    for f, (loop, _) in enumerate(quads):
        for a, b in zip(loop, loop[1:] + loop[:1]):
            edges.setdefault(tuple(sorted((a, b))), []).append(f)
            rings[a].add(b)
            rings[b].add(a)
            around[a].append(f)
    centres = [mean(points[i] for i in loop) for loop, _ in quads]
    updated = []
    for i, p in enumerate(points):
        ring = sorted(rings[i]); n = len(ring)
        border = [j for j in ring if len(edges[tuple(sorted((i, j)))]) == 1]
        if len(border) == 2:
            updated.append(mean([p]*6 + [points[j] for j in border]))
        elif n == 0 or border:
            updated.append(p)
        else:
            f, r = mean(centres[j] for j in around[i]), mean(mean((p, points[j])) for j in ring)
            updated.append(tuple((a + 2*b + (n-3)*c)/n for a,b,c in zip(f, r, p)))
    edge_index = {}
    for (a,b), near in edges.items():
        edge_index[a,b] = len(updated)
        updated.append(mean([points[a], points[b]] + ([centres[j] for j in near] if len(near) == 2 else [])))
    first = len(updated)
    updated.extend(centres)
    loops = []
    for f, (q, mat) in enumerate(quads):
        for j, i in enumerate(q):
            loops.append(((i, edge_index[tuple(sorted((i,q[(j+1) % len(q)])))], first+f,
                           edge_index[tuple(sorted((i,q[j-1])))]), mat))
    return updated, loops


def blend(y, lo, hi):
    u = max(0, min(1, (y-lo)/(hi-lo)))
    return u*u*(3-2*u)


def rigid(joint):
    return lambda p: (joint, joint, 0)


def weighted(a, b, lo, hi):
    return lambda p: (a, b, blend(p[1], lo, hi))


coat = weighted('Pelvis', 'Chest', .99, 1.26)
mantle = weighted('MantleHem', 'Chest', 1.11, 1.48)
head = rigid('Neck')


def add(points, loops, skin, level=1, uv=lambda p: (0, 0), rim=0, weights=None):
    if weights is not None:
        def control(p, binding):
            a,b,w = binding
            influence = [0.]*len(JOINTS)
            influence[JOINT_ID[a]] += 1-w
            influence[JOINT_ID[b]] += w
            return (*p,*influence)
        points = [control(p,binding) for p,binding in zip(points,weights)]
    for _ in range(level):
        points, loops = subdivide(points, loops)
    if weights is not None:
        assert not rim
        weights = [list(zip(JOINTS,p[3:])) for p in points]
        points = [p[:3] for p in points]
    if rim:
        boundary = {}
        for loop, mat in loops:
            for a,b in zip(loop,loop[1:]+loop[:1]):
                key = tuple(sorted((a,b)))
                boundary[key] = None if key in boundary else (a,b,mat)
        inset = {}
        def back(i):
            if i not in inset:
                x,y,z = points[i]
                inset[i] = len(points)
                points.append((x,y,z-rim))
            return inset[i]
        for edge in boundary.values():
            if edge:
                a,b,mat = edge
                loops.append(((b,a,back(a),back(b)),mat))
    triangles = [(mat,(loop[0],loop[n],loop[n+1])) for loop, mat in loops for n in range(1,len(loop)-1)]
    normals = [[0.,0.,0.] for _ in points]
    for _, (a,b,c) in triangles:
        n = cross(sub(points[b], points[a]), sub(points[c], points[a]))
        for i in (a,b,c):
            for k in range(3):
                normals[i][k] += n[k]
    base = len(vertices)
    for i, (p,n) in enumerate(zip(points,normals)):
        size = sqrt(sum(x*x for x in n))
        if not size:
            raise ValueError(f'unused or degenerate cage point: {p}')
        if weights is None:
            a,b,w = skin(p)
            influences = [(a,1-w),(b,w)]
        else:
            influences = weights[i]
        strongest = sorted(((joint,w) for joint,w in influences if w>0),key=lambda item: -item[1])[:4]
        joints = [joint for joint,_ in strongest]
        total = sum(w for _,w in strongest)
        buckets = [int(255*w/total+.5) for _,w in strongest[1:]]
        buckets += [0]*(3-len(buckets))
        joints += [joints[0]]*(4-len(joints))
        vertices.append((*[round(x*1000) for x in p], *[round(x*32767/size) for x in n],
                         *[round(q*65535) for q in uv(p)], tuple(joints), tuple(buckets)))
    for mat, tri in triangles:
        faces[mat].extend(base+i for i in tri)


def grid(rows, mat, skin, *, close=False, holes=(), caps=False, flip=False, level=1, uv=lambda p: (0,0), rim=0):
    n = len(rows[0]); points = [p for row in rows for p in row]
    assert all(len(row) == n for row in rows)
    loops = []
    for i in range(len(rows)-1):
        for j in range(n if close else n-1):
            if (i,j) in holes:
                continue
            k = (j+1) % n
            loops.append(((i*n+j,i*n+k,(i+1)*n+k,(i+1)*n+j), mat(i,j) if callable(mat) else mat))
    if caps:
        loops += [(tuple(reversed(range(n))),mat(0,0) if callable(mat) else mat),
                  (tuple(range(len(points)-n,len(points))),mat(len(rows)-2,0) if callable(mat) else mat)]
    if flip:
        loops = [(tuple(reversed(loop)),m) for loop,m in loops]
    add(points,loops,skin,level,uv,rim)


def panel(points, quads, mat, skin, *, flip=False, level=0):
    add(points, [(tuple(reversed(q)) if flip else q, mat) for q in quads],skin,level)


def jacket_row(y, front, lapel, chest, side, shoulder, back):
    half = [(0,front),lapel,chest,side,shoulder,(0,back)]
    return [(x,y,z) for x,z in half + [(-x,z) for x,z in half[-2:0:-1]]]

def bridge(loops, lower, upper, material, flip=False):
    assert len(lower) == len(upper)
    for i in range(len(lower)):
        j = (i+1) % len(lower)
        face = (lower[i],lower[j],upper[j],upper[i])
        loops.append((face[::-1] if flip else face, material(i) if callable(material) else material))


def cap(loops, ring, material, flip=False):
    loops.append((tuple(reversed(ring)) if flip else tuple(ring),material))


def append_rings(points, loops, rows, material, flip):
    rings = []
    for i,row in enumerate(rows):
        ring = tuple(range(len(points),len(points)+len(row)))
        points.extend(row)
        if rings:
            bridge(loops,rings[-1],ring,material(i-1) if callable(material) else material,flip)
        rings.append(ring)
    return rings


def sew_body(torso, limbs):
    """One closed body cage: armholes share vertices with sleeves; legs share a pelvis."""
    points, loops = [p for row in torso for p in row], []
    weights = [coat(p) for p in points]
    ring_size = len(torso[0])
    def at(i,j):
        return i*ring_size+j%ring_size
    armholes = {(i,j) for i in (4,5) for j in (2,3,6,7)}
    for i in range(len(torso)-1):
        for j in range(ring_size):
            if (i,j) not in armholes:
                loops.append(((at(i,j),at(i,j+1),at(i+1,j+1),at(i+1,j)),'SUIT'))
    cap(loops,[at(len(torso)-1,j) for j in range(ring_size)],'SUIT')

    saddle_back, saddle_front = len(points), len(points)+1
    points.extend([(0,.830,-.073),(0,.807,.027)])
    weights.extend([('Pelvis','Pelvis',0)]*2)
    for side,sleeve,leg in limbs:
        flip = side < 0
        limb = 'Right' if flip else 'Left'
        def joint(i,j):
            return at(i,side*j)
        armhole = [joint(5,2),joint(6,2),joint(6,3),joint(6,4),
                   joint(5,4),joint(4,4),joint(4,3),joint(4,2)]
        for i in armhole:
            x,y,_ = points[i]
            weights[i] = ('Chest',limb+'Shoulder',.62*blend(abs(x),.132,.226)*blend(y,1.40,1.52))
        cuffs = append_rings(points,loops,sleeve,lambda i: 'CURATOR_LAPEL' if i==0 else 'SUIT',flip)
        for ring in cuffs:
            for i in ring:
                y = points[i][1]
                if y < 1.03:
                    weights.append((limb+'Wrist',limb+'Elbow',blend(y,.957,1.030)))
                else:
                    weights.append((limb+'Elbow',limb+'Shoulder',blend(y,1.113,1.328)))
        bridge(loops,cuffs[-1],armhole,'SUIT',flip)
        cap(loops,cuffs[0],'SUIT',not flip)
        ankles = append_rings(points,loops,leg,'SUIT',flip)
        for ring in ankles:
            for i in ring:
                y = points[i][1]
                if y < .31:
                    weights.append((limb+'Foot',limb+'Knee',blend(y,.17,.28)))
                else:
                    weights.append((limb+'Knee',limb+'Hip',blend(y,.447,.641)))
        pelvis = [joint(0,i) for i in (1,2,3,4,5)]+[saddle_back,saddle_front,joint(0,0)]
        bridge(loops,ankles[-1],pelvis,'SUIT',flip)
        cap(loops,ankles[0],'SUIT',not flip)

    # Closed and consistently wound, with no coincident union surfaces at a joint.
    edges = defaultdict(list)
    for face,_ in loops:
        for a,b in zip(face,face[1:]+face[:1]):
            edges[tuple(sorted((a,b)))].append(a)
    assert all(len(v)==2 and v[0]!=v[1] for v in edges.values()), 'unsewn body seam'
    order = sorted({v for face,_ in loops for v in face})
    renumber = {original:i for i,original in enumerate(order)}

    add([points[i] for i in order],
        [(tuple(renumber[v] for v in face),m) for face,m in loops],None,
        weights=[weights[i] for i in order])


limbs = []

# The torso cage follows the sternum, lapel break, ribcage, side seam and shoulder blades.
# These are asymmetric garment panels over a close-fitting chest, not concentric solids.
rows = [
    (.900,.102,(.072,.116),(.133,.101),(.171,-.003),(.118,-.102),-.123),
    (.996,.125,(.069,.127),(.127,.103),(.159,-.005),(.112,-.095),-.113),
    (1.105,.128,(.066,.128),(.124,.102),(.148,-.007),(.111,-.095),-.113),
    (1.248,.132,(.070,.134),(.144,.112),(.176,-.004),(.128,-.106),-.126),
    (1.390,.142,(.084,.145),(.169,.125),(.204,-.013),(.154,-.119),-.140),
    (1.480,.132,(.085,.141),(.172,.111),(.218,-.009),(.160,-.123),-.140),
    (1.550,.106,(.077,.116),(.159,.095),(.208,-.011),(.154,-.098),-.124),
    (1.599,.082,(.060,.090),(.123,.070),(.163,-.009),(.114,-.082),-.099),
    (1.633,.057,(.039,.059),(.053,.048),(.063,-.012),(.043,-.056),-.065),
]
torso = [jacket_row(*r) for r in rows]

# Split, angular frock-coat tails. Their hems are cut by hand, with a rear vent.
for side in (-1,1):
    rows = [
        [(.095,.640,.140),(.207,.574,.108),(.254,.501,-.021),(.190,.475,-.165),(.053,.529,-.214),(.019,.675,-.198)],
        [(.089,.687,.143),(.203,.633,.109),(.249,.567,-.019),(.184,.543,-.158),(.055,.591,-.207),(.018,.707,-.191)],
        [(.065,.803,.149),(.172,.797,.114),(.220,.762,-.011),(.154,.741,-.147),(.059,.762,-.169),(.009,.825,-.142)],
        [(.017,.904,.111),(.110,.905,.117),(.171,.907,-.003),(.121,.905,-.105),(.051,.902,-.125),(.004,.902,-.122)],
        [(.010,1.000,.129),(.097,1.003,.123),(.155,1.004,-.003),(.113,1.005,-.099),(.044,1.003,-.113),(.002,1.000,-.112)],
    ]
    grid([[(side*x,y,z) for x,y,z in row] for row in rows],
         lambda i,j: 'CURATOR_LAPEL' if i == 0 and j > 1 else 'SUIT',
         weighted('RightSkirt' if side<0 else 'LeftSkirt','Pelvis',.51,.92),flip=side<0)

# One shoulder cape, caught by a brass clasp and falling diagonally across the back.
cape = [
    [(.236,1.240,.129),(.328,1.190,.007),(.301,1.092,-.159),(.101,.827,-.237),(-.142,.765,-.224),(-.242,.882,-.128),(-.218,1.067,-.061)],
    [(.237,1.266,.126),(.325,1.214,.009),(.303,1.118,-.161),(.098,.851,-.233),(-.140,.789,-.219),(-.236,.904,-.129),(-.215,1.092,-.063)],
    [(.215,1.394,.136),(.306,1.395,.002),(.267,1.349,-.163),(.090,1.224,-.195),(-.121,1.207,-.190),(-.209,1.287,-.119),(-.194,1.358,-.065)],
    [(.159,1.522,.140),(.267,1.539,.018),(.229,1.550,-.144),(.077,1.514,-.169),(-.109,1.500,-.165),(-.207,1.509,-.103),(-.211,1.523,-.059)],
    [(.076,1.633,.063),(.091,1.620,.005),(.092,1.626,-.077),(.043,1.631,-.093),(-.046,1.630,-.090),(-.088,1.622,-.064),(-.102,1.606,-.032)],
]
grid(cape, lambda i,j: 'SUIT' if i == 0 else 'CURATOR_LAPEL', mantle)

for side in (-1,1):
    points = [(.022,1.549,.134),(.062,1.607,.098),(.112,1.565,.122),(.094,1.517,.156),
              (.160,1.505,.147),(.108,1.444,.166),(.015,1.220,.148),(.060,1.295,.149)]
    panel([(side*x,y,z) for x,y,z in points],[(0,3,2,1),(3,5,4,2),(0,6,7,5,3),(4,5,7)],
          'CURATOR_LAPEL',coat,flip=side<0)
    points = [(.007,1.604,.092),(.024,1.543,.138),(.057,1.572,.111),(.055,1.628,.073)]
    panel([(side*x,y,z) for x,y,z in points],[(0,1,2,3)],'PAPER',coat,flip=side<0)


def badge(x, y, z, w, h, skin):
    local = [(-.70,.7),(-.97,.26),(-.85,-.42),(-.34,-.93),(.34,-.93),(.85,-.42),(.97,.26),(.70,.7),(0,1)]
    edge = [(x+w*a,y+h*b,z) for a,b in local]
    inner = [(x+w*.72*a,y+h*.72*b,z+.0035) for a,b in local]
    panel(edge+inner+[(x,y,z+.005)],
          [(i,(i+1)%9,9+(i+1)%9,9+i) for i in range(9)]+[(9+i,9+(i+1)%9,18) for i in range(9)],
          'BRASS',skin)


for side in (-1,1):
    for i in range(4):
        badge(side*.048,1.195-i*.058,.136,.007,.007,coat)
badge(.176,1.532,.148,.017,.020,mantle)
badge(0,1.519,.158,.008,.013,coat)

# Coal-silk hood fitted around jaw, cranium, nape and throat. It sits behind the eye apertures.
def hood_row(y, w, f, temple, back):
    return [(0,y,f),(.68*w,y,f-.006),(w,y,temple),(.72*w,y,.45*back),(0,y,back),
            (-.72*w,y,.45*back),(-w,y,temple),(-.68*w,y,f-.006)]


grid([hood_row(*r) for r in ((1.578,.041,.037,-.004,-.048),(1.623,.05,.042,-.006,-.058),
      (1.664,.057,.055,-.008,-.072),(1.706,.079,.052,-.017,-.108),(1.768,.088,.051,-.009,-.124),
      (1.830,.095,.052,-.012,-.123),(1.875,.081,.047,-.018,-.105),(1.896,.038,.017,-.021,-.059),
      (1.902,.014,.001,-.019,-.037))], 'SUIT', head, close=True, caps=True)

# Porcelain face: hand-set chin, lip, nose, brow and temple landmarks. The eyes are holes
# in the indexed surface (not black decals); their black backing is the recessed hood.
# Each face row gives y, half-width, six front depths and six vertical offsets in mm.
mask = [
    (1645, 22,(63,63,61,56,47,33), (0,0,1,4,8,12)),
    (1665, 51,(78,78,73,66,53,30), (0,0,0,4,8,15)),
    (1689, 68,(91,89,84,73,58,29), (0,1,1,3,5,8)),
    (1708, 77,(94,94,91,80,61,26), (1,0,-1,-2,1,4)),
    (1720, 82,(90,93,90,82,65,23), (0,-1,-2,-1,0,3)),
    (1737, 87,(108,102,96,91,75,23), (0,0,0,0,0,2)),
    (1753, 90,(123,111,98,91,79,21), (0,0,0,0,0,1)),
    (1773, 92,(113,103,91,81,73,19), (0,-1,-4,-4,0,1)),
    (1792, 92,(108,101,90,86,76,20), (0,-2,0,2,-1,-3)),
    (1810, 90,(103,103,101,96,80,22), (0,1,4,5,2,-2)),
    (1837, 86,(104,104,102,96,79,22), (0,0,0,-1,-3,-4)),
    (1861, 75,(91,92,90,81,67,19), (0,1,1,0,-2,-6)),
    (1880, 56,(74,76,74,66,53,14), (0,0,-1,-2,-3,-6)),
    (1893, 26,(57,56,50,44,36,9), (0,0,0,-1,-3,-5)),
]
scale = (0,.18,.34,.56,.79,1)
mask_rows = []
for y,w,zs,dys in mask:
    row = [(w*s*.001,(y+dy)*.001,z*.001) for s,z,dy in zip(scale,zs,dys)]
    mask_rows.append([(-x,h,z) for x,h,z in row[:0:-1]]+row)
grid(mask_rows, 'KINTSUGI',head,holes={(7,j) for j in (1,2,3,6,7,8)},rim=.006,
     uv=lambda p: (.5+p[0]/.196,(p[1]-1.637)/.269))

# Slightly inset leather straps over the temples, each linked to a brass rivet.
for side in (-1,1):
    points = [(side*x,y,z) for x,y,z in ((.090,1.775,.034),(.097,1.774,-.008),(.097,1.797,-.011),
              (.091,1.803,.033),(.082,1.763,-.054),(.084,1.787,-.055))]
    panel(points,[(0,1,2,3),(1,4,5,2)],'LEATHER_RED',head,flip=side<0)

# Anatomical sleeves have a separate shoulder cap, elbow crease and squared cuff.
# The contour points are front, outer hand, outer elbow, back, inside elbow and the sleeve seam.
for side, limb in ((-1,'Right'),(1,'Left')):
    def limb_row(y, x, f, b, inner, outer, z):
        return [(side*(x+dx),y,z+dz) for dx,dz in [(0,f),(.73*outer,.84*f),(outer,.13*f),
            (.71*outer,b*.75),(0,b),(-.73*inner,.84*b),(-inner,-.14*f),(-.68*inner,.83*f)]]

    sleeve = [( .953,.205,.027,-.024,.028,.031,.008),(.969,.204,.033,-.029,.035,.037,.009),
              ( .997,.207,.037,-.033,.039,.042,.009),(1.060,.210,.041,-.040,.042,.046,.006),
              (1.148,.217,.046,-.047,.046,.052,.004),(1.217,.211,.038,-.056,.047,.054,.000),
              (1.266,.208,.052,-.056,.050,.061,.000),(1.345,.206,.055,-.061,.048,.061,.006)]

    # Gloved palm: an authored thickness grid joins four flexed finger cages on their actual knuckles.
    # The thumb is separately sewn, with a splayed web pad rather than five equal cylinders.
    # Front grid is mirrored by the back grid; groups share knuckle vertices and side faces.
    hand = rigid(limb+'Wrist')
    x = [-.036,-.019,-.002,.017,.031]
    palm = []
    for y,w,f,b in ((.972,.72,.023,-.020),(.937,.89,.031,-.021),(.905,1.,.034,-.016)):
        palm.extend([(side*(.205+w*q),y,z) for z in (f,b) for q in x])
    glove = []
    for i in range(2):
        a,b = i*10,(i+1)*10
        for j in range(4):
            glove += [(a+j+1,a+j,b+j,b+j+1),(a+j+5,a+j+6,b+j+6,b+j+5)]
        glove += [(a,a+5,b+5,b),(a+9,a+4,b+4,b+9)]
    for j,reach in enumerate((.050,.064,.061,.046)):
        a,b = 20+j,21+j
        prev = (b,a,a+5,b+5)
        centre = (x[j]+x[j+1])*.5
        for q,w,z,depth in ((.25,.89,.009,.011),(.72,.77,.020,.009),(1.,.44,.022,.005)):
            r = (x[j+1]-x[j])*.5*w
            xc = .205+centre*(1+q*.19)
            start = len(palm)
            palm.extend([(side*(xc+dx),.905-reach*q,z+dz) for dx,dz in ((r,depth),(-r,depth),(-r,-depth),(r,-depth))])
            cur = tuple(range(start,start+4))
            glove.extend([(prev[k],prev[(k+1)%4],cur[(k+1)%4],cur[k]) for k in range(4)])
            prev = cur
        glove.append(prev)
    panel(palm,glove,'CURATOR_LEATHER',hand,flip=side<0,level=1)
    thumb = [(.879,.155,.040,.007),(.891,.147,.032,.010),(.917,.162,.019,.014),(.938,.179,.014,.013)]
    grid([[(side*(x+dx*r),y,z+dz*r) for dx,dz in ((0,1),(1,.5),(1,-.5),(0,-1),(-1,-.5),(-1,.5))]
          for y,x,z,r in thumb], 'CURATOR_LEATHER',hand,close=True,caps=True,flip=side<0)

    # Long seam from the instep to the crotch, with volume at the calf and quadriceps.
    offset = -.037
    leg = [(.143,.124,.035,-.037,.037,.040,offset),(.203,.122,.043,-.043,.040,.045,offset),
           (.315,.118,.046,-.063,.048,.053,-.030),(.405,.115,.049,-.069,.052,.055,-.018),
           (.490,.113,.062,-.048,.054,.055,.002),(.545,.111,.071,-.045,.058,.060,.016),
           (.613,.110,.070,-.063,.064,.067,.009),(.710,.107,.078,-.075,.066,.077,-.002),
           (.782,.102,.086,-.090,.060,.082,-.009)]
    limbs.append((side,[limb_row(*r) for r in sleeve],[limb_row(*r) for r in leg]))

    # Short lasted boot: the sole, stacked heel and waxed upper are one shape.
    toe = [(-.043,.006,.070),(-.050,.006,.114),(-.041,.006,.157),(-.013,.006,.176),(.021,.006,.174),
           (.044,.006,.157),(.053,.006,.122),(.048,.006,.050),(.043,.006,-.045),(.027,.006,-.076),
           (-.022,.006,-.080),(-.043,.006,-.060)]
    boot = []
    for y, w, front, heel in ((.002,.95,1.,1.),(.010,1.05,1.02,1.02),(.022,1.02,1.02,1.02),(.035,1.,1.,1.),
                               (.055,.92,.90,.97),(.079,.91,.67,.95),(.119,.83,.41,.91),(.153,.84,.24,.89),
                               (.190,.85,.21,.88),(.204,.84,.21,.88)):
        # Closing the upper draws the instep back without shortening the sole underneath.
        row = []
        for x,_,z in toe:
            z = z*(front if z > 0 else heel)-.010*blend(y,.062,.179)
            phi = side*.09
            row.append((side*.124 + x*w*cos(phi)+z*sin(phi), y,offset+z*cos(phi)-x*w*sin(phi)))
        boot.append(row)
    grid(boot,lambda i,j: 'CURATOR_SOLE' if i<2 else 'CURATOR_LEATHER',
         rigid(limb+'Foot'),close=True,caps=True)


sew_body(torso,limbs)
