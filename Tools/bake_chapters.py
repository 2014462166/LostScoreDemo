"""Create missing chapter levels in the LostScore editor. Existing maps are left alone."""
import unreal as u
import os
import re
import struct

ed = u.get_editor_subsystem(u.UnrealEditorSubsystem)
lv = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assets = u.EditorAssetLibrary
at = u.AssetToolsHelpers.get_asset_tools()
project = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
assert project.endswith('LostScore/LostScore/') and not ed.get_game_world()
art = os.path.abspath(os.path.join(project,'../../source_art/Chapters'))
base = '/Game/LostScore/'
folder = base + 'Art/Chapters/'
maps = base + 'Maps/'
V, R, C = u.Vector, u.Rotator, u.LinearColor
names = ['Tower','Village','Vow','Chapel','Snow','City','Court','Sanctuary']
with open(os.path.join(project,'Source/LostScore/CastleRoute.h'), encoding='utf-8-sig') as f:
    route = f.read()
chapters = re.findall(r'{TEXT\("(L_\w+)"\),TEXT.*?,(\d+),(\d+),TEXT',route)
rooms = re.findall(r'{TEXT\("([^"]+)"\),(\d+),(\d+),{([0-4,]+)},.*?EFind::\w+,(\d+)}',route)
assert len(chapters)==8 and len(rooms)==50

def put(obj, prop, val):
    obj.set_editor_property(prop,val)

