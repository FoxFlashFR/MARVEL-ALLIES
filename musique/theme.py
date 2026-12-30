import mido,random,subprocess,sys
random.seed(7);TB=480;BPM=118
N={n:i for i,n in enumerate('C C# D D# E F F# G G# A A# B'.split())}
def m(s):
    o=int(s[-1]);k=s[:-1].replace('Bb','A#').replace('Eb','D#').replace('Ab','G#');return 12*(o+1)+N[k]
CH={'Dm':('D','F','A'),'Bb':('Bb','D','F'),'F':('F','A','C'),'C':('C','E','G'),'Gm':('G','Bb','D'),'A':('A','C#','E'),'Eb':('Eb','G','Bb'),'D':('D','F#','A')}
prog=['Dm']*4+['Dm','Bb','F','C','Gm','Dm','Bb','A']+['F','C','Dm','Bb','F','C','Gm','A']+['Dm','Eb','Dm','A']+['Dm','Bb','F','C','Bb','C','D','A']
A=[[('D4',1.5),('E4',.5),('F4',1),('A4',1)],[('Bb4',2),('A4',1),('F4',1)],[('A4',1.5),('G4',.5),('F4',1),('C5',1)],[('G4',3),('E4',.5),('F4',.5)],[('G4',1.5),('A4',.5),('Bb4',1),('D5',1)],[('A4',2),('F4',1),('D4',1)],[('F4',1),('G4',1),('Bb4',1),('D5',1)],[('C#5',3),('A4',1)]]
B=[[('C5',1.5),('A4',.5),('C5',1),('F5',1)],[('E5',2),('D5',1),('C5',1)],[('D5',1.5),('C5',.5),('A4',1),('F4',1)],[('Bb4',2),('D5',2)],[('C5',1.5),('A4',.5),('C5',1),('F5',1)],[('G5',2),('E5',1),('C5',1)],[('D5',1.5),('C5',.5),('Bb4',1),('A4',1)],[('E5',2),('C#5',2)]]
A2=A[:4]+[[('D5',1.5),('C5',.5),('Bb4',1),('F5',1)],[('E5',2),('C5',1),('E5',1)],[('F#5',3),('D5',1)],[('E5',2),('C#5',2)]]
ev=[]   # (temps, canal, note, duree, velocite)
def n(t,c,p,d,v,h=.012):ev.append((max(0,t+random.uniform(-h,h)),c,p,d,max(1,min(127,int(v+random.uniform(-5,5))))))
def tri(ch,base):  # accord serre au dessus de base
    r=[]
    for x in CH[ch]:
        p=m(x+'1')
        while p<base:p+=12
        r.append(p)
    return sorted(r)
def ligne(mel,b0,c,tr,v,leg=.97):
    for i,b in enumerate(mel):
        t=(b0+i)*4
        for k,(s,d) in enumerate(b):n(t,c,m(s)+tr,d*leg,v+(6 if k==0 else 0));t+=d
