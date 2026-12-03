from pathlib import Path
import numpy as np,subprocess,re,wave
P=Path(__file__).resolve().parent
def run(ms,fb,air,clk,mode,dur):
 r=subprocess.run([P/'delay',*map(str,(ms,fb,air,clk,mode,dur))],capture_output=True,check=True)
 a=np.frombuffer(r.stdout,dtype='<f4');assert np.all(np.isfinite(a));ms,hz=map(float,re.findall(r'[0-9.]+',r.stderr.decode()));return a,ms,hz
def rms(x):return np.sqrt(np.mean(x*x))
def line(a,hz):
 return abs(2*np.mean(a*np.exp(-2j*np.pi*hz*np.arange(len(a))/22050)))
parts=[]
for wanted in (155,300,450,575,600):
 a,ms,hz=run(wanted,0,0,0,1,2)
 delay=np.argmax(abs(a))*1000/22050
 assert abs(delay-ms)<1.9,(ms,delay)
 a,_,_=run(wanted,0,74,36,0,3);q=a[-22050:]
 sp=np.abs(np.fft.rfft(q*np.hanning(len(q))));peak=np.argmax(sp)
 if ms>320:assert abs(peak-hz)<2.5
 if ms<300:assert np.max(abs(a))==0
 tone,_,_=run(wanted,0,0,0,3,2);z=tone[round((ms/1000+.1)*22050):round((ms/1000+.9)*22050)]
 ratio=20*np.log10(line(z,3200)/line(z,300))
 print('delay',ms,'measured',round(delay,2),'clock',round(hz),'measured line',peak,'floor RMS',round(rms(q),5),'3.2 kHz vs 300 Hz dB',round(ratio,2))
 if wanted==155:r_short=ratio
 if wanted==600:assert ratio<r_short-12
for fb in (65,88,100):
 a,ms,_=run(450,fb,0,0,2,18)
 end=rms(a[-22050:]);first=rms(a[22050:44100]);print('feedback',fb,'1–2s',round(first,6),'17–18s',round(end,6),'max',max(abs(a)))
 if fb==65:assert end<.002*first
 if fb==100:assert end>first and max(abs(a))<1.01
# Same two organ chords and snare through the firmware's complete stereo path.
parts=[]
for knob,fb,duration in [(44,65,5),(78,73,6),(100,78,7),(97,96,12)]:
 r=subprocess.run([P/'demo',*map(str,(knob,fb,duration))],capture_output=True,check=True)
 st=np.frombuffer(r.stdout,dtype='<i2').reshape(-1,2).astype(float);assert len(st)==44100*duration
 st[-8820:]*=np.linspace(1,0,8820)[:,None];parts.extend([st,np.zeros((17640,2))])
 print('Demo',r.stderr.decode().strip())
with wave.open(str(P.parent/'dist/DOD_680_Reticon_03_Ascolto.wav'),'wb') as w:
 w.setparams((2,2,44100,0,'NONE',''));w.writeframes(np.int16(np.concatenate(parts)).tobytes())
