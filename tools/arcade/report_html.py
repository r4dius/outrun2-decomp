#!/usr/bin/env python3
# Arcade / PC report pages: <report>/index.html and one page per section, from what report_models.py,
# report_textures.py, report_data_diff.py and the in-game capture runs left in <report>.
#   python report_html.py <report folder> [--model-table <arcade_model_table.inc>]
# Every element has an id to name in a request: M:<file> (a model file), M:<file>#<object> (one object),
# T<number> (a replaced texture), P<hash> (a PC texture kept), G:<stage>/<frame> (an in-game pair).
import html, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
STAGE_NAMES = {'palm': 'Palm Beach', 'lake': 'Deep Lake', 'indu': 'Industrial Complex', 'alpi': 'Alpine', 'snow': 'Snow Mountain',
    'clou': 'Cloudy Highland', 'cast': 'Castle Wall', 'ghos': 'Ghost Forest', 'fore': 'Coniferous Forest', 'dese': 'Desert',
    'tuli': 'Tulip Garden', 'metr': 'Metropolis', 'ruin': 'Ancient Ruins', 'cape': 'Cape Way', 'impe': 'Imperial Avenue',
    'beac': 'Beach', 'sequ': 'Sequoia', 'niag': 'Niagara', 'lasv': 'Las Vegas', 'alas': 'Alaska', 'gran': 'Grand Canyon',
    'sanf': 'San Francisco', 'amaz': 'Amazon', 'mach': 'Machu Picchu', 'yose': 'Yosemite', 'maya': 'Maya', 'newy': 'New York',
    'prin': 'Prince Edward Island', 'flor': 'Florida', 'east': 'Easter Island'}
CSS = '''<style>
:root{--bg:#f6f6f4;--fg:#1d1d1f;--mut:#666;--card:#fff;--line:#ddd;--acc:#b0411e}
@media (prefers-color-scheme:dark){:root{--bg:#18181b;--fg:#ececee;--mut:#a0a0a8;--card:#222226;--line:#333;--acc:#ff9a6a}}
body{background:var(--bg);color:var(--fg);font:15px/1.5 system-ui,sans-serif;margin:0 auto;max-width:1500px;padding:16px}
a{color:var(--acc)} h1,h2,h3{line-height:1.2} code{font-size:13px}
.pair{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin:6px 0 18px}
.pair figure{margin:0;background:var(--card);border:1px solid var(--line)} .pair img{width:100%;display:block}
figcaption{font-size:13px;color:var(--mut);padding:3px 6px}
table{border-collapse:collapse;width:100%} td,th{border-bottom:1px solid var(--line);padding:4px 6px;text-align:left;vertical-align:top;font-size:14px}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(300px,1fr));gap:10px}
.tex{background:var(--card);border:1px solid var(--line);padding:6px;font-size:13px} .tex img{max-width:100%;image-rendering:pixelated}
.id{font-family:ui-monospace,monospace;font-weight:600}
nav a{margin-right:14px}
</style>'''

def page(path, title, body, depth=0):
    up = '../' * depth
    nav = '<nav><a href="%sindex.html">Index</a><a href="%scircuits.html">Circuits</a><a href="%sobjects.html">Objects and cars</a><a href="%stextures.html">Textures</a><a href="%singame.html">In game</a><a href="%sother.html">Other differences</a></nav>' % ((up,) * 6)
    open(path, 'w', encoding='utf-8', newline='\n').write('<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>%s</title>%s<body>%s<h1>%s</h1>%s</body></html>' % (html.escape(title), CSS, nav, html.escape(title), body))

def model_table(path):
    out = {}
    for l in open(path):
        m = re.match(r'\{"([^"]+)","([^"]*)"\}', l)
        if m:
            out[m.group(1)] = m.group(2)
    return out

def describe(entry):
    if entry is None: return 'not in the table'
    if entry == '': return 'section list: the arcade file as it is'
    if entry.startswith('m:'):
        objs = entry[2:].split(';')[0].split(',')
        kept = [str(i) for i, x in enumerate(objs) if x == '-1']
        return 'merged: %d objects, %d from the arcade%s' % (len(objs), len(objs) - len(kept), (', PC kept for #' + ' #'.join(kept)) if kept else '')
    return 'the arcade file as it is (its textures in the PC order)'

def stage_of(rel):
    m = re.search(r'stage/([a-z]+)/', rel) or re.search(r'_(%s)(_|$)' % '|'.join(STAGE_NAMES), os.path.basename(rel))
    return m.group(1) if m else None