def morceau(o):
    for i,ch in enumerate(prog):
        t=o*4*32+i*4;sec='I' if i<4 else 'A' if i<12 else 'B' if i<20 else 'P' if i<24 else 'F'
        r,q3,q5=tri(ch,50);root=m(CH[ch][0]+'2');root-=12 if root>45 else 0
        e={'I':58+6*i,'A':74,'B':80,'P':62+7*(i-20),'F':88}[sec]
        # ostinato cordes : 8 croches accentuees 3+3+2
        pat=[r,r+12,q5,r,r+12,q5,r+12,q3+12] if sec!='P' else [r,r,r+12,r,r,r+12,r,r+12]
        for k,p in enumerate(pat):
            ac=k in(0,3,6);n(t+k*.5,0,p,.26,e+(20 if ac else 0));
            if sec in'BF':n(t+k*.5,0,p+12,.22,e-12+(16 if ac else 0))
        for k in(0,1.5,3):n(t+k,1,root,.7 if k<3 else .9,e+18);n(t+k,1,root+12,.6,e+4)     # violoncelles / basses
        if sec in'ABF':                                                                         # nappes
            for p in tri(ch,57):n(t,2,p,3.95,44 if sec=='A' else 54,.02)
        if sec in'BF':
            for p in tri(ch,60):n(t,5,p,3.95,58 if sec=='B' else 74,.02)
        if sec in'BF' or i>=8:                                                                  # cuivres graves
            n(t,4,root+12,3.6,58+(14 if sec=='F' else 0));n(t,4,root+19,3.6,48+(12 if sec=='F' else 0))
        # percussions
        T=root+12 if root+12<=50 else root
        big={'I':(0,),'A':(0,1.5,3),'B':(0,1.5,3),'P':(0,.75,1.5,2.25,3,3.5),'F':(0,1.5,3)}[sec]
        for k in big:n(t+k,6,T,.6,70+(14 if k==0 else 0)+(8 if sec in'BFP' else 0));n(t+k,9,36,.4,78+(12 if k==0 else 0))
        if sec in'BF' or i>=8 or sec=='P':
            for k in(1,2.5,3.5) if sec!='P' else (.5,1.25,2,2.75,3.25,3.75):n(t+k,9,38,.2,44+(14 if sec in'FP' else 0))
        if i in(4,12,24):n(t,9,49,3,96);n(t,9,57,3,70)
        if i in(16,28,30):n(t,9,49,3,74)
        if i in(3,11,19,23):                                                                    # montee
            for k in range(16):
                n(t+2+k*.125,9,38,.1,26+4.6*k);n(t+2+k*.125,6,T,.12,30+4.6*k)
    b=o*32
    ligne(A,b+4,3,0,84);ligne(A[4:],b+8,3,-12,60)
    ligne(B,b+12,3,0,92);ligne(B,b+12,7,0,72)
    ligne(A2,b+24,3,0,100);ligne(A2,b+24,7,12,70);ligne(A2,b+24,4,-12,76)
for o in range(2):morceau(o)
P={0:(48,54,92),1:(43,76,104),2:(48,64,62),3:(60,50,112),4:(57,82,88),5:(52,64,78),6:(47,64,104),7:(56,72,78)}
mid=mido.MidiFile(ticks_per_beat=TB);tr=mido.MidiTrack();mid.tracks.append(tr);tr.append(mido.MetaMessage('set_tempo',tempo=mido.bpm2tempo(BPM)))
for c,(p,pan,vol) in P.items():
    tr.append(mido.Message('program_change',channel=c,program=p));tr.append(mido.Message('control_change',channel=c,control=10,value=pan));tr.append(mido.Message('control_change',channel=c,control=7,value=vol));tr.append(mido.Message('control_change',channel=c,control=91,value=78))
tr.append(mido.Message('program_change',channel=9,program=48));tr.append(mido.Message('control_change',channel=9,control=7,value=100));tr.append(mido.Message('control_change',channel=9,control=91,value=64))
E=[]
for t,c,p,d,v in ev:E.append((round(t*TB)+1,1,c,p,v));E.append((round((t+d)*TB)+1,0,c,p,0))
E.sort(key=lambda x:(x[0],x[1]));q=0
for t,on,c,p,v in E:tr.append(mido.Message('note_on' if on else 'note_off',channel=c,note=p,velocity=v,time=t-q));q=t
mid.save('theme.mid');L=32*4*60/BPM;print('boucle',L,'s')
subprocess.run(['fluidsynth','-ni','-q','-g','0.55','-r','48000','-o','synth.reverb.room-size=0.82','-o','synth.reverb.damp=0.25','-o','synth.reverb.width=0.9','-o','synth.reverb.level=0.85','-F','brut.wav','/usr/share/sounds/sf2/FluidR3_GM.sf2','theme.mid'],check=True)
import numpy as np,wave
w=wave.open('brut.wav');x=np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,2)/32768.;k=round(L*48000);y=x[k:2*k]   # 2e passage : la fin resonne deja dans le debut
print(len(x)/48000,'crete',np.abs(y).max());wo=wave.open('boucle.wav','wb');wo.setnchannels(2);wo.setsampwidth(2);wo.setframerate(48000);wo.writeframes((np.clip(y,-1,1)*32767).astype('<i2').tobytes());wo.close()
