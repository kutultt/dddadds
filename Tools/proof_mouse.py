import os,sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from meshlib import *
scene=bpy.context.scene
scene.world=bpy.data.worlds.new('Studio')
scene.world.color=(.18,.21,.29)
scene.render.engine='CYCLES'
scene.cycles.samples=8
scene.cycles.use_denoising=True
scene.render.resolution_x=1280
scene.render.resolution_y=880
scene.render.resolution_percentage=100
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
bpy.ops.wm.fbx_import(filepath=str(OUT/'SK_Sugar.fbx'))
mouse=next(o for o in bpy.context.view_layer.objects if o.type=='MESH')
print(mouse.name,list(mouse.data.color_attributes.keys()),tuple(round(x,3) for x in mouse.dimensions))
mat=bpy.data.materials.new('Sugar')
mat.use_nodes=True
tree=mat.node_tree
node=tree.nodes.new('ShaderNodeVertexColor')
bs=tree.nodes.get('Principled BSDF')
tree.links.new(node.outputs[0],bs.inputs['Base Color'])
tree.links.new(node.outputs[1],bs.inputs['Roughness'])
mouse.data.materials.clear()
mouse.data.materials.append(mat)
def look(ob,pt):
    ob.rotation_euler=(Vector(pt)-ob.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(2.6,-1.9,1.5))
cam=bpy.context.object
cam.data.type='ORTHO'
cam.data.ortho_scale=2.0
scene.camera=cam
for p,w,h,c in [((1.8,-1.8,2.4),200,1.5,(1,.91,.8)),((-1.2,.6,1.8),260,1.5,(1,.93,.8)),((1.2,2.4,.6),100,2,(.68,.82,1))]:
    bpy.ops.object.light_add(type='AREA',location=p)
    l=bpy.context.object
    look(l,(0,0,.6))
    l.data.energy=w; l.data.shape='DISK'; l.data.size=h; l.data.color=c
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.002))
floor=bpy.data.materials.new("Floor")
floor.use_nodes=True
floor.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(.072,.091,.142,1)
bpy.context.object.data.materials.append(floor)
scene.render.image_settings.file_format='JPEG'
scene.render.image_settings.quality=94
# The mouse faces +X, origin at the paws, ~1.2 m tall; ortho_scale 2.0 fits it with margin.
for name,at in [('front',(2.6,-1.9,1.5)),('side',(0,-3.2,.75)),('back',(-2.5,-1.9,1.5)),('face',(3.2,0,.75))]:
    cam.location=at
    look(cam,(-.05,0,.6))
    scene.render.filepath=str(OUT/('shot_mouse_'+name+'.jpg'))
    bpy.ops.render.render(write_still=True)
    print('Render',scene.render.filepath)
# Close-ups of the hind foot: side, front and top.
cam.data.ortho_scale=.42
for name,at in [('foot_side',(.03,-.6,.06)),('foot_front',(.7,0,.06))]:
    cam.location=at
    look(cam,(.03,0,.045))
    scene.render.filepath=str(OUT/('shot_mouse_'+name+'.jpg'))
    bpy.ops.render.render(write_still=True)
    print('Render',scene.render.filepath)
cam.location=(.32,-.32,.95)
look(cam,(.03,0,.02))
scene.render.filepath=str(OUT/('shot_mouse_foot_top.jpg'))
bpy.ops.render.render(write_still=True)
print('Render',scene.render.filepath)