def model_section(report, table, circuits):
    root = os.path.join(report, 'models'); items = []
    for d, _, files in os.walk(root):
        if 'meta.json' in files:
            meta = json.load(open(os.path.join(d, 'meta.json')))
            rel = os.path.relpath(d, report).replace(os.sep, '/')
            items.append((rel, meta, sorted((f for f in files if f.startswith('pc_') and f.endswith('.jpg')), key=lambda f: ('overview' not in f, 'iso' not in f, f))))
    body = []
    groups = {}
    for rel, meta, pcs in items:
        name = os.path.basename(rel)
        is_circuit = name.startswith('cs_')
        if is_circuit != circuits:
            continue
        key = stage_of(meta['file']) or ('cars' if 'cars/' in meta['file'] else meta['file'].split('/')[0])
        groups.setdefault(key, []).append((rel, meta, pcs))
    kind = 'circuits' if circuits else 'objects'
    os.makedirs(os.path.join(report, 'pages'), exist_ok=True)
    for key in sorted(groups):
        title = STAGE_NAMES.get(key, key); b = []
        tri = lambda m, s: sum(x[1].get(s, {}).get('triangles') or 0 for x in groups[key])
        body.append('<li><a href="pages/%s_%s.html">%s</a>: %d files, PC %d triangles, arcade %d</li>' % (
            kind, key, html.escape(title), len(groups[key]), tri(0, 'pc'), tri(0, 'arcade')))
        for rel, meta, pcs in sorted(groups[key]):
            f = meta['file']; pid = 'M:' + f.replace('_pmt.sz', '')
            p, a = meta.get('pc', {}), meta.get('arcade', {})
            b.append('<h2 id="%s"><span class="id">%s</span></h2><p>%s. PC %s objects, %s triangles, %s textures; arcade %s objects, %s triangles, %s textures.</p>' % (
                html.escape(pid), html.escape(pid), html.escape(describe(table.get(f))), p.get('objects'), p.get('triangles'), p.get('textures'),
                a.get('objects'), a.get('triangles'), a.get('textures')))
            for img in pcs:
                view = img[3:-4]; ar = 'arcade_' + img[3:]
                b.append('<div class="pair"><figure><a href="../%s/%s"><img loading="lazy" src="../%s"></a><figcaption>PC, %s</figcaption></figure><figure><a href="../%s/%s"><img loading="lazy" src="../%s"></a><figcaption>Arcade, %s</figcaption></figure></div>' % (
                    rel, img, thumb(report, rel, img), view, rel, ar, thumb(report, rel, ar), view))
        page(os.path.join(report, 'pages', '%s_%s.html' % (kind, key)), '%s: %s' % ('Circuit' if circuits else 'Objects', title), '\n'.join(b), 1)
    return '<ul>' + '\n'.join(body) + '</ul>', sum(len(v) for v in groups.values())

def thumb(report, rel, img, width=1400):
    """A smaller copy for the pages (the link opens the full render): thumbs/<rel>/<img>."""
    from PIL import Image
    t = os.path.join('thumbs', rel, img); dst = os.path.join(report, t); src = os.path.join(report, rel, img)
    if os.path.exists(src) and (not os.path.exists(dst) or os.path.getmtime(dst) < os.path.getmtime(src)):
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        im = Image.open(src); im.thumbnail((width, width)); im.convert('RGB').save(dst, quality=85)
    return t.replace(os.sep, '/')

def textures_section(report):
    recs = json.load(open(os.path.join(report, 'textures', 'textures.json')))
    by = {}
    for r in recs:
        by.setdefault(r['group'], []).append(r)
    idx = ['<p>%d PC textures replaced by an arcade one, %d left as they are. Each tile: PC on the left (enlarged to the arcade size), arcade on the right, as the game shows them. Click a tile for its real size.</p><ul>' % (
        sum(r['state'] == 'arcade' for r in recs), sum(r['state'] == 'pc' for r in recs))]
    os.makedirs(os.path.join(report, 'pages'), exist_ok=True)
    for g in sorted(by):
        rs = by[g]; title = STAGE_NAMES.get(g, g)
        rep = [r for r in rs if r['state'] == 'arcade']; kept = [r for r in rs if r['state'] == 'pc']
        b = ['<p>%d replaced, %d kept as PC.</p><h2>Replaced</h2><div class="grid">' % (len(rep), len(kept))]
        for r in rep:
            b.append('<div class="tex"><a href="../textures/%s"><img loading="lazy" src="../textures/%s"></a><br><span class="id">%s</span> %s, PC %s &rarr; arcade %s %s%s</div>' % (
                r['image'], r['image'], r['id'], html.escape(r['pmt']), r['pc_size'], html.escape(r['arcade']), r['arcade_size'], ' (quarter)' if r.get('quad') else ''))
        b.append('</div><h2>Kept as PC</h2><div class="grid">')
        for r in kept:
            b.append('<div class="tex"><a href="../textures/%s"><img loading="lazy" src="../textures/%s"></a><br><span class="id">%s</span> %s, %s</div>' % (
                r['image'], r['image'], r['id'], html.escape(r['pmt']), r['pc_size']))
        b.append('</div>')
        page(os.path.join(report, 'pages', 'textures_%s.html' % g), 'Textures: %s' % title, '\n'.join(b), 1)
        idx.append('<li><a href="pages/textures_%s.html">%s</a>: %d replaced, %d kept</li>' % (g, html.escape(title), len(rep), len(kept)))
    idx.append('</ul>')
    return '\n'.join(idx)

