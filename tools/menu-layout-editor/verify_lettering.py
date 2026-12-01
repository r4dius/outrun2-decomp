"""Exercise real-context lettering edits, exact resets and browser interactions."""
from pathlib import Path
import argparse
import copy
import json
import os
import sys
import urllib.request

ROOT=Path(__file__).resolve().parents[2]


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--url',default='http://127.0.0.1:59106')
    args=parser.parse_args()
    url=args.url.rstrip('/')
    def get(path):return json.load(urllib.request.urlopen(url+path,timeout=30))
    def post(path,data):
        request=urllib.request.Request(url+path,json.dumps(data).encode(),{'Content-Type':'application/json'})
        return json.load(urllib.request.urlopen(request,timeout=30))
    catalog=get('/api/lettering/catalog')
    assert len(catalog['labels'])==667
    baseline=copy.deepcopy(catalog['baseline'])
    def render(scene,context=None,draft=baseline,**extra):
        return post('/api/lettering/render',dict(scene=scene['token'],frame=scene['frame'],draft=draft,**({'context':context['id']} if context else {}),**extra))
    for scene in catalog['scenes']:render(scene)
    for context in catalog['contexts']:
        scene=next(s for s in catalog['scenes'] if s['token']==context['instances'][0]['token'])
        result=render(scene,context)
        assert result['background'].endswith(context['id']+'.jpg')
        assert all('label' in q for q in result['quads'])
        expected={w['key'] for w in context.get('widgets',[])}
        actual={catalog['labels'][q['label']]['key'] for q in result['quads']}
        assert expected<=actual,(context['id'],expected-actual)
        original=render(scene,context,original=True)
        assert original['quads']==[] and '/original/' in original['background']
    assert catalog['baseline']==baseline
    scene=next(s for s in catalog['scenes'] if s['token']==0x440045)
    context=next(c for c in catalog['contexts'] if c['screenId']=='outrun-select-33' and c['instances'][0]['token']==0x440045)
    label=next(l for l in catalog['labels'] if l['id'] in scene['labels'] and l['text']=='SELECT TRANSMISSION')
    before=render(scene,context)
    def bounds(result,ident):
        vertices=[v for q in result['quads'] if q.get('label')==ident for v in q['vertices']]
        assert vertices,ident
        return [min(v[0] for v in vertices),min(v[1] for v in vertices),max(v[0] for v in vertices),max(v[1] for v in vertices)]
    changed=copy.deepcopy(baseline);changed['edits'][label['key']]={'wordSpacing':12}
    after=render(scene,context,changed)
    a,b=bounds(before,label['id']),bounds(after,label['id'])
    assert b[2]-b[0]>a[2]-a[0]+10
    assert bounds(render(scene,context),label['id'])==a
    showroom=next(c for c in catalog['contexts'] if c['screenId']=='showroom-stages-37')
    shop_scene=next(s for s in catalog['scenes'] if s['token']==showroom['instances'][0]['token'])
    money=next(l for l in catalog['labels'] if l['key']=='widget:showroom.money')
    initial=render(shop_scene,showroom);changed=copy.deepcopy(baseline)
    changed['edits'][money['key']]={'x':money['x']+13,'y':money['y']+7}
    shifted=render(shop_scene,showroom,changed)
    a,b=bounds(initial,money['id']),bounds(shifted,money['id'])
    assert abs((b[0]-a[0])-13)<.01 and abs((b[1]-a[1])-7)<.01,(a,b)
    assert bounds(render(shop_scene,showroom),money['id'])==a
    # Absolute coordinates have the same visible origin in unrelated menus.
    for target in [context,next(c for c in catalog['contexts']if c['screenId']=='c2c-missions-24')]:
        target_scene=next(s for s in catalog['scenes']if s['token']==target['instances'][0]['token'])
        initial=render(target_scene,target)
        item=next(e for e in initial['elements']if catalog['labels'][e['label']]['anchor']==0)
        for x,y in [(0,0),(64,32)]:
            changed=copy.deepcopy(baseline);changed['positions'][item['id']]={'x':x,'y':y}
            placed=next(e for e in render(target_scene,target,changed)['elements']if e['id']==item['id'])
            assert abs(placed['bounds'][0]-x)<1e-7 and abs(placed['bounds'][1]-y)<1e-7,placed
            changed['edits'][catalog['labels'][item['label']]['key']]={'capHeight':22,'scaleX':1.2}
            resized=next(e for e in render(target_scene,target,changed)['elements']if e['id']==item['id'])
            assert abs(resized['bounds'][0]-x)<1e-7 and abs(resized['bounds'][1]-y)<1e-7,resized
    repeated=[e for e in before['elements']if catalog['labels'][e['label']]['text']=='TRANSMISSION']
    assert len(repeated)==2
    changed=copy.deepcopy(baseline);changed['positions'][repeated[0]['id']]={'x':20,'y':40}
    moved=render(scene,context,changed)
    untouched=next(e for e in moved['elements']if e['id']==repeated[1]['id'])
    assert untouched['position']==repeated[1]['position']
    print(f"Native: {len(catalog['scenes'])} layers, {len(catalog['contexts'])} complete contexts, clean originals, word spacing, dynamic widgets and exact resets passed",flush=True)

    try:from playwright.sync_api import sync_playwright
    except ImportError:
        sys.path.insert(0,str(Path(os.environ['LOCALAPPDATA'])/'Codex/menu-editor-qa'))
        from playwright.sync_api import sync_playwright
    output=ROOT/'work/menu-layout-editor/lettering-qa';output.mkdir(exist_ok=True)
    with sync_playwright() as playwright:
        browser=playwright.chromium.launch(executable_path=str(Path(os.environ['PROGRAMFILES'])/'Google/Chrome/Application/chrome.exe'),headless=True)
        page=browser.new_page(viewport={'width':1920,'height':1080},device_scale_factor=1)
        errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
        page.goto(url+'/lettering')
        def ready():page.wait_for_function("document.querySelector('#status').textContent.includes('text elements')")
        ready()
        assert page.locator('#mode').input_value()=='context'
        assert page.locator('#frame').is_disabled()
        assert page.locator('#context').input_value()==context['id']
        page.locator('#field-wordSpacing').fill('9');page.locator('#field-wordSpacing').dispatch_event('change')
        page.wait_for_function("document.querySelector('#status').textContent.includes('1 edited')")
        with page.expect_download() as download:page.locator('#export').click()
        download.value.save_as(str(output/'export-test.json'))
        exported=json.loads((output/'export-test.json').read_text())
        assert exported['edits'][label['key']]['wordSpacing']==9
        page.locator('#field-wordSpacing').locator('..').get_by_role('button',name='Reset',exact=True).click()
        page.wait_for_function("document.querySelector('#status').textContent.includes('0 edited')")
        page.locator('#undo').click();assert page.locator('#field-wordSpacing').input_value()=='9'
        page.locator('#redo').click();assert page.locator('#field-wordSpacing').input_value()=='0'
        page.locator('#file').set_input_files(str(output/'export-test.json'))
        page.wait_for_function("document.querySelector('#status').textContent.includes('1 edited')")
        assert page.locator('#field-wordSpacing').input_value()=='9'
        page.locator('#reset-all').click();page.wait_for_function("document.querySelector('#status').textContent.includes('0 edited')")
        def screen_point(box):
            rect=page.locator('#preview').bounding_box()
            return (rect['x']+(240+(box[0]+box[2])/2*2.25)/1920*rect['width'],
                    rect['y']+(box[1]+box[3])/2/480*rect['height'])
        automatic=next(catalog['labels'][q['label']] for q in before['quads'] if catalog['labels'][q['label']]['text']=='AUTOMATIC')
        x,y=screen_point(bounds(before,automatic['id']))
        page.mouse.move(x,y);page.mouse.down();page.mouse.move(x+24,y+10,steps=6);page.mouse.up();ready()
        assert page.locator('#name').inner_text()=='AUTOMATIC'
        automatic_base=next(e['baseline']['x']for e in before['elements']if e['label']==automatic['id'])
        assert abs(float(page.locator('#field-x').input_value())-automatic_base)>1
        page.locator('#reset').click();page.wait_for_function("document.querySelector('#status').textContent.includes('0 edited')")
        assert abs(float(page.locator('#field-x').input_value())-automatic_base)<.001
        # A click on a different layer keeps the same full game screen.
        other=next(q for q in before['hitQuads'] if q['scene']!=scene['token'] and catalog['labels'][q['label']]['text']=='CHANGE CLASS')
        v=other['vertices'];box=[min(p[0]for p in v),min(p[1]for p in v),max(p[0]for p in v),max(p[1]for p in v)]
        x,y=screen_point(box);page.mouse.click(x,y);ready()
        assert page.locator('#scene').input_value()==str(other['scene'])
        assert page.locator('#context').input_value().startswith('outrun-select-33-')
        page.locator('#scene').select_option(str(scene['token']));ready()
        page.locator('#retail').click();page.wait_for_function("document.querySelector('#status').textContent.includes('Original artwork')")
        page.locator('#edited').click();page.wait_for_function("document.querySelector('#status').textContent.includes('New lettering')")
        # Screen positions and every style field survive local comparison.
        for field,value in [('x','64'),('y','32'),('capHeight','22'),('scaleX','1.2'),('color','#f15566'),('letterSpacing','1.5'),('wordSpacing','7')]:
            page.locator('#field-'+field).fill(value);page.locator('#field-'+field).dispatch_event('change');ready()
        values={field:page.locator('#field-'+field).input_value()for field in ['x','y','capHeight','scaleX','color','letterSpacing','wordSpacing']}
        image_before=page.locator('#preview').evaluate('(canvas)=>canvas.toDataURL()')
        requests=[];page.on('request',lambda r:requests.append(r.url)if '/api/lettering/render'in r.url else None)
        elapsed=page.evaluate("""()=>{const start=performance.now();for(let i=0;i<10;i++){document.querySelector('#retail').click();document.querySelector('#edited').click();}return performance.now()-start;}""")
        assert not requests,requests
        assert page.locator('#preview').evaluate('(canvas)=>canvas.toDataURL()')==image_before
        assert values=={field:page.locator('#field-'+field).input_value()for field in values}
        assert elapsed/20<25,elapsed
        print(f'Comparison: 20 toggles, no renderer requests, identical edited pixels, {elapsed/20:.2f} ms per toggle',flush=True)
        page.reload();ready()
        assert page.locator('#field-x').input_value()=='64'
        assert page.locator('#field-y').input_value()=='32'
        page.locator('#reset-all').click();page.wait_for_function("document.querySelector('#status').textContent.includes('0 edited')")
        page.locator('#guides').uncheck()
        page.screenshot(path=str(output/'editor.png'))
        with page.expect_download() as download:page.locator('#capture').click()
        download.value.save_as(str(output/'transmission.png'))
        page.locator('#resolution').select_option('3840,2160');assert page.locator('#preview').get_attribute('width')=='3840'
        page.locator('#resolution').select_option('1920,1080')
        for ident,name in [('c2c-missions-24','missions'),('showroom-stages-37','showroom')]:
            target=next(c for c in catalog['contexts'] if c['screenId']==ident)
            token=target['instances'][0]['token']
            page.locator('#scene').select_option(str(token));ready()
            page.locator('#context').select_option(target['id']);ready()
            with page.expect_download() as download:page.locator('#capture').click()
            download.value.save_as(str(output/(name+'.png')))
        page.locator('#mode').select_option('isolated');ready();assert page.locator('#frame').is_enabled()
        assert not errors,errors
        browser.close()
    print('Browser: complete backgrounds, editing, export/import, mouse dragging, cross-layer selection, resets, undo/redo, original reference, isolated mode and 4K passed',flush=True)


if __name__=='__main__':main()
