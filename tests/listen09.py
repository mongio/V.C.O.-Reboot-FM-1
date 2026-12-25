import numpy as np,subprocess,wave
tracks=[]
for i in range(6):
 x=np.frombuffer(subprocess.check_output(['./tests/listen09',str(i)]),dtype='<i4').reshape(-1,2)/8388608.
 assert x.shape==(176400,2)
 print(i,round(abs(x).max(),4),round(np.sqrt(np.mean(x*x)),5))
 x[:180]*=np.linspace(0,1,180)[:,None]; x[-1900:]*=np.linspace(1,0,1900)[:,None]
 tracks.append(x)
x=np.concatenate(tracks)
with wave.open('SuperPartner-09.wav','wb') as w:
 w.setparams((2,2,44100,0,'NONE',''))
 w.writeframes((x*28700/abs(x).max()).astype('<i2').tobytes())
