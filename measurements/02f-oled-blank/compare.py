import csv
from pathlib import Path
from statistics import mean, median

runs = ['02b-breadboard-silence','02c-no-lcd','02d-oled-no-updates','02e-no-i2c','02f-oled-blank']
def read(run, name):
    with (Path('..') / run / name).open() as src:
        return list(csv.DictReader(src))

with open('comparison.csv','w') as out:
    w = csv.writer(out,lineterminator='\n')
    w.writerow(['metric', *[r[:3]+'_dbfs' for r in runs], '02f_minus_02d_db','02f_minus_02e_db','02f_minus_02c_db'])
    for key in ['median','quietest','50hz','100hz','130hz','260hz','390hz','520hz']:
        a,b,c,d,e = [mean(float(row[key+'_dbfs']) for row in read(run,'channels.csv') if 'ics43434' in row['channel']) for run in runs]
        w.writerow([key,*[round(v,3) for v in (a,b,c,d,e,e-c,e-d,e-b)]])
for run in runs:
    spec={int(r['Hz']):mean(float(v) for k,v in r.items() if 'ics43434' in k) for r in read(run,'spectrum.csv')}
    print(run,sorted((round(v,1),f) for f,v in spec.items() if f>=20)[-8:])
    for f in [130,260,390,520]:
        print(f,round(spec[f],1),round(median(spec[i] for i in range(f-10,f+11) if abs(i-f)>2),1))

svg = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 900 838" font-family="sans-serif" font-size="14" fill="#19354a"><rect width="900" height="680" fill="white"/>']
def label(x,y,s,size=14):
    svg.append(f'<text x="{x}" y="{y}" font-size="{size}">{s}</text>')
label(24,30,'ICS-43434 · OLED connection tests',23)
label(24,54,'Median level per 1 Hz bin (dBFS) · left and right averaged in dB')
for j,(run,title) in enumerate(zip(runs,['Baseline','OLED disconnected','OLED connected, firmware updates disabled','SDA and SCL disconnected (assumed)','OLED blank (wiring assumed connected)'])):
    top = 96+j*148
    label(24,top-11,run[:3]+'   '+title,16)
    for level in [-70,-95,-120]:
        y=top+(-70-level)*2
        label(23,y+5,level)
        svg.append(f'<path d="M70 {y}H882" stroke="#d4dce4"/>')
    for f in [50,130,260,390,520]:
        x=70+(f-20)*1.4
        svg.append(f'<path d="M{x} {top}v100" stroke="#a2b4bd" stroke-dasharray="3 3"/>')
        label(x-20,top+117,f'{f} Hz')
    pts=[]
    for r in read(run,'spectrum.csv'):
        f=int(r['Hz'])
        if 20<=f<=600:
            v=mean(float(v) for k,v in r.items() if 'ics43434' in k)
            pts.append(f'{70+(f-20)*1.4:.1f},{top+(-70-max(v,-120))*2:.1f}')
    color=['#ad4717','#00766c'][int(j in (1,3,4))]
    svg.append(f'<polyline fill="none" stroke="{color}" stroke-width="1.4" points="{" ".join(pts)}"/>')
label(24,824,'Plot truncated at −120 dBFS. The table integrates three bins per frequency.')
Path('spectra.svg').write_text('\n'.join(svg+['</svg>']))