# In game pages: three views of each pair, picked at the top of the page (kept in the browser): side by side,
# a slider (PC left of the bar, arcade right of it, the bar follows the pointer) and a hover swap (PC, the
# arcade picture while the pointer is over it; a tap swaps on touch screens).
COMPARE = r'''<style>
.modes{position:sticky;top:0;z-index:5;background:var(--bg);padding:8px 0;border-bottom:1px solid var(--line);margin-bottom:10px}
.modes button{font:inherit;padding:4px 12px;margin-right:6px;border:1px solid var(--line);background:var(--card);color:var(--fg);border-radius:6px;cursor:pointer}
.modes button.on{border-color:var(--acc);color:var(--acc);font-weight:600}
.stack,.cap{display:none}
.stack{position:relative;cursor:ew-resize;user-select:none;-webkit-user-select:none;touch-action:pan-y;border:1px solid var(--line);overflow:hidden}
.stack img{width:100%;display:block;pointer-events:none}
.stack .s-ar{position:absolute;left:0;top:0;clip-path:inset(0 0 0 50%)}
.stack .bar{position:absolute;top:0;bottom:0;left:50%;width:2px;margin-left:-1px;background:#fff;box-shadow:0 0 4px #000;pointer-events:none}
.stack .lb{position:absolute;top:8px;padding:2px 8px;background:rgba(0,0,0,.6);color:#fff;font-size:13px;border-radius:4px;pointer-events:none}
.stack .l{left:8px} .stack .r{right:8px}
.cap{font-size:13px;color:var(--mut);padding:3px 0 18px}
body.m-slider .cmp .pair,body.m-hover .cmp .pair{display:none}
body.m-slider .stack,body.m-hover .stack{display:block}
body.m-slider .cap,body.m-hover .cap{display:block}
body.m-hover .stack{cursor:pointer} body.m-hover .bar{display:none}
body.m-hover .stack .s-ar{clip-path:none!important;opacity:0}
body.m-hover .stack .r{display:none}
body.m-hover .stack:hover .s-ar,body.m-hover .stack.on .s-ar{opacity:1}
body.m-hover .stack:hover .r,body.m-hover .stack.on .r{display:block}
body.m-hover .stack:hover .l,body.m-hover .stack.on .l{display:none}
</style>
<div class="modes">View: <button data-m="side">Side by side</button><button data-m="slider">Slider</button><button data-m="hover">Hover swap</button></div>
<script>
(function(){
  function set(m){
    document.body.className = 'm-' + m;
    document.querySelectorAll('.modes button').forEach(function(b){ b.classList.toggle('on', b.dataset.m === m); });
    try { localStorage.setItem('or2-compare-mode', m); } catch (e) {}
  }
  function move(s, e){
    if (!document.body.classList.contains('m-slider')) return;
    var r = s.getBoundingClientRect(), x = Math.max(0, Math.min(100, (e.clientX - r.left) / r.width * 100));
    s.querySelector('.s-ar').style.clipPath = 'inset(0 0 0 ' + x + '%)';
    s.querySelector('.bar').style.left = x + '%';
  }
  document.addEventListener('DOMContentLoaded', function(){
    var m = 'slider';
    try { m = localStorage.getItem('or2-compare-mode') || m; } catch (e) {}
    document.querySelectorAll('.modes button').forEach(function(b){ b.onclick = function(){ set(b.dataset.m); }; });
    document.querySelectorAll('.stack').forEach(function(s){
      s.addEventListener('pointermove', function(e){ move(s, e); });
      s.addEventListener('pointerdown', function(e){ move(s, e); if (document.body.classList.contains('m-hover') && e.pointerType !== 'mouse') s.classList.toggle('on'); });
    });
    set(m);
  });
})();
</script>'''

