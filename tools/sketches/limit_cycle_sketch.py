# Illustration only (not firmware): a Van der Pol limit-cycle oscillator tuned to a pitch, mu = how far from a sine (0.05 sine .. 8 sharp relaxation saw-ish),
# optional forcing at a second frequency (quasi-periodic, edge of chaos). RK4 at 4x oversampling, decimated by an FFT brick wall.
import numpy as np, math, wave
SR=44100; OS=4; DT=1.0/(SR*OS)
def period(mu):                       # the natural period of x'' - mu (1-x^2) x' + x = 0 (w = 1), measured
    x,v=2.0,0.0; h=0.002; t=0.0; cr=[]; 
    for i in range(int(60/h)):
        def f(x,v): return v, mu*(1-x*x)*v-x
        k1=f(x,v); k2=f(x+h/2*k1[0],v+h/2*k1[1]); k3=f(x+h/2*k2[0],v+h/2*k2[1]); k4=f(x+h*k3[0],v+h*k3[1])
        xn=x+h/6*(k1[0]+2*k2[0]+2*k3[0]+k4[0]); vn=v+h/6*(k1[1]+2*k2[1]+2*k3[1]+k4[1])
        if x<0<=xn and t>10: cr.append(t+h*(-x)/(xn-x))
        x,v=xn,vn; t+=h
    return (cr[-1]-cr[0])/(len(cr)-1)
MUS=np.array([0.05,0.5,1,2,3,4,6,8]); TS=np.array([period(m) for m in MUS])
def T(mu): return np.interp(mu,MUS,TS)
def run(f0,dur,mu_fn,B_fn=None,ratio=1.37):
    n=int(dur*SR*OS); x,v=0.3,0.0; out=np.zeros(n); tt=0.0
    for i in range(n):
        u=i/n; mu=mu_fn(u); w=2*math.pi/T(mu)*(2*math.pi*f0)/1.0   # scale: unit time -> seconds with the pitch kept
        wn=2*math.pi*f0*T(mu)/(2*math.pi)                          # (rate so that the cycle lasts 1/f0 seconds)
        s=wn*DT; B=B_fn(u) if B_fn else 0.0
        def f(x,v,ph): return v*s, (mu*(1-x*x)*v-x+B*math.cos(ph))*s
        ph=2*math.pi*ratio*f0*tt
        k1=f(x,v,ph); k2=f(x+k1[0]/2,v+k1[1]/2,ph+math.pi*ratio*f0*DT); k3=f(x+k2[0]/2,v+k2[1]/2,ph+math.pi*ratio*f0*DT); k4=f(x+k3[0],v+k3[1],ph+2*math.pi*ratio*f0*DT)
        x+=(k1[0]+2*k2[0]+2*k3[0]+k4[0])/6; v+=(k1[1]+2*k2[1]+2*k3[1]+k4[1])/6; tt+=DT
        out[i]=x
    X=np.fft.rfft(out); X[int(n*0.5/OS):]=0; y=np.fft.irfft(X,n)[::OS]; y-=y.mean()
    t=np.arange(len(y))/SR; e=np.minimum(1,t/0.02)*np.minimum(1,np.maximum(0,(dur-t)/0.3)); return y*e
def save(name,segs,rms=0.1):
    out=[]
    for s in segs: s=s*(rms/np.sqrt((s**2).mean())); out+=[np.tanh(s),np.zeros(int(.9*SR))]
    y=np.concatenate(out[:-1]); w=wave.open(name,'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((y*32767).astype('<i2').tobytes()); w.close()
def periodicity(y,f0):                   # the normalised autocorrelation peak at one period, mid-file
    p=int(round(SR/f0)); s=y[len(y)//3:len(y)//3+8192]; s=s-s.mean(); a=np.correlate(s[:4096],s[p-3:p+4+4096-1][:4096+6][:4096],'valid') if False else None
    best=0
    for d in range(p-4,p+5):
        a=s[:4096]; b=s[d:d+4096]; best=max(best,float((a*b).sum()/np.sqrt((a*a).sum()*(b*b).sum())))
    return round(best,3)
