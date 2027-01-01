"""Offline prototype of the Perkkari recipes. Needs numpy and scipy.

It renders each sound once and prints pitch peak, centroid, decay and time to peak.
The numbers in PLAN.md ("Instrument recipes") come from this script.

    python3 tools/prototype/recipes.py            print the measurements
    python3 tools/prototype/recipes.py --wav out  also write one WAV per sound

Nobody has tuned these sounds by ear. Use them as starting values only.
"""
import numpy as np
from scipy.special import jv, jn_zeros
from scipy.signal import butter,sosfilt,lfilter,hilbert
SR=48000; rng=np.random.default_rng(7)
MODES=[(0,1,1.0),(1,1,1.593),(2,1,2.136),(0,2,2.295),(3,1,2.653),(1,2,2.917),(4,1,3.155),(2,2,3.5),(0,3,3.598),(5,1,3.652),(3,2,4.06),(1,3,4.23)]
def contact(ms):
    n=max(2,int(SR*ms/1000)); return np.hanning(n+2)[1:-1]/ (n/2)
def modal(fs,t60s,gs,dur,tc):
    t=np.arange(int(SR*dur))/SR; y=np.zeros_like(t)
    for f,T,g in zip(fs,t60s,gs):
        if f<SR*.45: y+=g*np.sin(2*np.pi*f*t)*np.exp(-6.91*t/T)
    return np.convolve(y,contact(tc))[:len(t)]
def t60f(f,T0,f0,T1k5): # loss = s0+s1 f^2 through (f0,T0),(5 f0,T1k5)
    a0,a1=1/T0,1/T1k5; s1=(a1-a0)/((5*f0)**2-f0**2); s0=a0-s1*f0**2
    return 1/(s0+s1*np.asarray(f)**2)
def nburst(lo,hi,ms,dur):
    n=int(SR*dur); e=np.exp(-6.91*np.arange(n)/SR/(ms/1000)); w=rng.standard_normal(n)*e
    return sosfilt(butter(2,[lo,hi],'band',fs=SR,output='sos'),w)
def drum(f0,r,T0,Thi,tc,dur=.9,g01=1,noise=0,nb=(1500,6000,12),air=None,norm_pow=.5):
    fs=[];gs=[]
    for m,n,ra in MODES:
        z=jn_zeros(m,n)[-1]; g=jv(m,z*r)/abs(jv(m+1,z)); g=abs(g)/(ra**norm_pow)
        if (m,n)==(0,1): g*=g01
        fs.append(f0*ra); gs.append(g)
    y=modal(fs,t60f(fs,T0,f0,Thi),gs,dur,tc)
    if air: y=y+modal([air[0]],[air[1]],[air[2]],dur,tc)
    if noise:
        b=nburst(*nb,dur); y=y+noise*b/np.max(abs(b))*np.max(abs(y))
    return y
def particles(dur,env,N,res,sd_ms,Ngrain=None,njing=0):
    n=int(SR*dur); t=np.arange(n)/SR; e=env(t); rate=N/1024*44100 # collisions/s as STK
    hits=rng.random(n)<rate/SR; lvl=np.zeros(n); d=np.exp(-1/(SR*sd_ms/1000)); s=0
    amp=np.where(hits,e*(0.4+0.6*rng.random(n)),0)
    if njing==0:
        snd=lfilter([1],[1,-d],amp); x=snd*(rng.random(n)*2-1); y=np.zeros(n)
        for f,rad,g in res:
            r=rad**(44100/SR); b=[1,0,-1]; a=[1,-2*r*np.cos(2*np.pi*f/SR),r*r]; y+=g*lfilter(b,a,x)*(1-r)
        return y
    y=np.zeros(n); idx=rng.integers(0,njing,n)
    for j in range(njing):
        xj=np.where(idx==j,amp,0)*(rng.random(n)*2-1); det=1+0.06*(rng.random()-.5)*2
        for f,T,g in res:
            r=np.exp(-6.91/(SR*T)); w=2*np.pi*f*det*(1+.01*rng.standard_normal())/SR
            y+=g*lfilter([1,0,-1],[1,-2*r*np.cos(w),r*r],xj)*(1-r)**.5
    return y
