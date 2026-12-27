"""Bind the sculpt and clothing created by rider.py to a shared rest pose.

All coordinates below are in centimetres in the character's forward-X space.
The artist meshes are preserved for the map's collectible icons.
"""
from pathlib import Path
from mathutils import Matrix
import bpy

def make_armature():
    data = bpy.data.armatures.new('Rider')
    arm = bpy.data.objects.new('Armature', data)
    bpy.context.collection.objects.link(arm)
    bpy.context.view_layer.objects.active = arm
    arm.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')

    def bone(name, parent, head, tail):
        b = data.edit_bones.new(name)
        b.head, b.tail = head, tail
        if parent:
            b.parent = data.edit_bones[parent]

    bone('Base', None, (0,0,0), (0,0,12))
    bone('Pelvis', 'Base', (0,0,25), (0,0,38))
    bone('Chest', 'Pelvis', (0,0,38), (0,0,62))
    bone('Head', 'Chest', (0,0,62), (0,0,89))
    for s, suffix in [(-1,'_A'), (1,'_B')]:
        def paired(name, parent, head, tail):
            def reflect(p):
                return (p[0], s*p[1], p[2])
            bone(name+suffix, parent, reflect(head), reflect(tail))
        paired('Thigh','Pelvis', (0,9.7,25), (4,9.5,14))
        paired('Shin','Thigh'+suffix, (4,9.5,14), (-1,9.4,4.6))
        paired('Paw','Shin'+suffix, (-1,9.4,4.6), (8,9.4,2))
        paired('Arm','Chest', (0,9,55), (1,19,50.4))
        paired('Forearm','Arm'+suffix, (1,19,50.4), (6,28,43))
        paired('Ear','Head', (-4,16,94), (-4,26,115))
    bone('Tail1','Pelvis',(-11,0,25),(-26,5,6))
    bone('Tail2','Tail1',(-26,5,6),(-42,18,2))
    bone('Tail3','Tail2',(-42,18,2),(-44,29,14))
    bpy.ops.object.mode_set(mode='OBJECT')
    return arm

def fade(value, a, b):
    u = min(1.,max(0.,(value-a)/(b-a)))
    return u*u*(3-2*u)

def weights(part, x, y, z):
    suffix = '_A' if y<0 else '_B'
    v = abs(y)
    if part == 'Cap':
        return {'Head':1}
    if part in ('Pip','Pearl') and x < -15.1 and z < 31:
        base = fade(-x,15.1,21)
        middle = fade(-x,21,31)
        tip = fade(-x,37,47)
        return {'Pelvis':1-base,'Tail1':base-middle,'Tail2':middle-tip,'Tail3':tip}
    if z>59 and part != 'Coat':
        # The separate ears start behind the forehead. Keep eyes and whiskers rigid.
        ear = fade(v,14,23)*fade(z,84,99)*fade(-x,-1,3)
        head = fade(z,59,66)
        return {'Ear'+suffix:ear, 'Head':head-ear, 'Chest':1-head}
    if z>34:
        # The hands hang below the elbows. A height-only mask pins the
        # fingertips to the waist and stretches them when the wrist moves.
        arm = fade(v,10.2,15.8) * max(fade(z,43,51), fade(v,15,19))
        elbow = fade(v,16.1,21.1)
        chest = fade(z,34,48)
        return {'Pelvis':(1-chest)*(1-arm), 'Chest':chest*(1-arm),
                'Arm'+suffix:arm*(1-elbow), 'Forearm'+suffix:arm*elbow}
    # Keep the inside toes on the foot even near the body's centreline.
    leg = (1-fade(z,17,31)) * max(fade(v,2,9), 1-fade(z,9,16))
    shin = 1-fade(z,10.5,17.8)
    foot = 1-fade(z,4.5,8.8)
    if part == 'Breeches':
        leg *= fade(v,3,7)
    return {'Pelvis':1-leg, 'Thigh'+suffix:leg*(1-shin),
            'Shin'+suffix:leg*shin*(1-foot), 'Paw'+suffix:leg*shin*foot}

def export_rig(folder, picnic=False):
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.scene.unit_settings.system = 'METRIC'
    bpy.context.scene.unit_settings.scale_length = .01
    arm = make_armature()
    parts = ['Pearl'] if picnic else ['Pip','Pearl','Cap','Coat','Breeches']
    for part in parts:
        mesh = bpy.data.objects['SM_'+part]
        mesh.name = 'SK_Sugar' if part=='Pearl' else 'SK_'+part
        mesh.data.name = mesh.name
        mesh.data.transform(Matrix.Scale(100.,4))
        mesh.parent = arm
        mod = mesh.modifiers.new('Rider skin','ARMATURE')
        mod.object = arm
        groups = {b.name:mesh.vertex_groups.new(name=b.name) for b in arm.data.bones}
        coat=mesh.data.attributes.get('CoatRoot')
        for vert in mesh.data.vertices:
            root=coat.data[vert.index].value if coat else 0
            point=mesh.data.vertices[root-1] if root else vert
            w = weights(part,*point.co)
            assert abs(sum(w.values())-1)<.0001 and min(w.values())>=0
            for key, weight in w.items():
                if weight > .0001:
                    groups[key].add([vert.index],weight,'REPLACE')
        if coat: mesh.data.attributes.remove(coat)
        bpy.ops.object.select_all(action='DESELECT')
        mesh.select_set(True)
        arm.select_set(True)
        bpy.context.view_layer.objects.active = arm
        bpy.ops.export_scene.fbx(filepath=str(Path(folder)/(mesh.name+'.fbx')),
            use_selection=True,object_types={'MESH','ARMATURE'}, add_leaf_bones=False,
            bake_anim=False,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
            mesh_smooth_type='FACE', axis_forward='-Z',axis_up='Y',colors_type='LINEAR',
            prioritize_active_color=True,path_mode='STRIP')
