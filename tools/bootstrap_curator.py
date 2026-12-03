"""One-time authoring bootstrap. Refuses to replace an existing editable .blend.

blender -b --factory-startup --python-exit-code 1 --python tools/bootstrap_curator.py
"""
from math import pi, sqrt
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Euler, Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from export_curator import CLIPS, LOOPS, PROJECT, RIG, TO_BLENDER
from make_curator import JOINTS, faces, vertices

ORIGINS = {name: Vector(head) for name, _, head in RIG}
ZERO = (0, 0, 0)
PIVOT = (0, -.018, 0)
REST = {
    'Pelvis': (0, -.02, .004), 'Chest': (-.022, .01, -.014), 'Neck': (.066, -.022, .018),
    'MantleHem': (.013, 0, -.014), 'RightSkirt': (.029, .018, -.023), 'LeftSkirt': (.008, 0, .021),
    'RightShoulder': (.055, .001, -.115), 'RightElbow': (-.22, .008, .015), 'RightWrist': (.028, -.14, .016),
    'LeftShoulder': (-.092, -.013, .133), 'LeftElbow': (-.31, 0, -.04), 'LeftWrist': (.054, .14, -.056),
}


def rotation(angles):
    return Euler(angles, 'ZXY').to_matrix()


def pose(*, pelvis=PIVOT, root=ZERO, yaw=0, feet=((0, 0, .018, 0), (0, 0, -.013, 0)), **turns):
    """One storytelling pose. Foot targets are (side, height, stride, pitch) at the sole."""
    turns = dict(REST, **turns)
    transforms = {name: (Vector(ZERO), rotation(angles)) for name, angles in turns.items()}
    hip_frame = transforms['Pelvis'][1]
    transforms['Pelvis'] = Vector(pelvis), hip_frame
    transforms['Root'] = Vector(root), rotation((0, yaw, 0))
    for side, (dx, height, dz, pitch) in zip(('Right', 'Left'), feet):
        thigh, shin, shoe = (side + name for name in ('Hip', 'Knee', 'Foot'))
        upper, lower = ORIGINS[shin] - ORIGINS[thigh], ORIGINS[shoe] - ORIGINS[shin]
        sign = -1 if side == 'Right' else 1
        foot_frame = rotation((pitch, sign * .063, 0))
        heel_to_ankle = Vector((0, .140, -.012))
        pivot = Vector((0, 0, -.065 if pitch < 0 else .16))
        ankle = (ORIGINS[shoe] + Vector((dx, height, dz)) - heel_to_ankle + pivot
                 + foot_frame @ (heel_to_ankle - pivot))
        hip = ORIGINS['Pelvis'] + Vector(pelvis) + hip_frame @ (ORIGINS[thigh] - ORIGINS['Pelvis'])
        ray = ankle - hip
        distance = min(ray.length, upper.length + lower.length - .0004)
        axis = ray.normalized()
        forward = Vector((0, 0, 1))
        bend = (forward - axis * forward.dot(axis)).normalized()
        along = (upper.length_squared - lower.length_squared + distance * distance) / (2 * distance)
        knee = hip + axis * along + bend * sqrt(max(0, upper.length_squared - along * along))
        thigh_frame = upper.rotation_difference(knee - hip).to_matrix()
        shin_frame = lower.rotation_difference(hip + axis * distance - knee).to_matrix()
        transforms[thigh] = Vector(ZERO), hip_frame.transposed() @ thigh_frame
        transforms[shin] = Vector(ZERO), thigh_frame.transposed() @ shin_frame
        transforms[shoe] = Vector(ZERO), shin_frame.transposed() @ foot_frame
    return transforms