def stroke_env(peak,width,tail): # swing: rise over 'width' s, particles slam at 'peak', decay tail
    def f(t):
        up=np.where(t<peak,np.clip((t-(peak-width))/width,0,1)**2*.35,0); dn=np.where(t>=peak,np.exp(-6.91*(t-peak)/tail),0); return up+dn
    return f
def feats(y,pre=0):
    y=y/np.max(abs(y)); env=np.abs(hilbert(y)); k=int(SR*.002); env=np.convolve(env,np.ones(k)/k,'same'); p=np.argmax(env)
    seg=y[p:]; E=np.cumsum(seg[::-1]**2)[::-1]; E=10*np.log10(E/E[0]+1e-12)
    i1=np.argmax(E<-5); i2=np.argmax(E<-25); T=(i2-i1)/SR*3 if i2>i1 else float('nan')
    w=y*1.0; S=np.abs(np.fft.rfft(w,1<<17)); f=np.fft.rfftfreq(1<<17,1/SR); pk=f[np.argmax(S)]; c=(f*S**2).sum()/(S**2).sum()
    on=np.argmax(env>.1*env.max())
    return dict(peak=pk,centroid=c,t60=T*1000,rise=(p-on)/SR*1000)
K={}
# hand drums
K['conga open (conga)']=drum(262,.78,.42,.13,1.4,noise=.08,nb=(1500,6000,8))
K['conga open (tumba)']=drum(196,.78,.50,.15,1.6,noise=.08,nb=(1200,5000,8))
K['conga open (quinto)']=drum(330,.78,.36,.11,1.2,noise=.08,nb=(1800,6500,8))
K['conga slap']=drum(262,.92,.10,.11,.35,g01=.25,noise=.55,nb=(1500,6500,22),norm_pow=.0)
K['conga bass']=drum(262,.05,.10,.05,4.0,g01=.35,air=(78,.28,3.0))
K['conga muffled']=drum(262,.72,.10,.04,1.8,noise=.1,nb=(1000,4000,10))
K['conga heel/toe']=drum(262,.5,.05,.03,2.2,g01=.5,noise=.35,nb=(600,3000,14))
K['bongo high open']=drum(430,.8,.24,.08,.8,noise=.12,nb=(2500,9000,7))
K['bongo low open']=drum(315,.8,.30,.10,1.0,noise=.1,nb=(2000,8000,8))
K['bongo finger']=drum(430,.9,.07,.04,.7,g01=.4,noise=.3,nb=(2500,9000,9))
def shell(f,T,g,tc): return modal(f,T,g,.9,tc)
sh=([1180,1730,2640,3470,4420,5900],[.10,.09,.08,.07,.06,.05],[1,.8,.9,.6,.5,.35])
K['timbale high head']=drum(300,.8,.55,.18,.5,noise=.12,nb=(3000,10000,6))+.25*shell(*sh,.3)
K['timbale shell']=shell(*sh,.18)
rim=drum(300,.95,.40,.16,.3,g01=.6); sh2=shell([x for x in sh[0]],[.22]*6,sh[2],.2); K['timbale rimshot']=rim/np.max(abs(rim))+.9*sh2/np.max(abs(sh2))
plate=[185,272,408,560,735,990,1310,1750]
K['cajon bass']=modal([86]+plate[:4],[.26,.10,.08,.06,.05],[3,.9,.5,.3,.2],.9,3.5)
c=modal(plate,[.09,.08,.07,.06,.055,.05,.045,.04],[.5,.6,.8,.9,.9,.8,.7,.5],.9,.5); w=nburst(2500,9000,70,.9); K['cajon slap']=c/np.max(abs(c))+.45*w/np.max(abs(w))
# bars and metal
bar=[1,2.756,5.404]
K['claves']=modal([2450*b for b in bar[:2]],[.085,.03],[1,.25],.5,.18)
K['woodblock high']=modal([980,1690,2710],[.075,.05,.03],[1,.45,.2],.5,.35)
K['woodblock low']=modal([720,1260,2050],[.09,.06,.035],[1,.45,.2],.5,.45)
cb=[562,845,1262,1835,2480,3390,4620]
K['cowbell open']=modal(cb,[.38,.42,.24,.18,.14,.10,.08],[.7,1,.6,.5,.4,.3,.2],1.2,.3)
K['cowbell muted']=modal(cb,[.10,.11,.08,.07,.06,.05,.04],[.7,1,.6,.5,.4,.3,.2],.8,.35)
K['agogo high']=modal([1090,1740,2890,4180],[.36,.30,.18,.12],[1,.5,.35,.2],1.2,.25)
K['agogo low']=modal([815,1310,2180,3150],[.40,.33,.20,.14],[1,.5,.35,.2],1.2,.3)
# shaken
fwd=stroke_env(.045,.045,.09); bk=stroke_env(.055,.055,.07)
K['egg shaker fwd']=particles(.35,fwd,60,[(6800,.72,1),(9800,.78,.5)],.45)
K['tube shaker fwd']=particles(.35,stroke_env(.05,.05,.11),45,[(4900,.80,1),(8300,.72,.6)],.5)
K['maraca']=particles(.35,stroke_env(.035,.035,.08),25,[(3200,.96,1)],.45)
K['cabasa']=particles(.35,stroke_env(.03,.03,.06),300,[(3000,.7,1),(7200,.6,.5)],.55)
K['caxixi']=particles(.35,stroke_env(.04,.04,.10),40,[(4100,.90,1),(6900,.80,.5)],.5)
K['shekere']=particles(.40,stroke_env(.045,.045,.13),64,[(5500,.6,1),(620,.97,.35)],.55)
def tamb(f,T,g,N,nj,tail,dur=.7): return particles(dur,stroke_env(.02,.02,tail),N,list(zip(f,T,g)),.45,njing=nj)
K['tamb bright steel']=tamb([5600,8100,10400,13200],[.12,.10,.07,.05],[.8,1,.7,.4],32,16,.22)
K['tamb warm brass']=tamb([3900,5700,7600,9900],[.16,.13,.09,.06],[.8,1,.6,.3],32,12,.26)
K['tamb dry vintage']=tamb([3100,4700,6900],[.05,.045,.03],[.9,1,.5],24,10,.14)
K['tamb half-moon']=tamb([6400,9100,11800],[.08,.06,.04],[.8,1,.6],20,8,.15)
# scraped
def guiro(dur,r0,r1):
    n=int(SR*(dur+.15)); x=np.zeros(n); t=0.0
    while t<dur:
        u=t/dur; x[int(t*SR)]=(.45+.55*u)*(.75+.5*rng.random()); t+=1/(r0+(r1-r0)*u)*(1+.12*rng.standard_normal()*.5)
    x=np.convolve(x,contact(.25))[:n]; y=np.zeros(n)
    for f,rad in((2500,.97),(4000,.97)):
        y+=lfilter([1,0,-1],[1,-2*rad*np.cos(2*np.pi*f/SR),rad*rad],x)
    return y
