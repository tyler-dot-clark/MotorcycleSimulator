"""Transient turntable in an empty ArtLab editor. Save screenshots, never the level."""
import json, traceback, os, math
from pathlib import Path
import unreal as u

assert u.SystemLibrary.get_game_name() == 'MotoSim_ArtLab'
out=Path(os.environ['RANCH_OUTPUT'])
root=Path(os.environ['RANCH_INPUT'])
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
edit=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
world=ed.get_editor_world()
assert world.get_name()=='Entry', world.get_name()
V=u.Vector
def rotation(p,y):
    return u.Rotator(pitch=p,yaw=y,roll=0)
def spawn(cls,location=(0,0,0),r=None):
    return actors.spawn_actor_from_class(cls,V(*location),r or rotation(0,0),True)
def model(mesh,location=(0,0,0),size=(1,1,1),mat=None):
    a=spawn(u.StaticMeshActor,location)
    c=a.static_mesh_component
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_static_mesh(mesh)
    a.set_actor_scale3d(V(*size))
    if mat:
        c.set_material(0,u.load_asset('/Game/ArtLab/Batch01/Materials/M_'+mat))
        c.set_cast_shadow(False)
    return a
sun=spawn(u.DirectionalLight,(0,0,800),rotation(-36,32)).get_component_by_class(u.DirectionalLightComponent)
sun.set_mobility(u.ComponentMobility.MOVABLE)
sun.set_intensity(3.65)
sun.set_light_color(u.LinearColor(1,.945,.84,1))
model(u.load_asset('/Engine/BasicShapes/Sphere'),size=(900,900,900),mat='SkyRange')
model(u.load_asset('/Engine/BasicShapes/Cube'),(0,0,-20),(220,220,.4),'Grass')
sky=spawn(u.SkyLight,(0,0,480)).get_component_by_class(u.SkyLightComponent)
sky.set_mobility(u.ComponentMobility.MOVABLE)
sky.set_intensity(.65)
sky.set_editor_property('sky_distance_threshold',16000.)
sky.recapture_sky()
report={}
def stills():
    paths=[Path(x) for x in json.loads((root/'approved.json').read_text())]
    pilot={'002','005','007'}
    paths.sort(key=lambda p:p.name[6:9] not in pilot)
    for p in paths:
        num=p.name[6:9]
        if os.environ['RANCH_TASK']=='RenderPair' and num not in ('002','007'):
            continue
        key='/Game/Ranch01/'+p.name.replace('-','_')+'/SM_FC_HO_'+num
        mesh=u.load_asset(key)
        if not mesh:
            report[p.name]='missing'
            continue
        actor=model(mesh)
        b=mesh.get_bounding_box()
        y=(b.min.y+b.max.y)*.5
        report[p.name]=dict(mesh=key,uv=edit.get_num_uv_channels(mesh,0),lod=edit.get_lod_count(mesh),triangles=mesh.get_num_triangles(0))
        angles=[('front',-2430,-450,145),('rear',2080,1570,195),('side',-1120,2630,145)]
        if num in pilot:
            angles.extend([('other',580,-2660,168),('far',-5400,-1000,145),('repeat',-2430,-450,145)])
        for label,x,dy,z in angles:
            f=out/(num+'_'+label+'.png')
            dist=math.hypot(x,dy)
            r=rotation(math.degrees(math.atan2(230-z,dist)),math.degrees(math.atan2(-dy,-x)))
            ed.set_level_viewport_camera_info(V(x,y+dy,z),r)
            level.editor_invalidate_viewports()
            for _ in range(15 if label=='front' else 7):
                yield
            u.AutomationLibrary.take_high_res_screenshot(1920,1080,str(f))
            for i in range(900):
                yield
                if i>=3 and f.exists() and f.stat().st_size>15000:
                    break
            else:
                raise RuntimeError('Screenshot not completed '+str(f))
        assert actors.destroy_actor(actor)
        (out/'result.json').write_text(json.dumps(report,indent=2))
        u.log('RANCH01 TURN '+p.name)
    u.log('RANCH01 DONE '+str(len(report)))

life=getattr(u,'EditorPythonScripting',None) or u.EditorPythonScriptingLibrary
def tick(dt):
    try:
        next(flow)
        return
    except StopIteration:
        pass
    except Exception:
        u.log_error(traceback.format_exc())
    u.unregister_slate_post_tick_callback(handle)
    life.set_keep_python_script_alive(False)
flow=stills()
handle=u.register_slate_post_tick_callback(tick)
life.set_keep_python_script_alive(True)
