"""Editable direct-pause proposal; saved independently from compiled game layouts."""
import copy
import math
import platform_settings

MENU_SET='pause-direct'
CATEGORIES=[('gameplay','Gameplay'),('controls','Controls'),('graphics','Graphics'),('audio','Audio'),
            ('interface','Interface'),('online','Online'),('tweaks','Tweaks'),('fixes','Fixes')]
ORDERS={
 'gameplay':['outrun2sp-difficulty','c2c-manual-gears','display-ghost-cars','camera','smooth-views','look-around','custom-view','edit-custom-view'],
 'controls':['configuration','sensitivity','dead-zone','direct-steering','vibration','horn'],
 'graphics':['graphics-api','display-mode','aspect-ratio','resolution','frame-rate',
             'anti-aliasing','texture-filter','draw-distance','upscaling','fsr-processing','fsr-sharpening','frame-generation',
             'models','textures','lighting','car-lighting','sun','sun-strength','bloom','bloom-strength','bloom-quality',
             'car-shadow','traffic-shadows','car-reflections'],
 'audio':['effects-volume','vehicle-volume','music-volume','custom-music','cd-switcher','cd-title','cd-shuffle'],
 'interface':['language','button-icons','hd-pack','hud','speedometer','outrun-miles','hud-toggle','menu-wrap','skippable-logos'],
 'online':['upnp','online-chat','online-notices','hide-online-text'],
 'tweaks':['i-want-all-cars','i-want-all-courses','no-timer','add-holly-2-missions','psp-stages','fork-animations','jp-clarissa','hd-characters','render-core','log-file'],
 'fixes':['course-geometry','course-textures','wide-culling','near-plane','draw-order','rear-scenery','water-backdrop','reflection-freeze',
          '2-sided-light','lens-flare','sun-flare','particles','fireworks','right-fork','pegasus-sound'],
}

def build(catalog,saved):
    result=copy.deepcopy(catalog)
    profile=copy.deepcopy(platform_settings.migrate_profile(copy.deepcopy(saved)))
    profile['defaults']={**catalog['profile']['defaults'],**profile.get('defaults',{})}
    bank=result['rowBank']
    bank['look-around']['label']='CAMERA LOOK AROUND'
    bank['smooth-views']['label']='SMOOTH CAMERA'
    # Keep authored labels by stable ID when entries change category or position.
    for menu,keys in profile['organization'].items():
        edits=profile.get('content',{}).get(menu,{}).get('rows',{})
        for i,key in enumerate(keys):
            if key in bank and 'label' in edits.get(str(i),{}):bank[key]['label']=edits[str(i)]['label']
    groups={menu:[key for key in ORDERS[menu] if key in bank] for menu,_ in CATEGORIES}
    assigned=[key for rows in groups.values() for key in rows]
    if len(assigned)!=len(set(assigned)) or set(assigned)!=set(bank):
        raise ValueError('Direct-pause proposal must assign every supported option once: '+str(set(bank)-set(assigned)))
    profile['organization']=groups
    profile['content']={k:v for k,v in profile.get('content',{}).items() if k not in catalog['profile']['organization'] and k not in ('pause','settings','display')}
    profile['menus']={k:v for k,v in profile.get('menus',{}).items() if k not in ('settings','display')}
    profile['autoFitMenus']=[k for k in profile.get('autoFitMenus',[]) if k not in ('settings','display')]
    profile['metadata'].update(menuSet=MENU_SET,proposalRevision=1,reviewState='draft',scope='direct pause organization preview; not exported to game source')
    menus=result['menus'];menus.pop('settings');menus.pop('display')
    menus['pause']['rows']=[dict(label='RETURN TO GAME',choices=[],index=0),
                           dict(label='RETRY',choices=[],index=0,opens='retry'),
                           dict(label='QUIT',choices=[],index=0,opens='quit'),
                           *[dict(label=title.upper(),choices=[],index=0,opens=menu) for menu,title in CATEGORIES]]
    for menu,_ in CATEGORIES:menus[menu]['rows']=[copy.deepcopy(bank[key]) for key in groups[menu]]
    result['categories']=[dict(id=k,title=t) for k,t in CATEGORIES]
    result['order']=['pause','gameplay','custom-view','controls','configuration','graphics','audio','interface','hd-packs','online','tweaks','fixes','retry','quit','exit-game']
    result['parent']={k:'pause' for k,_ in CATEGORIES}
    result['parent'].update({'configuration':'controls','custom-view':'gameplay','hd-packs':'interface','retry':'pause','quit':'pause','exit-game':'pause'})
    # Fit all eleven root entries without changing the authored row/font sizes.
    fields={**profile['defaults'],**profile.get('families',{}).get('pause',{}),**profile['menus'].get('pause',{})}
    count=len(menus['pause']['rows'])
    height=max(fields['window.height'],math.ceil(fields['rows.y']+(count-1)*fields['rows.step']+fields['rows.height']+fields['window.paddingBottom']))
    profile['menus'].setdefault('pause',{}).update({'window.height':height,'window.y':fields['window.y']+(fields['window.height']-height)/2,'rows.visible':max(count,fields['rows.visible'])})
    if 'pause' not in profile['autoFitMenus']:profile['autoFitMenus'].append('pause')
    result['profile']=profile
    result['platform']['note']+=' Direct pause preview: eight categories, no Settings submenu. Save keeps this draft separate from game source.'
    platform_settings.organized(result,profile)
    return result

def draft_name(platform):
    if platform not in platform_settings.PLATFORMS:raise ValueError('Unknown platform')
    return 'layout-direct-pause-'+platform+'.json'