K['guiro long']=guiro(.30,70,150); K['guiro short']=guiro(.09,130,190)
def clap(hands,spread,lo,hi,tail):
    n=int(SR*.5); y=np.zeros(n)
    for h in range(hands):
        d=int(SR*spread/1000*rng.random()); b=nburst(lo*(1+.15*rng.standard_normal()),hi,tail*(.7+.6*rng.random()),.5)[:n-d]; y[d:]+=b
    return y
K['clap small']=clap(2,8,900,3200,45); K['clap group']=clap(8,26,800,3600,60); K['finger snap']=clap(1,1,1900,4200,38)+.3*modal([2350],[.03],[1],.5,.2)[:int(SR*.5)]
if __name__ == '__main__':
    import sys
    from pathlib import Path
    from scipy.io import wavfile
    out = Path(sys.argv[2]) if len(sys.argv) > 2 and sys.argv[1] == '--wav' else None
    if out: out.mkdir(parents=True, exist_ok=True)
    print('%-22s %8s %9s %7s %8s' % ('sound', 'peak Hz', 'centroid', 'T60 ms', 'rise ms'))
    for name, y in K.items():
        f = feats(y)
        print('%-22s %8.0f %9.0f %7.0f %8.1f' % (name, f['peak'], f['centroid'], f['t60'], f['rise']))
        if out:
            safe = name.replace('/', ' ').replace('(', '').replace(')', '')
            wavfile.write(out / (safe + '.wav'), SR, (0.7 * y / np.max(np.abs(y))).astype(np.float32))