def ingame_section(report):
    """One page per stage folder (ingame/<n>-<stage>, report_ingame_stages.py): PC / arcade pairs at the same
    instants, thumbnails linking to the 2560x1440 captures."""
    root = os.path.join(report, 'ingame'); items = []
    if not os.path.isdir(root):
        return '<p>No captures yet.</p>'
    os.makedirs(os.path.join(report, 'pages'), exist_ok=True)
    for run in sorted(os.listdir(root)):
        d = os.path.join(root, run)
        if not os.path.isdir(d):
            continue
        key = run.split('-', 1)[-1]; title = STAGE_NAMES.get(key, run)
        info = os.path.join(d, 'info.txt')
        b = ['<p>%s</p>' % html.escape(open(info).read()) if os.path.exists(info) else '']
        pairs = 0
        for f in sorted(x for x in os.listdir(d) if x.startswith('pc_') and x.endswith('.jpg')):
            a = 'arcade_' + f[3:]
            if not os.path.exists(os.path.join(d, a)):
                continue
            rel = 'ingame/' + run; gid = 'G:%s/%s' % (key, f[3:-4]); pairs += 1
            tp, ta = thumb(report, rel, f), thumb(report, rel, a)
            b.append('<div class="cmp"><div class="pair"><figure><a href="../%s/%s"><img loading="lazy" src="../%s"></a><figcaption><span class="id">%s</span> PC</figcaption></figure><figure><a href="../%s/%s"><img loading="lazy" src="../%s"></a><figcaption>Arcade</figcaption></figure></div>'
                     '<div class="stack"><img loading="lazy" src="../%s"><img class="s-ar" loading="lazy" src="../%s"><div class="bar"></div><span class="lb l">PC</span><span class="lb r">Arcade</span></div>'
                     '<div class="cap"><span class="id">%s</span> full size: <a href="../%s/%s">PC</a>, <a href="../%s/%s">arcade</a></div></div>' % (
                rel, f, tp, gid, rel, a, ta, tp, ta, gid, rel, f, rel, a))
        page(os.path.join(report, 'pages', 'ingame_%s.html' % key), 'In game: %s' % title, COMPARE + '\n'.join(b), 1)
        items.append('<li><a href="pages/ingame_%s.html">%s</a>: %d pairs</li>' % (key, html.escape(title), pairs))
    return '<ul>' + '\n'.join(items) + '</ul>'

if __name__ == '__main__':
    report = sys.argv[1]
    tpath = sys.argv[sys.argv.index('--model-table') + 1] if '--model-table' in sys.argv else os.path.join(HERE, '..', '..', 'src', 'enhancements', 'arcade_model_table.inc')
    table = model_table(tpath)
    circ, nc = model_section(report, table, True)
    objs, no = model_section(report, table, False)
    page(os.path.join(report, 'circuits.html'), 'Circuits: PC / arcade', '<p>One page per stage. Every course (cs_cs: the road and its scenery, cs_env: the surroundings, cs_bk: the distant backdrop), rendered from the model files with the same cameras for both versions: a top-down overview, two three-quarter views, then oblique close-ups of every cell of an 8 x 8 grid (r = row from the top, c = column). Click an image for its full size (4096 px). Placed props (obj_course_obj_*, trees, signs) are in Objects.</p>' + circ)
    page(os.path.join(report, 'objects.html'), 'Objects and cars: PC / arcade', '<p>One page per stage or group. Every other model file the game builds from the arcade: props placed along the courses, skies, cars, bonus objects, endings. Overview from above and two three-quarter views.</p>' + objs)
    page(os.path.join(report, 'textures.html'), 'Textures: PC / arcade', textures_section(report))
    page(os.path.join(report, 'ingame.html'), 'In game: PC / arcade', '<p>Every stage of both courses (OutRun 2 and OutRun 2 SP), the port in a race at the same instants (fixed clock, timer held), all PC (MODELS PC, TEXTURES PC) next to all arcade (MODELS Arcade, TEXTURES Arcade). One page per stage.</p>' + ingame_section(report))
    other = os.path.join(report, 'other.html.part')
    page(os.path.join(report, 'other.html'), 'Other differences', open(other, encoding='utf-8').read() if os.path.exists(other) else '<p>To write.</p>')
    intro = os.path.join(report, 'index.html.part')
    page(os.path.join(report, 'index.html'), 'OutRun 2 SP SDX (arcade) / OutRun 2006 PC: differences', (open(intro, encoding='utf-8').read() if os.path.exists(intro) else '') +
         '<ul><li><a href="circuits.html">Circuits</a>: %d model files</li><li><a href="objects.html">Objects and cars</a>: %d model files</li><li><a href="textures.html">Textures</a></li><li><a href="ingame.html">In game</a></li><li><a href="other.html">Other differences</a> (fog, glow, shadows, data files)</li></ul>' % (nc, no))
    print('pages written to', report)