def create_animations(rig, scene):
    # 24 fps. Key poses follow beats rather than a sine wave; poses in between ease on F-curves.
    settle = pose()
    inhale = pose(pelvis=(.003, -.014, .002), Chest=(-.041, .021, -.027), Neck=(.055, -.044, .022),
                  MantleHem=(-.018, .004, -.017), LeftWrist=(.065, .157, -.059))
    bias = pose(pelvis=(.015, -.021, -.003), Pelvis=(.008, -.005, .028), Chest=(-.02, -.013, -.044),
                Neck=(.078, .036, .033), LeftShoulder=(-.112, -.024, .154), RightElbow=(-.24, 0, .02))
    exhale = pose(pelvis=(.009, -.02, .002), Chest=(.001, .013, -.027), Neck=(.113, .005, .022),
                  MantleHem=(.025, -.005, -.02), RightShoulder=(.079, 0, -.133))

    # Heel strike, load, pass, push-off. The half-cycle mirrors the lead but not the cape.
    # Each row contains right/left foot targets and the independently authored upper body beats.
    gait = (
        ((0, 0, .266, -.20), (0, 0, -.262, .34), -.042, -.009, -.082, .086, .263, -.323, .155, -.134, .068),
        ((0, 0, .136, .00), (0, .105, -.208, .37), -.046, -.023, -.073, .095, .222, -.338, .14, -.11, .084),
        ((0, 0, .009, .00), (0, .138, .009, .03), -.017, -.019, -.004, .017, .032, -.053, .017, .006, .072),
        ((0, 0, -.121, .07), (0, .057, .218, -.18), -.023, .004, .063, -.053, -.235, .208, -.136, .127, .035),
        ((0, 0, -.262, .34), (0, 0, .266, -.20), -.043, .013, .078, -.095, -.344, .269, -.168, .141, .052),
        ((0, .102, -.204, .36), (0, 0, .137, .00), -.047, .023, .068, -.107, -.319, .244, -.133, .139, .034),
        ((0, .134, .017, .02), (0, 0, .009, .00), -.018, .019, -.003, -.013, -.037, .026, .022, -.017, .043),
        ((0, .053, .22, -.17), (0, 0, -.12, .08), -.023, -.003, -.067, .048, .221, -.231, .134, -.124, .064),
    )
    walk = [pose(pelvis=(x, y, 0), feet=(rf, lf), Pelvis=(.015, hip, x * .9),
                 Chest=(.041 - y * .45, chest, -x * 1.1), Neck=(.034, -hip - chest, x * .24),
                 RightShoulder=(ra, .015, -.117), LeftShoulder=(la, -.01, .124),
                 RightElbow=(-.23 + min(0, ra) * .25, .013, .026),
                 LeftElbow=(-.232 + min(0, la) * .3, -.012, -.023),
                 RightSkirt=(rs, .034, -.018), LeftSkirt=(ls, -.03, .024),
                 MantleHem=(cape, .012, x * 1.12 - .02))
            for rf, lf, y, x, hip, chest, ra, la, rs, ls, cape in gait]

    gather = pose(pelvis=(.021, -.027, .027), Pelvis=(.029, -.049, .027), Chest=(.094, .027, -.042),
                  Neck=(.012, -.02, .007), RightShoulder=(.042, 0, -.09), LeftShoulder=(-.207, 0, .116),
                  MantleHem=(-.027, -.004, -.021), RightSkirt=(-.026, .022, -.028),
                  feet=((0, .023, .035, -.08), (0, 0, -.074, .10)))
    leave = pose(pelvis=(.006, -.027, .032), Pelvis=(.036, -.055, .008), Chest=(.11, .067, -.019),
                 Neck=(.013, -.019, .019), RightShoulder=(.202, 0, -.111), LeftShoulder=(-.29, .006, .12),
                 LeftElbow=(-.31, .009, -.039), MantleHem=(.04, .017, -.024),
                 feet=((0, .087, .17, -.17), (0, 0, -.12, .19)))
    cushion = pose(pelvis=(-.017, -.039, .018), Pelvis=(.024, -.036, -.019), Chest=(.062, .047, .023),
                   Neck=(.018, -.011, .014), RightShoulder=(.113, .003, -.103),
                   LeftShoulder=(-.203, -.018, .129), MantleHem=(.087, -.004, .012),
                   feet=((0, 0, .133, 0), (0, .064, -.106, .19)))
    close = pose(pelvis=(-.008, -.027, .006), Chest=(-.045, -.007, .022), LeftElbow=(-.375, .01, -.025),
                 MantleHem=(-.037, .017, -.008), feet=((0, 0, .053, 0), (0, .047, .033, -.08)))

    over = pose(pelvis=(-.015, -.021, .006), Chest=(.014, .105, .034), Neck=(.02, .28, -.039),
                RightShoulder=(.112, .018, -.165), LeftShoulder=(-.19, -.04, .16))
    pivot = pose(yaw=.24, pelvis=(.012, -.043, -.004), Pelvis=(.032, .107, .028),
                 Chest=(.027, .169, -.025), Neck=(.027, .138, -.02),
                 RightShoulder=(.173, .038, -.19), LeftShoulder=(-.267, -.078, .191),
                 RightSkirt=(-.074, -.124, -.049), LeftSkirt=(.032, -.122, .058),
                 MantleHem=(.025, -.184, -.081), feet=((-.082, .034, .096, -.13), (0, 0, -.059, .12)))
    replant = pose(yaw=.57, pelvis=(-.017, -.029, .01), Pelvis=(.01, .046, -.024),
                   Chest=(-.006, .07, .038), Neck=(.03, .048, -.013),
                   RightShoulder=(.072, -.018, -.156), LeftShoulder=(-.154, -.048, .17),
                   RightSkirt=(.064, .039, .018), LeftSkirt=(-.054, -.057, .035),
                   MantleHem=(.071, -.27, .086), feet=((-.047, 0, .063, 0), (.033, .06, .025, -.1)))
    after_turn = pose(yaw=.63)

    side_load = pose(pelvis=(.015, -.029, .006), Chest=(.025, .08, .09), Neck=(.028, .15, -.026),
                     RightShoulder=(-.131, .01, -.285), LeftShoulder=(-.174, -.01, .201))
    side_reach = pose(root=(-.10, 0, 0), pelvis=(-.043, -.059, .005), Pelvis=(.02, .051, -.089),
                      Chest=(.058, .093, .145), Neck=(.031, .081, -.159),
                      RightShoulder=(-.23, .041, -.31), LeftShoulder=(-.262, -.073, .245),
                      MantleHem=(.068, -.039, .172), RightSkirt=(.033, .026, -.197),
                      LeftSkirt=(.037, -.03, .091), feet=((-.19, .041, .035, -.05), (.105, 0, -.023, 0)))
    side_close = pose(root=(-.31, 0, 0), pelvis=(-.014, -.036, 0), Pelvis=(.024, .017, -.03),
                      Chest=(.015, .069, -.072), Neck=(.03, .025, .041),
                      RightShoulder=(-.115, .03, -.23), LeftShoulder=(-.181, -.02, .202),
                      MantleHem=(.041, -.04, .121), RightSkirt=(.017, .01, -.063),
                      feet=((.005, 0, .028, 0), (.078, .07, -.013, -.08)))
    after_side = pose(root=(-.365, 0, 0))

    desk_ready = pose(pelvis=(.007, -.02, .016), Chest=(.061, -.046, -.024), Neck=(.201, .019, .042),
                      LeftShoulder=(-.24, .037, .135), LeftElbow=(-.464, -.015, -.076),
                      LeftWrist=(.103, .136, -.042), RightElbow=(-.236, .023, .009))
    # Contact, read, pinch a leaf, lift/sweep and settle it, then return to the reading pose.
    def reading(shoulder, elbow, wrist, *, chest=(.116, -.091, -.01), neck=(.253, .015, .052)):
        return pose(pelvis=(.019, -.023, .027), Pelvis=(.01, .009, .018), Chest=chest, Neck=neck,
                    RightShoulder=(-.015, .023, -.132), RightElbow=(-.27, .031, .01),
                    LeftShoulder=shoulder, LeftElbow=elbow, LeftWrist=wrist, MantleHem=(.053, .058, -.06))
    contact = reading((-.476, .138, .043), (-.745, -.032, -.094), (.188, .12, -.25))
    read = reading((-.478, .14, .043), (-.738, -.034, -.095), (.177, .14, -.227), neck=(.273, -.036, .064))
    pinch = reading((-.522, .04, .094), (-.811, -.08, -.11), (.37, -.26, -.11), neck=(.23, -.015, .03))
    page = reading((-.56, -.16, -.053), (-.851, -.215, -.1), (.25, -.52, .123),
                   chest=(.097, -.113, -.053), neck=(.232, -.101, .013))
    release = reading((-.486, -.178, -.076), (-.74, -.044, -.09), (.118, .029, .154),
                      chest=(.105, -.068, -.039), neck=(.244, -.123, .058))

    def warming(right, left, wrists, chest, neck):
        return pose(pelvis=(.006, -.038, .023), Pelvis=(.014, .002, -.009), Chest=chest, Neck=neck,
                    RightShoulder=(-.373, -.12, .045), LeftShoulder=(-.339, .18, -.066),
                    RightElbow=(right, .04, .08), LeftElbow=(left, -.05, -.105),
                    RightWrist=wrists[0], LeftWrist=wrists[1], MantleHem=(.063, -.014, -.022),
                    feet=((0, 0, .035, 0), (0, 0, -.044, 0)))
    warm = warming(-.75, -.68, ((.249, -.22, .084), (.209, .214, -.133)), (.096, .003, .01), (.158, -.04, .029))
    closer = warming(-.94, -.93, ((.302, -.31, .064), (.328, .31, -.045)), (.128, .02, .009), (.186, -.019, -.022))
    rotate = warming(-.827, -.885, ((.215, -.545, -.074), (.277, .496, .079)), (.113, -.033, -.016), (.156, .046, -.027))
    relax = warming(-.728, -.699, ((.193, -.223, .055), (.214, .22, -.087)), (.081, .011, .021), (.109, -.011, .016))

    animations = {
        'Idle': ((1, settle), (18, inhale), (45, bias), (73, exhale), (103, settle)),
        'Start': ((1, settle), (6, gather), (13, leave), (19, walk[0])),
        'Walk': tuple((1 + i * 3, p) for i, p in enumerate([*walk, walk[0]])),
        'Stop': ((1, walk[0]), (6, cushion), (12, close), (20, settle)),
        'Turn': ((1, settle), (5, over), (11, pivot), (19, replant), (25, after_turn)),
        'Sidestep': ((1, settle), (5, side_load), (11, side_reach), (17, side_close), (24, after_side)),
        'Desk': ((1, desk_ready), (7, desk_ready), (26, contact), (49, read), (55, pinch),
                 (66, page), (75, release), (86, desk_ready), (113, desk_ready)),
        'Camp': ((1, warm), (24, closer), (53, rotate), (81, relax), (121, warm)),
    }
    markers = {
        'Walk': ((1, 'Right heel'), (7, 'Right pass'), (13, 'Left heel'), (19, 'Left pass')),
        'Desk': ((7, 'Reach'), (26, 'Contact'), (49, 'Pinch'), (66, 'Turn leaf'), (75, 'Release')),
        'Camp': ((24, 'Warm palms'), (53, 'Warm knuckles')),
    }
    anim = rig.animation_data_create()
    for name in CLIPS:
        action = bpy.data.actions.new(name)
        action.use_fake_user = True
        action.use_cyclic = name in LOOPS
        anim.action = action
        previous = {}
        for frame, transforms in animations[name]:
            for bone in rig.pose.bones:
                coords = bone.bone.matrix_local.to_3x3().transposed() @ TO_BLENDER
                t, rot = transforms.get(bone.name, (Vector(ZERO), Matrix.Identity(3)))
                bone.location = coords @ t
                local = coords @ rot @ coords.transposed()
                bone.rotation_euler = (local.to_euler('XYZ', previous[bone.name]) if bone.name in previous
                                       else local.to_euler('XYZ'))
                previous[bone.name] = bone.rotation_euler.copy()
                for channel in ('location', 'rotation_euler'):
                    bone.keyframe_insert(channel, frame=frame, group=bone.name)
        for frame, label in markers.get(name, ()):
            action.pose_markers.new(label).frame = frame
    anim.action = bpy.data.actions['Idle']
    scene.frame_set(1)


