"""Make an offline PC explorer of native logs and diagnostic inventories; no timing emulation."""
import argparse
import hashlib
import html
import json
from pathlib import Path
import re
from gameplay_diagnostics import parse_report


def analyse(raw):
    text = raw.decode('utf-8', errors='replace')
    diagnostic = parse_report(text)
    performance = [{'cpu_thread_ms': float(cpu), 'gpu_ms': float(gpu), 'frame_ms': float(frame),
                    'cpu_mhz': int(cpu_clock), 'gpu_mhz': int(gpu_clock)}
                   for cpu,gpu,frame,cpu_clock,gpu_clock in re.findall(r'\[performance\].*?CPU-thread=([\d.]+) GPU=([\d.]+) frame=([\d.]+) ms clocks=(\d+)/(\d+) MHz',text)]
    hitches = []
    for line in text.splitlines():
        match = re.match(r'hitch frame (\d+) mode (\d+): ([\d.]+) ms',line)
        if match:
            hitches.append({'frame': int(match[1]), 'mode': int(match[2]), 'elapsed_ms': float(match[3]), 'raw': line})
    return {'schema': 1, 'scope': 'Recorded native measurements and CPU/resource inventory. No frame replay, emulation, interpolated Switch timing or exclusive cost attribution.',
            'source_sha256': hashlib.sha256(raw).hexdigest(), 'diagnostic': diagnostic,
            'performance_windows': performance, 'largest_hitches': sorted(hitches,key=lambda row:row['elapsed_ms'],reverse=True)[:50],
            'hitch_count': len(hitches),
            'model_transactions': re.findall(r'\[arcade_models\] models reloaded: [^\n]+',text)}


def table(headers, rows, table_id):
    heading = ''.join('<th scope="col"><button type="button">'+html.escape(value)+'</button></th>' for value in headers)
    body = ''.join('<tr>'+''.join('<td>'+html.escape(str(value))+'</td>' for value in row)+'</tr>' for row in rows)
    if not rows:
        body = '<tr><td colspan="'+str(len(headers))+'">Not recorded in this log.</td></tr>'
    return '<div class="scroll"><table id="'+table_id+'"><thead><tr>'+heading+'</tr></thead><tbody>'+body+'</tbody></table></div>'


def chart(windows):
    if not windows:
        return '<p>No native timing windows recorded.</p>'
    ceiling = max(16.667, max(max(row['cpu_thread_ms'],row['gpu_ms']) for row in windows))
    points = lambda key: ' '.join(f'{30+940*i/max(1,len(windows)-1):.2f},{215-180*row[key]/ceiling:.2f}' for i,row in enumerate(windows))
    budget_y = 215-180*16.667/ceiling
    return f'''<svg viewBox="0 0 1000 245" role="img" aria-label="Native CPU thread and GPU milliseconds per reporting window">
<line x1="30" y1="{budget_y:.2f}" x2="970" y2="{budget_y:.2f}" stroke="#536274" stroke-dasharray="6 5"/>
<text x="32" y="{max(18,budget_y-7):.2f}" fill="#b0bdcb">16.67 ms reference</text>
<polyline points="{points('cpu_thread_ms')}" fill="none" stroke="#efb65a" stroke-width="2"/>
<polyline points="{points('gpu_ms')}" fill="none" stroke="#65b4ff" stroke-width="2"/>
<text x="30" y="240" fill="#b0bdcb">Reporting window order; CPU thread elapsed in amber, GPU timestamp in blue. Not a per-frame replay.</text></svg>'''


