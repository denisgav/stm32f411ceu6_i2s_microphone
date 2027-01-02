"""Generate the comparison from the two silence reports. Run in 02c-no-lcd."""
import csv
from pathlib import Path
from statistics import mean

runs = [Path('../02b-breadboard-silence'), Path('.')]
def rows(folder, filename):
    with (folder / filename).open() as source:
        return list(csv.DictReader(source))

inputs = {'ICS-43434':'ics43434', 'INMP441':'inmp441', 'SPH0645':'sph0645'}
with open('comparison.csv','w') as output:
    w = csv.writer(output,lineterminator='\n')
    w.writerow(['input','metric','02b_dbfs','02c_dbfs','change_db'])
    for name, key in inputs.items():
        for field in ['median_dbfs','quietest_dbfs','50hz_dbfs','130hz_dbfs','260hz_dbfs','390hz_dbfs','520hz_dbfs']:
            a,b = [mean(float(r[field]) for r in rows(p,'channels.csv') if key in r['channel']) for p in runs]
            w.writerow([name,field,round(a,3),round(b,3),round(b-a,3)])

svg = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 960 720" font-family="sans-serif" font-size="14" fill="#19354a"><rect width="960" height="720" fill="white"/>']
def label(x,y,value,size=14,color='#19354a'):
    svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}">{value}</text>')
colors = ['#bc4813','#006e85']
label(28,34,'Silence spectra · 20–600 Hz',24)
label(28,59,'Median power per 1 Hz bin (dBFS)  ·  Active channels averaged in dB')
label(641,34,'02b  Previous',16,colors[0])
label(789,34,'02c  No display',16,colors[1])
spectra = [rows(p,'spectrum.csv') for p in runs]
for i,(name,key) in enumerate(inputs.items()):
    top = 100 + i*202
    label(28,top-12,name,17)
    for level in range(-70,-131,-20):
        y = top+(-70-level)*2.45
        label(26,y+5,level)
        svg.append(f'<path d="M70 {y}H940" stroke="#d4dee3"/>')
    for hz in [50,130,260,390,520]:
        x = 40+1.5*hz
        svg.append(f'<path d="M{x} {top}v147" stroke="#97aebb" stroke-dasharray="4 3"/>')
        label(x-14,top+166,f'{hz} Hz')
    for data,color in zip(spectra,colors):
        points = []
        for row in data:
            f = int(row['Hz'])
            if 20 <= f <= 600:
                v = mean(float(val) for k,val in row.items() if key in k)
                points.append(f'{40+1.5*f},{top+(-70-max(-130,v))*2.45:.1f}')
        svg.append(f'<polyline points="{" ".join(points)}" fill="none" stroke="{color}" stroke-width="1.45"/>')
label(28,704,'The report sums three bins per tone. This plot shows individual bins down to −130 dBFS.')
Path('spectra.svg').write_text('\n'.join(svg+['</svg>']))
