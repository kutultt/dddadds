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
def model(name,at,rot):
    bpy.ops.wm.fbx_import(filepath=str(OUT/(name+'.fbx')))
    obj=bpy.context.object
    print(obj, list(obj.data.color_attributes.keys()))
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    tree=mat.node_tree
    node=tree.nodes.new('ShaderNodeVertexColor')
    bs=tree.nodes.get('Principled BSDF')
    tree.links.new(node.outputs[0],bs.inputs['Base Color'])
    tree.links.new(node.outputs[1],bs.inputs['Roughness'])
    obj.data.materials.clear()
    obj.data.materials.append(mat)
    obj.location=at
    obj.rotation_euler[2]+=rot
model('SM_Pip',(.0,.0,0),0)
model('SM_Pip',(.0,-.97,0),-.7)
model('SM_Gouda',(0,1.28,.7),1.12)
def look(ob,pt):
    ob.rotation_euler=(Vector(pt)-ob.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(8,.28,1.85))
cam=bpy.context.object
cam.data.type='ORTHO'
cam.data.ortho_scale=3.55
look(cam,(0,.28,.67))
scene.camera=cam
for p,w,h,c in [((3,-3,4),350,3,(1,.91,.8)),((-2,1,3),470,3,(1,.93,.8)),((2,4,1),180,4,(.68,.82,1))]:
    bpy.ops.object.light_add(type='AREA',location=p)
    l=bpy.context.object
    look(l,(0,0,.6))
    l.data.energy=w; l.data.shape='DISK'; l.data.size=h; l.data.color=c
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.002))
mat=bpy.data.materials.new("Floor")
mat.diffuse_color=(.072,.091,.142,1)
bpy.context.object.data.materials.append(mat)
scene.render.filepath=str(OUT/'Studio.jpg')
scene.render.image_settings.file_format='JPEG'
scene.render.image_settings.quality=94
bpy.ops.render.render(write_still=True)