def render(data, source_name):
    diagnostic = data['diagnostic']
    features = sorted(diagnostic.get('features',[]),key=lambda row:row['cpu_ms'],reverse=True)
    resources = sorted(diagnostic.get('resources',[]),key=lambda row:row['payload_bytes']+row['host_bytes'],reverse=True)
    bindings = {row['handle']:row['accepted_draws'] for row in diagnostic.get('bindings',[])}
    kinds = {1:'Buffer',2:'Declaration',3:'Vertex shader',4:'Pixel shader',5:'Texture',6:'Surface'}
    cpu_table = table(['Group','State','CPU scope total ms','Recorded calls','Skipped calls'],
                      [[row['key'],row['state'],row['cpu_ms'],row['calls'],row['skipped']] for row in features], 'cpu')
    resource_table = table(['Handle','Kind','References','Parent','Extent','Host bytes','Resource payload bytes','Accepted draw bindings','Retiring'],
                           [[row['handle'],kinds.get(row['kind'],str(row['kind'])),row['references'],row['parent'],f"{row['width']} × {row['height']} / {row['levels']} mips",row['host_bytes'],row['payload_bytes'],bindings.get(row['handle'],0 if diagnostic.get('resource_tracking') else 'Not tracked'),row['retiring']] for row in resources], 'resources')
    hitch_table = table(['Frame','Mode','Elapsed ms','Native attribution'],
                        [[row['frame'],row['mode'],row['elapsed_ms'],row['raw']] for row in data['largest_hitches']], 'hitches')
    summary = html.escape(diagnostic.get('scene_signature','No diagnostic scene signature in this recording.'))
    memory = '<br>'.join(html.escape(line) for line in diagnostic.get('resource_summary',[])) or 'Diagnostic inventory was not recorded. Missing values are unknown.'
    if diagnostic.get('resource_inventory_supported') is False:
        memory = 'Resource inventory unsupported by this backend; counts and sizes are unknown.'
    process = diagnostic.get('process_memory', {})
    if process:
        memory += '<br>Process memory: ' + (f"{process['used_bytes']:,} / {process['limit_bytes']:,} bytes" if process.get('known') else 'Unknown (not zero).')
    transactions = '<br>'.join(html.escape(line) for line in data['model_transactions']) or 'No model transaction markers.'
    status = 'Complete diagnostic report' if diagnostic['report_received'] else 'Native log without a complete diagnostic inventory'
    return '''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Gameplay snapshot explorer</title><style>
:root{color-scheme:dark}*{box-sizing:border-box}body{margin:0;background:#111820;color:#e5edf5;font:15px/1.5 system-ui,sans-serif}main{max-width:1500px;margin:auto;padding:28px}h1{font-size:29px;margin:0 0 8px}h2{font-size:20px;margin:0 0 10px}p{max-width:105ch;color:#b6c3d0}.card{background:#18232e;border:1px solid #2b3b4d;border-radius:10px;padding:20px;margin:18px 0}.tag{display:inline-block;padding:4px 9px;border:1px solid #48637f;border-radius:5px;color:#a8d5ff}code{overflow-wrap:anywhere}input{background:#0f1822;color:#edf5ff;border:1px solid #617b94;padding:10px;border-radius:5px;width:min(100%,420px)}.scroll{overflow:auto}table{border-collapse:collapse;width:100%;font-variant-numeric:tabular-nums}th,td{border-bottom:1px solid #304152;padding:9px 12px;text-align:left;vertical-align:top;white-space:nowrap}td:last-child{white-space:normal;min-width:110px}th{position:sticky;top:0;background:#203040}button{font:inherit;color:#dbeaff;background:none;border:0;cursor:pointer;text-align:left}button:focus-visible,input:focus-visible{outline:2px solid #7dbfff}svg{width:100%;max-height:360px}small{color:#9aafc1}a{color:#96cbff}
</style><main><h1>Gameplay snapshot explorer</h1><span class="tag">'''+html.escape(status)+'''</span>
<p>Recorded console evidence, inspectable offline. This viewer does not replay the frame or translate PC timing into Switch timing.</p>
<p><strong>Input:</strong> '''+html.escape(source_name)+'''<br><strong>SHA256:</strong> <code>'''+data['source_sha256']+'''</code></p>
<section class="card"><h2>Native timing windows</h2>'''+chart(data['performance_windows'])+'''<p>GPU percentages in the overlay express frame-budget use. CPU thread elapsed includes waits; neither is a direct electrical power measurement. A menu can retain postprocessing and 3D passes.</p></section>
<section class="card"><h2>Captured scene</h2><code>'''+summary+'''</code><p>'''+memory+'''</p><p>Surfaces can alias textures. Payload is not driver residency; pool reservation can include reusable capacity. The runtime lists at most its largest 64 objects.</p></section>
<label for="filter">Filter group or resource rows</label><br><input id="filter" type="search" placeholder="Texture, world, handle…">
<section class="card"><h2>CPU groups</h2><p>Inclusive scope totals overlap. Zero recorded calls means no duration sample, not proof of zero CPU work.</p>'''+cpu_table+'''</section>
<section class="card"><h2>Resource inventory</h2><p>Accepted bindings identify candidate inputs; a shader may not sample every bound stage. Tracking adds overhead and starts Off.</p>'''+resource_table+'''</section>
<section class="card"><h2>Largest frame hitches</h2><p>'''+str(data['hitch_count'])+''' hitch markers retained; largest 50 below. Native function addresses retain their original evidence.</p>'''+hitch_table+'''</section>
<section class="card"><h2>Model transactions</h2><p>'''+transactions+'''</p></section>
<small>Same binary, camera, settings, clocks and profiling mode are required for comparison. Removal deltas interact and are not additive. Full command/resource frame replay and calibrated performance prediction are separate work.</small>
</main><script>
document.querySelectorAll('th button').forEach((button)=>button.addEventListener('click',()=>{const table=button.closest('table'),index=button.closest('th').cellIndex,body=table.tBodies[0],rows=[...body.rows],direction=button.dataset.direction==='up'?-1:1;button.dataset.direction=direction===1?'up':'down';rows.sort((a,b)=>{const x=a.cells[index]?.textContent??'',y=b.cells[index]?.textContent??'';return direction*(x!==''&&y!==''&&Number.isFinite(Number(x))&&Number.isFinite(Number(y))?Number(x)-Number(y):x.localeCompare(y));});rows.forEach(row=>body.append(row));}));
document.getElementById('filter').addEventListener('input',(event)=>{const query=event.target.value.toLowerCase();for(const id of ['cpu','resources'])document.querySelectorAll('#'+id+' tbody tr').forEach(row=>row.hidden=!row.textContent.toLowerCase().includes(query));});
</script></html>'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log',type=Path)
    parser.add_argument('--output',type=Path,required=True)
    args = parser.parse_args()
    if args.output.exists() or args.output.with_suffix('.json').exists():
        parser.error('Retire the previous generated report before replacing it')
    raw = args.log.read_bytes()
    data = analyse(raw)
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_text(render(data,args.log.name),encoding='utf-8')
    args.output.with_suffix('.json').write_text(json.dumps(data,indent=2)+'\n',encoding='utf-8')
    print('Offline native evidence explorer:',args.output.resolve())


if __name__=='__main__':
    main()
