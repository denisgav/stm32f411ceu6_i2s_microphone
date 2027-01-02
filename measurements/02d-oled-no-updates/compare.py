"""Compare three runs after generating channels.csv with the 02b analyzer."""
import csv
from pathlib import Path
from statistics import mean

runs = ['../02b-breadboard-silence', '../02c-no-lcd', '.']
data = []
for folder in runs:
    with open(Path(folder)/'channels.csv') as source:
        data.append(list(csv.DictReader(source)))

svg = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 900 650" font-family="sans-serif" fill="#132c40"><rect width="900" height="650" fill="white"/>']
def label(x,y,s,size=14,color='#132c40'):
    svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}">{s}</text>')

label(24,32,'OLED test · narrow-band levels in dBFS',23)
colors = ['#6843aa','#00756c','#be480c']
for x,c,s in zip([25,255,505], colors, ['02b  Baseline','02c  Disconnected','02d  Connected, updates disabled']):
    label(x,62,s,16,c)
for db in range(-120,-69,10):
    x = 230+(120+db)*12
    label(x-14,91,db)
    svg.append(f'<path d="M{x} 100V603" stroke="#d4dce4"/>')

with open('comparison.csv','w') as out:
    w = csv.writer(out,lineterminator='\n')
    w.writerow(['input','metric','02b_dbfs','02c_dbfs','02d_dbfs','02d_minus_02c_db','02d_minus_02b_db'])
    for i,name in enumerate(['ICS-43434','INMP441','SPH0645']):
        key = name.lower().replace('-','')
        label(18,182+i*170,name,16)
        for j,metric in enumerate(['130hz','260hz','390hz','520hz','50hz','100hz','median','quietest']):
            values = [mean(float(row[metric+'_dbfs']) for row in rows if key in row['channel']) for rows in data]
            a,b,c = values
            w.writerow([name,metric,*[round(v,3) for v in (a,b,c,c-b,c-a)]])
            if j>=4:
                continue
            y = 117+i*170+j*41
            label(137,y+5,metric[:-2]+' Hz')
            for k,v in enumerate(values):
                x = 230+(120+v)*12
                svg.append(f'<circle cx="{x:.1f}" cy="{y+9*(k-1)}" r="4" fill="{colors[k]}"/>')
label(22,632,'Further right means louder. Each point includes ±1 Hz around the indicated frequency.')
Path('tones.svg').write_text('\n'.join(svg+['</svg>']))
