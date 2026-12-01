"""Editable settings proposal; it never changes the game's menu catalog."""
import copy

MENU_SET='settings-mockup'
CATEGORIES=[('gameplay','Gameplay'),('controls','Controls'),('display','Display'),
            ('graphics','Graphics'),('audio','Audio'),('interface','Interface'),
            ('online','Online'),('tweaks','Tweaks'),('fixes','Fixes')]


def build(current, base_profile):
    def take(menu, label):
        result=copy.deepcopy(next(r for r in current[menu]['rows'] if r['label']==label))
        result.pop('sprite',None);result.pop('frame',None);result.pop('opens',None)
        return result
    def option(label, choices, index=0):
        return dict(label=label,choices=choices,index=index)
    def page(title, rows):
        return dict(title=title,family='options',left='RESET',rows=rows)

    menus={key:copy.deepcopy(current[key]) for key in ('retry','quit','custom-view','exit-game')}
    menus['pause']=dict(title='Pause',family='pause',left='SELECT',rows=[
        option('RETURN TO GAME',[]),dict(option('RETRY',[]),opens='retry'),
        dict(option('SETTINGS',[]),opens='settings'),dict(option('QUIT',[]),opens='quit')])
    menus['settings']=dict(title='Settings',family='options',left='SELECT',rows=[
        dict(option(title.upper(),[]),opens=key) for key,title in CATEGORIES])
    camera=[take('camera',r['label']) for r in current['camera']['rows']]
    for r in camera:
        if r['label']=='EDIT CUSTOM VIEW':r['opens']='custom-view'
    menus['gameplay']=page('Gameplay',[
        copy.deepcopy(next(r for r in current['settings']['originalRows'] if r['label']=='OUTRUN2SP DIFFICULTY')),
        take('game','C2C MANUAL GEARS'),take('settings','DISPLAY GHOST CARS'),*camera])
    controls=[take('controls',r['label']) for r in current['controls']['rows'] if r['label'] not in ('CONFIGURATION','BUTTON ICONS')]
    if not any(r['label']=='VIBRATION' for r in controls):
        controls[3:3]=[option('VIBRATION',['Off','On'],1),copy.deepcopy(next(r for r in current['settings']['originalRows'] if r['label']=='VIBRATION LEVEL'))]
    for source in current['configuration']['rows']:
        r=copy.deepcopy(source);r['label']+=' INPUT';controls.append(r)
    menus['controls']=page('Controls',controls)
    menus['display']=page('Display',[take('settings',label) for label in ('ASPECT RATIO','RESOLUTION','FRAME RATE')])
    graphics=[take('graphics',r['label']) for r in current['graphics']['rows'] if r['label'] not in ('HUD','JP CLARISSA')]
    pack=next(r for r in graphics if r['label']=='HD PACK')
    pack['choices']=[r['label'] for r in current['hd-packs']['rows']];pack['index']=0
    graphics += [take('settings',r['label']) for r in current['settings']['rows']
                 if r['label'] not in ('ASPECT RATIO','RESOLUTION','FRAME RATE','SPEEDOMETER','DISPLAY GHOST CARS','LOG FILE','LANGUAGE')]
    menus['graphics']=page('Graphics',graphics)
    menus['audio']=page('Audio',copy.deepcopy(current['audio']['rows']))
    menus['interface']=page('Interface',[
        copy.deepcopy(next(r for r in current['settings']['originalRows'] if r['label']=='LANGUAGE')),
        take('controls','BUTTON ICONS'),take('graphics','HUD'),take('game','HUD TOGGLE'),
        take('settings','SPEEDOMETER'),*[take('game',label) for label in ('OUTRUN MILES','MENU WRAP','SKIPPABLE LOGOS')]])
    menus['online']=page('Online',[take('game',label) for label in ('HIDE ONLINE TEXT','ONLINE CHAT','ONLINE NOTICES','UPNP')])
    menus['tweaks']=page('Tweaks',[
        dict(label='I WANT ALL CARS',choices=['Off','On'],index=0,choiceSource='unlock_all_cars'),
        dict(label='I WANT ALL COURSES',choices=['Off','On'],index=0,choiceSource='unlock_all_courses'),
        *[take('game',label) for label in ('NO TIMER','ADD HOLLY 2 MISSIONS','FORK ANIMATIONS')],
        take('graphics','JP CLARISSA'),take('settings','LOG FILE')])
    if any(r['label']=='DEBUG COURSE' for r in current['game']['rows']):
        menus['tweaks']['rows'].append(take('game','DEBUG COURSE'))
    menus['fixes']=page('Fixes',copy.deepcopy(current['fixes']['rows']))

    profile=copy.deepcopy(base_profile)
    profile['metadata'].update(menuSet=MENU_SET,proposalRevision=2,scope='settings organization mockup; not applied in game')
    profile['menus']={key:copy.deepcopy(value) for key,value in profile['menus'].items() if key in menus}
    for key in ['settings',*[key for key,_ in CATEGORIES]]:
        visible=min(14,len(menus[key]['rows']))
        height=104+16*max(8,visible)
        profile['menus'].setdefault(key,{}).update({
            'window.height':height,'window.y':(480-height)/2,'rows.visible':14,
            'label.y':0,'label.scaleY':1,'value.y':0})
    profile['menus']['pause']={'window.x':145,'window.y':156,'window.height':168}
    profile['menus']['custom-view'].update({'label.y':0,'label.scaleY':1,'value.y':0})
    order=['pause','settings',*[key for key,_ in CATEGORIES],'custom-view','retry','quit','exit-game']
    parent={key:'settings' for key,_ in CATEGORIES}
    parent.update({'settings':'pause','custom-view':'gameplay','retry':'pause','quit':'pause'})
    return dict(menus=menus,profile=profile,order=order,parent=parent)