def mask_texture(shader):
    # Bake the house's kintsugi recipe to a packed UV texture for Blender and standard glTF.
    def smooth(x):
        t = np.clip(x, 0, 1)
        return t * t * (3 - 2 * t)

    def fbm(u, v, period, octaves=4):
        def rand(x, y):
            h = x * np.uint32(374761393) + y * np.uint32(668265263)
            h = (h ^ (h >> np.uint32(13))) * np.uint32(1274126177)
            return (h ^ (h >> np.uint32(16))).astype(np.float32) / np.float32(4294967295)

        total, norm, amp = 0, 0, .5
        for _ in range(octaves):
            x, y = u * period, v * period
            xf, yf = np.floor(x), np.floor(y)
            fx, fy = smooth(x - xf), smooth(y - yf)
            x0, y0 = (xf % period).astype(np.uint32), (yf % period).astype(np.uint32)
            x1, y1 = (x0 + 1) % period, (y0 + 1) % period
            a, b, c, d = rand(x0, y0), rand(x1, y0), rand(x0, y1), rand(x1, y1)
            total += amp * (a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy)
            norm += amp
            amp *= .5
            period *= 2
        return total / norm

    width, height = 512, 256
    u = ((np.arange(width, dtype=np.float32) + .5) / width)[None, :]
    v = ((np.arange(height, dtype=np.float32) + .5) / height)[:, None]
    g1 = 1 - smooth(abs(fbm(u, v, 2) + .25 * fbm(u + .3, v + .7, 6, 3) - .52) / .028)
    g2 = .9 * (1 - smooth(abs(fbm(u + .7, v + .2, 3) - .5) / .016))
    gold = np.maximum(g1, g2)
    dark = smooth((fbm(u + .11, v + .53, 2) - .46) / .08)
    stone = .62 + .18 * fbm(u, v, 16)
    rgba = np.ones((height, width, 4), dtype=np.float32)
    for i, (light, shade, gild) in enumerate(zip((.98, .95, .90), (.29, .25, .21), (.90, .66, .26))):
        rgba[:, :, i] = (stone * light * (1 - dark) + shade * dark) * (1 - gold) + gild * gold
    image = bpy.data.images.new('Curator kintsugi color', width, height, alpha=False)
    image.pixels.foreach_set(rgba.ravel())
    image.pack()
    tree = shader.id_data
    tex = tree.nodes.new('ShaderNodeTexImage')
    tex.image = image
    tree.links.new(tex.outputs['Color'], shader.inputs['Base Color'])

    rgba[:, :, 0] = 1
    rgba[:, :, 1] = .48 - .30 * gold + .10 * dark
    rgba[:, :, 2] = gold
    packed = bpy.data.images.new('Curator kintsugi roughness-metallic', width, height, alpha=False)
    packed.colorspace_settings.name = 'Non-Color'
    packed.pixels.foreach_set(rgba.ravel())
    packed.pack()
    mra = tree.nodes.new('ShaderNodeTexImage')
    mra.image = packed
    rgb = tree.nodes.new('ShaderNodeSeparateColor')
    tree.links.new(mra.outputs['Color'], rgb.inputs[0])
    tree.links.new(rgb.outputs['Green'], shader.inputs['Roughness'])
    tree.links.new(rgb.outputs['Blue'], shader.inputs['Metallic'])


