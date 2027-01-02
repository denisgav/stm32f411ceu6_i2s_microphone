import sys, csv, wave, array
from statistics import median,mean
sys.path.insert(0,'../02b-breadboard-silence')
from analyze import N, spectrum, db

phases={'Blank':(8,18),'Static':(20,47),'Refresh':(50,77),'Off':(80,108)}
fields=['20-20000','50','130','260','390','520','1000-20000']
series=[]
with wave.open('final_experiment.wav') as w, open('timeline.csv','w') as out:
    assert (w.getframerate(),w.getsampwidth(),w.getnchannels())==(N,4,2)
    writer=csv.writer(out,lineterminator='\n')
    writer.writerow(['second','channel',*fields])
    for i in range(w.getnframes()//N):
        v=array.array('i',w.readframes(N))
        if sys.byteorder!='little':v.byteswap()
        pair=[]
        for k in range(2):
            p=spectrum(v[k::2])
            levels=[db(sum(p[20:]))]+[db(sum(p[f-1:f+2])) for f in [50,130,260,390,520]]+[db(sum(p[1000:]))]
            pair.append(levels)
            writer.writerow([i,'LR'[k],*levels])
        series.append(pair)
with open('phases.csv','w') as out:
    writer=csv.writer(out,lineterminator='\n')
    writer.writerow(['phase','start','end_exclusive','channel',*fields])
    for phase,(a,b) in phases.items():
        stereo=[]
        for k in range(2):
            vals=[round(median(col),3) for col in zip(*(pair[k] for pair in series[a:b]))]
            writer.writerow([phase,a,b,'LR'[k],*vals])
            stereo.append(vals)
        writer.writerow([phase,a,b,'mean_dB',*[round(mean(col),3) for col in zip(*stereo)]])

svg=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 960 420" font-family="sans-serif" font-size="14" fill="#18354a"><rect width="960" height="420" fill="white"/>']
def label(x,y,s,size=14,color='#18354a'):
    svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}">{s}</text>')
label(24,32,'ICS-43434 · OLED interference over time',23)
label(24,57,'Stereo mean in dBFS · one-second windows · phases inferred from the recorded transitions')
for a,b,title,color in [(0,7,'Start','#efefef'),(7,18.5,'Blank','#e7f4f2'),(18.5,48.2,'Static image','#fff1de'),(48.2,78.2,'4 Hz refresh','#fce4c6'),(78.2,122,'Display off','#e7f4f2')]:
    svg.append(f'<rect x="{70+a*7}" y="75" width="{(b-a)*7}" height="252" fill="{color}"/>')
    label(75+a*7,95,title)
for v in range(-120,-69,10):
    y=327-(120+v)*4.2
    label(25,y+4,v)
    svg.append(f'<path d="M70 {y}H924" stroke="#c5d2d5"/>')
for t in range(0,121,10):
    label(62+t*7,350,t)
for j,(idx,color) in enumerate([(2,'#00648f'),(5,'#be4219')]):
    pts=' '.join(f'{73.5+i*7},{327-(120+max(-120,mean(c[idx] for c in pair)))*4.2:.1f}' for i,pair in enumerate(series))
    svg.append(f'<polyline points="{pts}" fill="none" stroke="{color}" stroke-width="2.2"/>')
    label(70+j*120,385,fields[idx]+' Hz',17,color)
label(746,385,'Recording time (s)')
open('timeline.svg','w').write('\n'.join(svg+['</svg>']))
