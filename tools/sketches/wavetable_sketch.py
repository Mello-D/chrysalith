# Illustration only (not firmware): a wavetable oscillator sketch in numpy. Our own table: 64 frames of 2048 samples built additively from
# key spectra (sine, triangle, saw, a vowel-like pair of humps, hollow odd-only, a comb, a bright hump, a thin pulse), linear between frames.
import numpy as np, wave
SR=44100; OS=4; fs=SR*OS; NF=64; L=2048
def amps(p,K=160):
    k=np.arange(1,K+1,dtype=float)
    keys=[(0.00,(k==1)*1.0),
          (0.14,np.where(k%2==1,1/k**2,0)),
          (0.28,1/k),
          (0.42,(1/k)*(1+5*np.exp(-((k-5)/1.2)**2)+4*np.exp(-((k-9)/1.4)**2))),
          (0.56,np.where(k%2==1,1/k,0.0)),
          (0.70,np.where(k%3==1,1/k**0.7,0.04/k)),
          (0.84,(1/k)*(0.6+7*np.exp(-((k-14)/3.0)**2))),
          (1.00,1/k**0.45)]
    for (a,A),(b,B) in zip(keys,keys[1:]):
        if a<=p<=b:
            t=(p-a)/(b-a); r=(1-t)*A+t*B; return r/np.sqrt((r**2).sum())
    return keys[-1][1]
def table():
    ph=np.arange(L)/L*2*np.pi; T=np.zeros((NF,L)); k=np.arange(1,161)
    for f in range(NF):
        a=amps(f/(NF-1)); T[f]=(a[:,None]*np.sin(np.outer(k,ph))).sum(0)
    return T/np.sqrt((T**2).mean(1,keepdims=True))
T=table()
def read(T,pos,ph):                       # pos 0..1 (array), ph 0..1 (array): bilinear
    fp=np.clip(pos,0,1)*(NF-1); f0=np.floor(fp).astype(int); f1=np.minimum(f0+1,NF-1); ff=fp-f0
    x=(ph%1.0)*L; i0=np.floor(x).astype(int)%L; i1=(i0+1)%L; fx=x-np.floor(x)
    a=T[f0,i0]*(1-fx)+T[f0,i1]*fx; b=T[f1,i0]*(1-fx)+T[f1,i1]*fx
    return a*(1-ff)+b*ff
def dec(x):
    X=np.fft.rfft(x); n=len(x); X[int(n*0.5/OS):]=0; return np.fft.irfft(X,n)[::OS]
def env(n,a=0.02,r=0.3):
    t=np.arange(n)/SR; return np.minimum(1,t/a)*np.minimum(1,np.maximum(0,(n/SR-t)/r))
def render(f0,dur,pos_fn,mode=None,mp=None):
    n=int(dur*fs); t=np.arange(n)/fs; ph=(f0*t)%1.0; pos=pos_fn(t/dur)
    if mode is None: y=read(T,pos,ph)
    elif mode=="bend":                    # the read phase bent: strong at the start of the cycle
        a=mp(t/dur); p2=np.where(a>=0,ph**(1+3*a),1-(1-ph)**(1-3*a)); y=read(T,pos,p2)
    elif mode=="mirror":                  # blend towards the wave read forwards then backwards
        a=mp(t/dur); tri=1-np.abs(2*ph-1); y=read(T,pos,ph*(1-a)+tri*a)
    elif mode=="sync":                    # slave at ratio r, reset every master cycle
        r=mp(t/dur); y=read(T,pos,(ph*r)%1.0)
    elif mode=="wrap":                    # ratio r, windowed by the master cycle's fade
        r=mp(t/dur); w=0.5-0.5*np.cos(2*np.pi*ph); y=read(T,pos,(ph*r)%1.0)*w
    y=dec(y)[:int(dur*SR)]; y=y-y.mean(); return y*env(len(y))
def save(name,segs,rms=0.1):
    out=[]
    for s in segs: s=s*(rms/np.sqrt((s**2).mean())); out+=[np.tanh(s),np.zeros(int(.9*SR))]
    y=np.concatenate(out[:-1]); w=wave.open(name,'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((y*32767).astype('<i2').tobytes()); w.close()