def texture(name):
    filename = os.path.join(art,'T_'+name+'.png')
    asset = folder+'T_'+name
    if not assets.does_asset_exist(asset):
        task = u.AssetImportTask()
        for k,v in dict(filename=filename,destination_path=folder.rstrip('/'),automated=True,save=True).items():
            put(task,k,v)
        at.import_asset_tasks([task])
    tex = u.load_asset(asset)
    assert tex, asset
    put(tex,'mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    with open(filename,'rb') as f:
        w,h = struct.unpack('>II',f.read(24)[16:24])
    return tex,w,h

def make_sprite(name,info,rect=None):
    tex,w,h = info
    path=folder+'S_'+name
    s=assets.load_asset(path) if assets.does_asset_exist(path) else assets.duplicate_asset(
        base+'Characters/Phoebe/Idle/S_Idle_00',path)
    x,y,dx,dy=rect or (0,0,w,h)
    for k,v in dict(source_texture=tex,source_texture_dimension=u.Vector2D(w,h),
                    source_dimension=u.Vector2D(dx,dy),source_uv=u.Vector2D(x,y),
                    pixels_per_unreal_unit=1.0).items():
        put(s,k,v)
    return s

def prepare(ids):
    wall=texture('Masonry')
    make_sprite('Paving',wall,(12,88,714,636))
    props=texture('Relics')
    for i in range(16):
        make_sprite('Prop'+str(i),props,(i%4*313+3,i//4*313+1,306,308))
    for i in ids:
        if i<7: make_sprite(names[i],texture(names[i]))
    assert assets.save_directory(folder,True,True)

def place(cls,label,x,depth,z):
    a=actors.spawn_actor_from_class(cls,V(x,depth,z),R())
    a.set_actor_label(label)
    return a

def layer(label,name,x,y,z,w,h,mobile=False):
    a=place(u.PaperSpriteActor,label,x,y,z)
    c=a.get_component_by_class(u.PaperSpriteComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    s=assets.load_asset(folder+'S_'+name)
    assert c.set_sprite(s)
    size=s.get_editor_property('source_dimension')
    a.set_actor_scale3d(V(w/size.x,1,h/size.y))
    c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    if mobile: put(a,'tags',['Skyline'])
    return a

# Props are indexed in reading order on the transparent Relics atlas.
# Each placement is (sprite, horizontal offset, width, height above ground).
details = {
 0:[(0,-425,205,0),(14,298,161,0)],1:[(1,-240,202,377),(1,268,190,390)],
 12:[(1,-207,228,386),(4,154,195,0)],13:[(15,-75,390,0),(12,287,148,0)],
 2:[(15,54,248,0)],3:[(4,-515,155,0)],4:[(2,-225,133,0)],5:[(3,-75,96,457)],
 6:[(15,451,229,0)],7:[(7,285,204,0)],8:[(14,36,172,0)],9:[(7,410,268,0)],
 10:[(9,45,234,170)],11:[(9,0,295,49)],
 14:[(1,376,208,290)],15:[(6,232,265,0)],16:[(4,-324,230,0),(4,288,145,0)],
 17:[(1,-138,245,240)],18:[(6,220,182,0)],19:[(5,-353,116,0),(5,-42,116,0),(5,235,116,0)],20:[(4,389,255,0)],
 21:[(9,221,333,175)],22:[(7,379,280,0)],23:[(7,-270,325,0)],24:[(15,248,280,0)],
 25:[(9,410,232,40)],26:[(9,280,248,45)],27:[(8,192,401,0)],
 28:[(10,304,212,0)],29:[(10,-419,231,0)],30:[(10,340,140,0)],
 31:[(7,-298,213,0)],32:[(0,224,240,0)],33:[(11,80,176,153)],34:[(11,228,181,170)],
 35:[(1,439,235,373)],36:[(9,-304,343,211)],37:[(13,241,366,0)],38:[(14,286,212,0)],
 39:[(4,-181,261,0)],40:[(12,217,178,0)],41:[(8,270,405,0),(11,15,115,274)],
 42:[(14,113,204,0)],43:[(1,69,246,434)],44:[(13,37,405,0)],45:[(15,97,372,0),(12,377,168,0)]
}

def bake(ch):
    key,start,last=chapters[ch]
    path=maps+key
    if assets.does_asset_exist(path):
        return 'exists '+key
    assert not u.EditorLoadingAndSavingUtils.get_dirty_content_packages()
    assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
    assert lv.new_level(path)
    hero=place(assets.load_blueprint_class(base+'Characters/BP_Listener'),'WT_Listener',-550,0,93+int(rooms[int(start)][3][0])*80)
    put(hero,'auto_possess_player',u.AutoReceiveInput.PLAYER0)
    cam=place(u.CameraActor,'WT_SideCamera',0,2600,342)
    cam.set_actor_rotation(R(roll=0,pitch=0,yaw=-90),False)
    cc=cam.get_component_by_class(u.CameraComponent)
    cc.set_mobility(u.ComponentMobility.MOVABLE)
    put(cam,'auto_activate_for_player',u.AutoReceiveInput.PLAYER0)
    put(cc,'projection_mode',u.CameraProjectionMode.ORTHOGRAPHIC)
    put(cc,'ortho_width',1600.)
    put(cc,'aspect_ratio',16/9)
    put(cc,'constrain_aspect_ratio',True)
    layer('Painted horizon',names[ch],125,-770,342,1940,1092,True)
    xs=[-740,-450,-150,150,450,740]
    for i,(title,col,row,steps,idx) in enumerate(rooms):
        if int(idx)!=ch: continue
        mid=int(col)*1480
        base_z=(1-int(row))*1600
        heights=[int(a)*80 for a in steps.split(',')]
        for j in range(5):
            x=mid+(xs[j]+xs[j+1])/2
            width=xs[j+1]-xs[j]
            top=base_z+heights[j]
            floor=place(u.StaticMeshActor,'Lane_%02d_%d'%(i,j),x,0,top-180)
            mesh=floor.get_component_by_class(u.StaticMeshComponent)
            mesh.set_mobility(u.ComponentMobility.MOVABLE)
            mesh.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube'))
            mesh.set_collision_profile_name('BlockAll')
            floor.set_actor_scale3d(V(width/100,2,3.6))
            floor.set_actor_hidden_in_game(True)
            # Sprite extends 39 cm above the walkway including the ivy trim.
            tile=layer('Arcade_%02d_%d'%(i,j),'Paving',x,108,top-184,width+1,446)
            colr=[(.72,.65,.84),(.50,.76,.67),(.92,.57,.55),(.41,.77,.86),(.78,.90,1),(.96,.81,.64),(.60,.60,.9),(.92,.88,.72)][ch]
            tile.get_component_by_class(u.PaperSpriteComponent).set_sprite_color(C(*colr,1))
        for prop,off,w,up in details.get(i,[]):
            h=heights[sum(off>=v for v in xs[1:-1])]
            layer('Story_%02d_%d'%(i,prop),'Prop'+str(prop),mid+off,-95,base_z+h+up+w*.45,w,w)
        if i==int(last) and ch<6:
            layer('Crossing','Prop13',mid+619,-40,base_z+heights[-1]+134,278,278)
        if i==int(start) and 0<ch<7:
            layer('Return','Prop13',mid-619,-40,base_z+heights[0]+134,278,278)
    assert lv.save_current_level()
    return [key,len(actors.get_all_level_actors())]

def prepare_details():
    for n,name in enumerate(('Arcadia','Sanctuary')):
        info=texture(name)
        for k in range(4):
            rect=(k%2*836+3,k//2*470+3,830,464)
            put(make_sprite('Shrine'+str(n*4+k),info,rect),'pixels_per_unreal_unit',.494)
            if n==1 and k==3: make_sprite(name,info,rect)
    info=texture('Spire')
    for k,rect in enumerate(((138,0,348,570),(707,0,466,570),(80,572,464,672),(650,574,581,670))):
        make_sprite('Pier'+str(k),info,rect)
    texture('Sovereign')
    if assets.does_asset_exist(folder+'S_Inset7') and assets.does_asset_exist(folder+'S_Tile3_2'):
        assert assets.save_directory(folder,True,True)
        return
    for n,name in enumerate(('Memory','Sanctums')):
        info=texture(name)
        for k in range(4):
            s=make_sprite('Inset'+str(n*4+k),info,(k%2*836+3,k//2*470+3,830,464))
            put(s,'pixels_per_unreal_unit',.494)
    info=texture('Terraces')
    for row in range(4):
        for part in range(3):
            x=part*418
            make_sprite('Tile%d_%d'%(row,part),info,(x,int(313.5*row)+3,418,306))
    assert assets.save_directory(folder,True,True)

def tune_player(hero):
    put(hero,'use_controller_rotation_yaw',False)
    move=hero.get_editor_property('character_movement')
    for k,v in dict(jump_z_velocity=1200.,max_walk_speed=480.,gravity_scale=3.67347,
                    orient_rotation_to_movement=True,rotation_rate=R(yaw=-1),air_control=.95,
                    max_acceleration=4200.,braking_deceleration_walking=3800.,
                    constrain_to_plane=True,plane_constraint_normal=V(0,1,0),max_step_height=28.).items():
        put(move,k,v)
    hero.get_editor_property('capsule_component').set_capsule_size(28.,90.,True)
    hero.modify()

def align_props():
    for a in actors.get_all_level_actors():
        label=a.get_actor_label()
        if label=='WT_Listener':
            tune_player(a)
        if label.startswith('Story_'):
            i=int(label.split('_')[1])
            prop=int(label.split('_')[2])
            if i==13 or (i==2 and prop==15) or (i==45 and prop==15):
                a.set_actor_hidden_in_game(True)
            if prop==1:
                p=a.get_actor_location()
                p.z=810-a.get_actor_scale3d().z*154
                a.set_actor_location(p,False,False)
            if prop==12:
                p=a.get_actor_location()
                p.z=80+int(a.get_actor_scale3d().z*308*.36)
                a.set_actor_location(p,False,False)

def finish(ch):
    align_props()
    # Only replace the scene layers built by this script, preserving custom actors.
    for a in actors.get_all_level_actors():
        label=a.get_actor_label()
        if label.startswith('Story_') and label.endswith('_14'):
            loc=a.get_actor_location()
            loc.z=(int((loc.z-40)/80)*80 + a.get_actor_scale3d().z*308*.382)
            a.set_actor_location(loc,False,False)
        if not label.startswith('Arcade_'): continue
        _,room,j=label.split('_')
        j=int(j)
        i=int(room)
        top=(1-int(rooms[i][2]))*1600+80*int(rooms[i][3].split(',')[j])
        family=[-1,0,1,-1,2,3,3,3][ch]
        if i in (1,12,13): family=3
        if i in (7,10,11): family=-1
        if family<0:
            width=714
            h=636
            height=492
            mid=top-203
            source='Paving'
        else:
            width=418
            h=306
            height=max(266,top % 1600 + 120)
            mid=top-height*.5
            source='Tile%d_%d'%(family,(5*i+j)%3)
        comp=a.get_component_by_class(u.PaperSpriteComponent)
        comp.set_sprite(u.load_asset(folder+'S_'+source))
        a.set_actor_scale3d(V((291 if j in (0,4) else 301)/width,1,height/h))
        loc=a.get_actor_location()
        loc.z=mid
        a.set_actor_location(loc,False,False)
    assert lv.save_current_level()

if __name__ == '__main__':
    if not all(assets.does_asset_exist(folder+'S_'+s) for s in (*names[:7],'Prop15','Paving')):
        prepare(range(7))
    if not assets.does_asset_exist(folder+'S_Shrine7') or not assets.does_asset_exist(folder+'S_Inset7'):
        prepare_details()
    for chapter in range(len(chapters)):
        result=bake(chapter)
        if isinstance(result,list):
            finish(chapter)
        print(result)
