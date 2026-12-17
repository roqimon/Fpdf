from pathlib import Path
import subprocess,json,math,platform,hashlib
build=Path('build').resolve();out={}
for label,args in [('startup',[]),('text100',['../tests/fixtures/text-100.pdf']),('scan100',['../tests/fixtures/scan-100.pdf'])]:
    runs=[]
    for i in range(20):
        p=subprocess.run([str(build/'FpdfBenchmark.exe'),*args],cwd=build,capture_output=True,text=True,timeout=30,check=True)
        run=json.loads(p.stdout);assert run['ok'];runs.append(run)
    ordered=sorted(r['milliseconds'] for r in runs)
    out[label]={'runs':runs,'p95_ms':ordered[math.ceil(len(ordered)*.95)-1],'median_ms':(ordered[9]+ordered[10])/2}
out['notes']='Cold process; OS file cache not flushed. Synthetic fixtures. Hidden shell control creation; not a visual first-frame or usability benchmark.'
out['platform']=platform.platform()
out['pdfium_sha256']=hashlib.sha256(Path('pdfium.dll').read_bytes()).hexdigest()
Path('design/benchmark-results.json').write_text(json.dumps(out,indent=2))
print(json.dumps({label:{k:v for k,v in out[label].items() if k!='runs'} for label in ['startup','text100','scan100']},indent=2))
