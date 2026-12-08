# Illustration only (not firmware): sympathetic strings. A plucked-saw melody drives a bank of resonant strings tuned to a chord (each string = its
# first six partials as 2-pole resonators, longer decay for the low ones); the strings ring on and answer the notes that sit near their pitches.
import numpy as np, wave
SR=44100
def pluck_melody(notes,step,dur):
    n=int(step*len(notes)*SR)+SR; y=np.zeros(n)
    for i,f in enumerate(notes):
        a=int(i*step*SR); m=int(dur*SR); t=np.arange(m)/SR
        ph=(f*t)%1.0; saw=2*ph-1
        lp=0.5+0.5*np.exp(-t*9)                       # a brightness that decays: a pluck
        y1=np.zeros(m); s=0.0
        for j in range(m):                            # one-pole low-pass, cutoff following lp
            c=0.06+0.9*lp[j]**2; s+=c*(saw[j]-s); y1[j]=s
        y[a:a+m]+=y1*np.exp(-t*6.0)
    return y
def bank(x,freqs,nh=6,t60=4.0,gain=0.5):
    fr=[];dec=[];g=[]
    for f in freqs:
        for k in range(1,nh+1):
            if f*k<SR*0.45: fr.append(f*k); dec.append(t60/k**0.6); g.append(1.0/k)
    fr=np.array(fr);dec=np.array(dec);g=np.array(g)
    r=np.exp(-6.9078/(dec*SR)); th=2*np.pi*fr/SR; a1=2*r*np.cos(th); a2=-r*r; b=(1-r)*g*3
    y1=np.zeros(len(fr)); y2=np.zeros(len(fr)); out=np.zeros(len(x))
    for n in range(len(x)):
        yn=b*x[n]+a1*y1+a2*y2; y2=y1; y1=yn; out[n]=yn.sum()
    return out*gain
def norm(y,rms=0.1): return np.tanh(y*(rms/np.sqrt((y**2).mean())))
def save(name,segs):
    out=[]
    for s in segs: out+=[s,np.zeros(int(.9*SR))]
    y=np.concatenate(out[:-1]); w=wave.open(name,'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((y*32767).astype('<i2').tobytes()); w.close()
