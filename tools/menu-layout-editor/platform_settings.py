"""Platform-scoped organization proposal. No runtime settings are changed."""
import copy
import re
import settings_mockup

MENU_SET = 'platform-settings'
PLATFORMS = {
    'windows': ('Windows', 'xbox', 'Vulkan / D3D12 / D3D11; API, AA and reconstruction choices depend on the active renderer and GPU.'),
    'linux': ('Linux', 'xbox', 'Vulkan; reconstruction depends on the build and GPU. Display rates follow the monitor.'),
    'macos': ('macOS', 'xbox', 'Metal; MetalFX is conditional on renderer support. Display rates follow the monitor.'),
    'ps5': ('PlayStation 5', 'ps', 'Vulkan profile. 120 Hz requires a compatible output; MSAA depends on backend support. No upscaling or frame-generation menu rows.'),
    'ps4': ('PlayStation 4', 'ps', 'OpenGL profile; fixed 60 fps. No FSR or frame-generation rows.'),
    'switch-docked': ('Switch — docked', 'switch', 'Resolution is 50–100% of the 1080p output. Fixed 60 fps; no FSR or frame generation.'),
    'switch-handheld': ('Switch — handheld', 'switch', 'Resolution is 50–100% of the 720p output. The handheld GPU profile defaults to 384 MHz; there is no clock menu option.'),
    'vita': ('PS Vita / PS TV', 'ps', '360p / 480p / 544p, 30 / 60 fps. FXAA is conditional on the renderer. PSP STAGES is Vita-only.'),
    'vita-opt': ('PS Vita — optimized build', 'ps', 'Same Vita options, plus the existing RENDER CORE switch of OR2_VITA_OPT.'),
    'xbox': ('Xbox One / Series', 'xbox', 'Direct3D 11. 120 Hz requires a compatible output; no FSR or frame-generation rows.'),
}