def create_body(rig, collection):
    mesh = bpy.data.meshes.new('Curator cloth, mask and gloves')
    triangles = [(a, b, c) for flat in faces.values() for a, b, c in zip(flat[::3], flat[1::3], flat[2::3])]
    mesh.from_pydata([TO_BLENDER @ Vector(tuple(mm * .001 for mm in v[:3])) for v in vertices], [], triangles)
    body = bpy.data.objects.new('Curator Body', mesh)
    collection.objects.link(body)
    body.parent = rig
    skin = body.modifiers.new('Curator Skin', 'ARMATURE')
    skin.object = rig
    groups = {joint: body.vertex_groups.new(name=joint) for joint in JOINTS}
    for index, v in enumerate(vertices):
        joints, tail = v[8:]
        for joint, weight in zip(joints, (255 - sum(tail), *tail)):
            if weight:
                groups[joint].add([index], weight / 255, 'REPLACE')
    uv = mesh.uv_layers.new(name='Mask UV')
    for loop in mesh.loops:
        uv.uv[loop.index].vector = tuple(n / 65535 for n in vertices[loop.vertex_index][6:8])
    palette = {
        'SUIT': ((.034, .038, .048), .83, 0), 'CURATOR_LAPEL': ((.086, .022, .029), .68, 0),
        'PAPER': ((.82, .77, .65), .85, 0), 'BRASS': ((.81, .65, .30), .32, 1),
        'KINTSUGI': ((.65, .61, .55), .46, 0), 'LEATHER_RED': ((.18, .052, .055), .57, 0),
        'CURATOR_LEATHER': ((.069, .049, .036), .55, 0), 'CURATOR_SOLE': ((.04, .034, .031), .83, 0),
    }
    base = 0
    for index, (name, indices) in enumerate(faces.items()):
        color, rough, metallic = palette[name]
        mat = bpy.data.materials.new(name)
        mat.diffuse_color = (*color, 1)
        mat.use_nodes = True
        shader = mat.node_tree.nodes.get('Principled BSDF')
        shader.inputs['Base Color'].default_value = (*color, 1)
        shader.inputs['Roughness'].default_value = rough
        shader.inputs['Metallic'].default_value = metallic
        if name == 'KINTSUGI':
            mask_texture(shader)
        mesh.materials.append(mat)
        for poly in mesh.polygons[base:base + len(indices) // 3]:
            poly.material_index = index
            poly.use_smooth = True
        base += len(indices) // 3
    mesh.normals_split_custom_set_from_vertices([TO_BLENDER @ Vector(v[3:6]).normalized() for v in vertices])


def create_rig(collection):
    rig = bpy.data.objects.new('Curator Rig', bpy.data.armatures.new('Curator Skeleton'))
    collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    rig.show_in_front = True
    bpy.ops.object.mode_set(mode='EDIT')
    tails = {
        'Root': (0, .24, 0), 'Pelvis': 'Chest', 'Chest': 'Neck', 'Neck': (0, 1.91, 0),
        'MantleHem': (.107, 1.11, -.117), 'RightSkirt': (-.145, .49, -.033), 'LeftSkirt': (.145, .49, -.033),
    }
    for side, s in (('Right', -1), ('Left', 1)):
        for a, b in (('Shoulder', 'Elbow'), ('Elbow', 'Wrist'), ('Hip', 'Knee'), ('Knee', 'Foot')):
            tails[side + a] = side + b
        tails[side + 'Wrist'] = (s * .205, .804, .012)
        tails[side + 'Foot'] = (s * .124, .034, .106)
    for name, parent, _ in RIG:
        bone = rig.data.edit_bones.new(name)
        bone.head = TO_BLENDER @ ORIGINS[name]
        tail = tails[name]
        bone.tail = TO_BLENDER @ (ORIGINS[tail] if isinstance(tail, str) else Vector(tail))
        if parent:
            bone.parent = rig.data.edit_bones[parent]
        bone.use_deform = name != 'Root'
    bpy.ops.object.mode_set(mode='OBJECT')
    for bone in rig.pose.bones:
        bone.rotation_mode = 'XYZ'
        bone.lock_scale = (True,) * 3
    return rig


def main():
    source = PROJECT / 'authoring' / 'curator.blend'
    if source.exists():
        raise FileExistsError(f'{source} already exists; export it rather than overwriting edits')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    scene.render.fps = 24
    scene.frame_end = 121
    collection = bpy.data.collections.new('The Curator')
    scene.collection.children.link(collection)
    rig = create_rig(collection)
    create_body(rig, collection)
    create_animations(rig, scene)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == 'VIEW_3D':
                view = area.spaces.active.region_3d
                view.view_rotation = Euler((pi * .45, 0, pi * .11)).to_quaternion()
                view.view_location = (0, 0, .96)
                view.view_distance = 3.2
                area.spaces.active.shading.color_type = 'MATERIAL'
    source.parent.mkdir(exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(source), compress=True)


if __name__ == '__main__':
    main()
