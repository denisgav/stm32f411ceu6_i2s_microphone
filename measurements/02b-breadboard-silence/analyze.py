"""Run with Python 3 and libfftw3.so.3 in a folder containing silence_*.wav."""
import array
import csv
import ctypes as ct
import math
from pathlib import Path
from statistics import median
import sys
import wave

N = 48000
fft = ct.CDLL('libfftw3.so.3')
fft.fftw_plan_dft_r2c_1d.restype = ct.c_void_p
x = (ct.c_double * N)()
y = (ct.c_double * (N + 2))()
plan = ct.c_void_p(fft.fftw_plan_dft_r2c_1d(N, x, y, 64))
window = [(1 - math.cos(2 * math.pi * i / N)) / 2**31 for i in range(N)]
bands = [50, 100, 130, 260, 390, 520]

def db(power):
    return round(10 * math.log10(max(power, 1e-30)), 2)

def spectrum(block):
    for i, v in enumerate(block):
        x[i] = v * window[i]
    fft.fftw_execute(plan)
    return [(y[2*k]**2 + y[2*k+1]**2) * 2 / (1.5*N*N) for k in range(20001)]

def analyze(path, summary, spectra):
    with wave.open(str(path)) as w:
        assert (w.getframerate(), w.getnchannels(), w.getsampwidth()) == (N, 2, 4)
        raw = array.array('i', w.readframes(w.getnframes()))
    if sys.byteorder != 'little':
        raw.byteswap()
    for index, side in enumerate('LR'):
        samples = raw[index::2]
        name = path.stem[8:] + '_' + side
        if not any(samples):
            print(name, 'silent')
            continue
        frames = [spectrum(samples[i:i+N]) for i in range(0, len(samples)-N+1, N)]
        levels = [sum(p[20:]) for p in frames]
        residual = [sum(p[20:]) - sum(sum(p[f-1:f+2]) for f in bands) for p in frames]
        means = [sum(samples[i:i+4800])/4800/65536 for i in range(0,len(samples)-4799,4800)]
        lines = [db(median(sum(p[f-1:f+2]) for p in frames)) for f in bands]
        row = [name, len(frames), db(median(levels)), db(min(levels)),
               db(median(sum(p[2:20]) for p in frames)),
               round(sum(samples)/len(samples)/65536,2), round(min(means),2),
               round(max(means),2), db(median(residual)), *lines]
        print(*row)
        summary.writerow(row)
        spectra[name] = [db(median(col)) for col in zip(*(p[:1001] for p in frames))][:1001]

if __name__ == '__main__':
    spectra = {}
    with open('channels.csv','w',newline='') as out:
        summary = csv.writer(out,lineterminator='\n')
        summary.writerow(['channel','seconds','median_dbfs','quietest_dbfs','2_19hz_dbfs',
                          'dc_int16','min_100ms_int16','max_100ms_int16','residual_dbfs',
                          *[f'{f}hz_dbfs' for f in bands]])
        for path in sorted(Path('.').glob('silence_*.wav')):
            analyze(path, summary, spectra)
    with open('spectrum.csv','w',newline='') as out:
        writer = csv.writer(out,lineterminator='\n')
        writer.writerow(['Hz',*spectra])
        for k in range(2,1001):
            writer.writerow([k,*[s[k] for s in spectra.values()]])