def build(current, base_profile, platform):
    if platform not in PLATFORMS:raise ValueError('Unknown platform')
    video=current['settings']['platformChoices'][platform]
    originals={row['label']:row for row in current['settings']['originalRows']}
    result=settings_mockup.build(current,base_profile)
    menus,profile=result['menus'],result['profile']
    def native(ident):
        row=copy.deepcopy(video[ident]);row['choiceSource']='shared settings_choices'
        return row
    desktop=platform in ('windows','linux','macos')
    switch=platform.startswith('switch-')
    vita=platform.startswith('vita')
    display=[native(k) for k in ('display-mode','aspect-ratio','resolution','frame-rate')
             if k not in ('display-mode','frame-rate') or video[k]['available']]
    # Inventory stays stable while conditional dependencies change values in the preview.
    menus['display']['rows']=display
    menus['configuration']=copy.deepcopy(current['configuration'])
    menus['hd-packs']=copy.deepcopy(current['hd-packs'])
    controls=[copy.deepcopy(r) for r in current['controls']['rows'] if r['label'] not in ('BUTTON ICONS','VIBRATION','VIBRATION LEVEL')]
    if not vita:
        strength=originals['VIBRATION LEVEL']
        controls.insert(4,dict(label='VIBRATION',choices=['Off',*strength['choices'][1:]],index=len(strength['choices'])-1,
                              choiceSource='shared vibration strength choices; combined selector requested by user'))
    for row in controls:
        if row['label']=='SENSITIVITY':
            row.update(kind=1,index=5,choices=[str(i) for i in range(11)],
                       choiceSource='review proposal: eleven sensitivity values, shared volume gauge',
                       condition='Eleven sensitivity values (0-10), using the shared volume gauge; 5 retains the original center response.')
    menus['controls']['rows']=controls
    camera=copy.deepcopy(originals['CAMERA'])
    camera['condition']='Original game text. Main-menu availability is preserved; Custom depends on CUSTOM VIEW.'
    menus['gameplay']['rows'].insert(0,camera)
    for row in menus['gameplay']['rows']:
        if row['label']=='OUTRUN2SP DIFFICULTY':row.update(copy.deepcopy(originals[row['label']]))
    for row in menus['interface']['rows']:
        if row['label']=='LANGUAGE':row.update(native('language'))
    menus['tweaks']['rows']=[r for r in menus['tweaks']['rows'] if r['label']!='DEBUG COURSE']
    if platform=='windows':menus['tweaks']['rows'].append(native('graphics-api'))
    graphics=[copy.deepcopy(r) for r in current['graphics']['rows'] if r['label'] not in ('HUD','JP CLARISSA')]
    graphics += [native('anti-aliasing'),native('texture-filter')]
    if desktop:
        graphics += [native('upscaling'),native('fsr-processing')]
        if platform!='macos':graphics += [native('fsr-sharpening'),native('frame-generation')]
    if vita:graphics.append(copy.deepcopy(originals['PSP STAGES']))
    if platform=='vita-opt':graphics.append(copy.deepcopy(originals['RENDER CORE']))
    # The graphics order (user 2026-11-29): image, content, lighting, cars.
    priority=['ANTI-ALIASING','TEXTURE FILTER','DRAW DISTANCE','UPSCALING','FSR PROCESSING','FSR SHARPENING','FRAME GENERATION',
              'MODELS','TEXTURES','HD PACK','LIGHTING','CAR LIGHTING','SUN','SUN STRENGTH','BLOOM','BLOOM STRENGTH','BLOOM QUALITY',
              'CAR SHADOW','TRAFFIC SHADOWS','CAR REFLECTIONS','HD CHARACTERS',
              'PSP STAGES','RENDER CORE','HANDHELD GPU']
    graphics.sort(key=lambda r:priority.index(r['label']))
    menus['graphics']['rows']=graphics
    result['order'].insert(result['order'].index('controls')+1,'configuration')
    result['order'].insert(result['order'].index('graphics')+1,'hd-packs')
    result['parent'].update({'configuration':'controls','hd-packs':'graphics'})
    profile['menus']['configuration']=copy.deepcopy(base_profile.get('menus',{}).get('configuration',{}))
    profile['metadata'].update(menuSet=MENU_SET,platform=platform,proposalRevision=2,reviewState='draft',
                              scope='editable platform menu organization; explicit reviewed exports are compiled into the game')
    row_bank,organization={},{}
    for key,_ in settings_mockup.CATEGORIES:
        organization[key]=[]
        for row in menus[key]['rows']:
            ident=re.sub(r'[^a-z0-9]+','-',row['label'].lower()).strip('-')
            if ident in row_bank:raise ValueError('Duplicate option: '+ident)
            row_bank[ident]=copy.deepcopy(row)
            if ident=='look-around':row_bank[ident]['label']='CAMERA LOOK AROUND'
            if ident=='smooth-views':row_bank[ident]['label']='SMOOTH CAMERA'
            row_bank[ident].setdefault('choiceSource','shared enhancements menu / owned retail text')
            organization[key].append(ident)
    profile['organization']=organization
    result.update(rowBank=row_bank,categories=[dict(id=k,title=t) for k,t in settings_mockup.CATEGORIES],
                  platforms=[dict(id=k,title=v[0]) for k,v in PLATFORMS.items()],strictChoices=True,
                  platform=dict(id=platform,title=PLATFORMS[platform][0],buttons=PLATFORMS[platform][1],note=PLATFORMS[platform][2]))
    return result


def apply_seed(catalog, seed, seed_sha256):
    """Transfer authored PS5 layout and option order by stable IDs, filtering capabilities."""
    profile=copy.deepcopy(catalog['profile'])
    profile['defaults'].update(copy.deepcopy(seed.get('defaults',{})))
    profile['families']=copy.deepcopy(seed.get('families',profile['families']))
    for key,fields in seed.get('menus',{}).items():
        if key in catalog['menus']:profile['menus'][key]=copy.deepcopy(fields)
    organization={key:[] for key in profile['organization']}
    content={key:copy.deepcopy(value) for key,value in seed.get('content',{}).items()
             if key not in organization and key in catalog['menus']}
    platform_choices={'camera','aspect-ratio','resolution','frame-rate','anti-aliasing','upscaling','fsr-processing',
                      'fsr-sharpening','frame-generation','graphics-api','handheld-gpu','vibration'}
    seen=set()
    for key in organization:
        source=seed.get('organization',{}).get(key,[])
        edit=seed.get('content',{}).get(key,{})
        order=edit.get('order',list(range(len(source))))
        if sorted(order)!=list(range(len(source))):raise ValueError('Invalid PS5 seed row order')
        edits={}
        for i in order:
            ident=source[i]
            if ident not in catalog['rowBank']:continue
            if ident in seen:raise ValueError('Duplicate seed option')
            seen.add(ident);destination=len(organization[key]);organization[key].append(ident)
            override=copy.deepcopy(edit.get('rows',{}).get(str(i),{}))
            if ident in platform_choices:override.pop('choices',None)
            if override:edits[str(destination)]=override
        if edits:content[key]={'rows':edits}
    for key,identifiers in catalog['profile']['organization'].items():
        for ident in identifiers:
            if ident not in seen:organization[key].append(ident);seen.add(ident)
    profile['organization']=organization;profile['content']=content
    if 'autoFitMenus' in seed:profile['autoFitMenus']=[key for key in seed['autoFitMenus'] if key in catalog['menus']]
    profile['metadata'].update(basePlatform='ps5',seedSha256=seed_sha256,reviewState='draft')
    profile['metadata']['sensitivityGaugeRevision']=seed.get('metadata',{}).get('sensitivityGaugeRevision',0)
    organized(catalog,profile)
    catalog=copy.deepcopy(catalog);catalog['profile']=profile
    return catalog


def organized(catalog, profile):
    groups=profile.get('organization')
    expected=catalog['profile']['organization']
    if not isinstance(groups,dict) or set(groups)!=set(expected):raise ValueError('Invalid menu categories')
    flattened=[]
    for rows in groups.values():
        if not isinstance(rows,list) or not rows or any(not isinstance(r,str) for r in rows):raise ValueError('Every category must retain at least one option')
        flattened+=rows
    if len(flattened)!=len(set(flattened)) or set(flattened)!=set(catalog['rowBank']):
        raise ValueError('Each supported option must occur exactly once')
    menus=copy.deepcopy(catalog['menus'])
    for key,rows in groups.items():menus[key]['rows']=[dict(copy.deepcopy(catalog['rowBank'][r]),optionId=r) for r in rows]
    return menus


def migrate_profile(profile):
    """Migrate reviewed controls and retired rows without changing authored organization."""
    metadata=profile.setdefault('metadata',{})
    groups=profile.get('organization',{})
    if 'tweaks' in groups:
        present={row for rows in groups.values() for row in rows}
        groups['tweaks'].extend(row for row in ('i-want-all-cars','i-want-all-courses') if row not in present)
    if metadata.get('menuSet') in ('platform-settings','pause-direct') and metadata.get('sensitivityGaugeRevision',0)<1:
        for menu,keys in profile.get('organization',{}).items():
            if 'sensitivity' not in keys or any(k in keys for k in ('effects-volume','vehicle-volume','music-volume')):continue
            fields={**profile.get('defaults',{}),**profile.get('families',{}).get('options',{}),**profile.get('menus',{}).get(menu,{})}
            # Native sensitivity starts 54.5 left of its anchor; volume starts 13.5 right.
            # Keep the visible left edge when adopting the volume artwork.
            profile.setdefault('menus',{}).setdefault(menu,{})['slider.x']=fields.get('slider.x',188.5)-68*fields.get('slider.scaleX',1)
        metadata['sensitivityGaugeRevision']=1
    if not profile.get('metadata',{}).get('platform','').startswith('switch-'):return profile
    for menu,rows in profile.get('organization',{}).items():
        if 'handheld-gpu' not in rows:continue
        remap={i:len([r for r in rows[:i] if r!='handheld-gpu']) for i,r in enumerate(rows) if r!='handheld-gpu'}
        edit=profile.get('content',{}).get(menu,{})
        if 'order' in edit:edit['order']=[remap[i] for i in edit['order'] if i in remap]
        if 'rows' in edit:edit['rows']={str(remap[int(i)]):value for i,value in edit['rows'].items() if int(i) in remap}
        profile['organization'][menu]=[r for r in rows if r!='handheld-gpu']
    return profile


def draft_name(platform):
    if platform not in PLATFORMS:raise ValueError('Unknown platform')
    return 'layout-platform-settings-'+platform+'.json'
