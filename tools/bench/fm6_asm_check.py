#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Checks app/synth/fm6_op_pi32.S's bits off the device: runs the image's own disassembly of fm6_op_ma .. ns
(app/build/chrysalith.dis, after ./build.sh) in a small simulator of the instructions they use, against the C's
arithmetic (fm6_core.c fm6_op_c), 300 random blocks each (inputs, phases, gains rising and falling, past 2^24).
The simulator is this file's reading of the instructions; the device's own check is the FM6 devbench's SAME row.
    tools/bench/fm6_asm_check.py [DIS]   (DIS: another image's, e.g. the devbench's: its SRAM copies too)"""
import os, re, sys, random
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import pimodel as M
dis=open(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'app/build/chrysalith.dis')).read()
src=open(os.path.join(ROOT, 'app/yh/tables/yehnah_tables.h')).read()
m=re.search(r'SINE\[1025\] = \{(.*?)\};',src,re.S); SINE=[int(x) for x in m.group(1).replace('\n',' ').split(',') if x.strip()]
def s32(x): x&=0xFFFFFFFF; return x-(1<<32) if x&0x80000000 else x
def ref(out,inp,phase,freq,g1,g2,add):
    dg=(g2-g1+16)>>5; g=g1; o=list(out)
    for i in range(32):
        p=s32(phase+(inp[i] if inp else 0)); u=p&0xFFFFFFFF; k=(u>>14)&1023
        s=SINE[k]+(((SINE[k+1]-SINE[k])*(p&0x3FFF))>>14)
        g=s32(g+dg); y=s32((s*g)>>15)
        o[i]=s32(o[i]+y) if add else y
        phase=s32(phase+freq)
    return o
def run(fn,out,inp,phase,freq,g1,dg):
    fl=M.func_lines(dis,fn); lines=[x for _,x,_ in fl]; addrs=[a for a,_,_ in fl]
    mem={}; OUT,IN,SN,SP=0x10000,0x20000,0x30000,0x40000
    for i,v in enumerate(out): mem[OUT+4*i]=v&0xFFFFFFFF
    for i,v in enumerate(inp or []): mem[IN+4*i]=v&0xFFFFFFFF
    for i,v in enumerate(SINE): mem[('h',SN+2*i)]=v
    if fn.startswith('fm6_opt_'):                       # the packed table: SINE[i] << 16 | (SINE[i+1] - SINE[i]) & 0xFFFF
        for i in range(1024): mem[SN+4*i]=((SINE[i]<<16)|((SINE[i+1]-SINE[i])&0xFFFF))&0xFFFFFFFF
    R={i:0 for i in range(16)}; R.update({0:OUT,1:IN if inp else 0,2:phase&0xFFFFFFFF,3:freq&0xFFFFFFFF}); sp=SP
    mem[SP]=g1&0xFFFFFFFF; mem[SP+4]=dg&0xFFFFFFFF; mem[SP+8]=SN
    def rd(a): return mem.get(a,0)
    pc=0; steps=0
    while True:
        t=lines[pc].strip().split(' <')[0].strip() if 'goto' not in lines[pc] else lines[pc].strip(); steps+=1
        nxt=pc+1
        if t.startswith('[--sp] = {rets, r15-r4}'): sp-=52
        elif t.startswith('{pc'):
            sp+=52; break
        elif (mm:=re.match(r'sp \+= (-?\d+)$',t)): sp+=int(mm.group(1))
        elif (mm:=re.match(r'r(\d+) = \[sp\+?(\d*)\]$',t)): R[int(mm.group(1))]=rd(sp+int(mm.group(2) or 0))
        elif (mm:=re.match(r'\[sp\+?(\d*)\] = r(\d+)$',t)): mem[sp+int(mm.group(1) or 0)]=R[int(mm.group(2))]
        elif (mm:=re.match(r'r(\d+) = \[r(\d+)\+?(\d*)\]$',t)): R[int(mm.group(1))]=rd(R[int(mm.group(2))]+int(mm.group(3) or 0))
        elif (mm:=re.match(r'\[r(\d+)\+?(\d*)\] = r(\d+)$',t)): mem[R[int(mm.group(1))]+int(mm.group(2) or 0)]=R[int(mm.group(3))]
        elif (mm:=re.match(r'r(\d+) = r(\d+) \+ (-?\d+)$',t)): R[int(mm.group(1))]=(R[int(mm.group(2))]+int(mm.group(3)))&0xFFFFFFFF
        elif (mm:=re.match(r'r(\d+) = r(\d+) ([+-]) r(\d+)$',t)):
            a,b=R[int(mm.group(2))],R[int(mm.group(4))]; R[int(mm.group(1))]=(a+b if mm.group(3)=='+' else a-b)&0xFFFFFFFF
        elif (mm:=re.match(r'r(\d+) \+= r(\d+)$',t)): R[int(mm.group(1))]=(R[int(mm.group(1))]+R[int(mm.group(2))])&0xFFFFFFFF
        elif (mm:=re.match(r'r(\d+) \*= r(\d+)$',t)): R[int(mm.group(1))]=(s32(R[int(mm.group(1))])*s32(R[int(mm.group(2))]))&0xFFFFFFFF
        elif (mm:=re.match(r'r(\d+) = r(\d+) >>> (\d+)$',t)): R[int(mm.group(1))]=(s32(R[int(mm.group(2))])>>int(mm.group(3)))&0xFFFFFFFF
        elif (mm:=re.match(r'r(\d+) = uextra\(r(\d+), p:(\d+), l:(\d+)\)$',t)):
            R[int(mm.group(1))]=(R[int(mm.group(2))]>>int(mm.group(3)))&((1<<int(mm.group(4)))-1)
        elif (mm:=re.match(r'r(\d+) = \[r(\d+)\+r(\d+)<<2\]$',t)): R[int(mm.group(1))]=rd(R[int(mm.group(2))]+4*R[int(mm.group(3))])
        elif (mm:=re.match(r'r(\d+) = sextra\(r(\d+), p:(\d+), l:(\d+)\)$',t)):
            v=(R[int(mm.group(2))]>>int(mm.group(3)))&((1<<int(mm.group(4)))-1); l=int(mm.group(4))
            R[int(mm.group(1))]=(v-(1<<l) if v>>(l-1) else v)&0xFFFFFFFF
        elif (mm:=re.match(r'r(\d+) = h\[r(\d+)\+r(\d+)<<1\] \(s\)$',t)): R[int(mm.group(1))]=mem[('h',R[int(mm.group(2))]+2*R[int(mm.group(3))])]&0xFFFFFFFF
        elif (mm:=re.match(r'if \(r(\d+) != r(\d+)\) goto .*: ([0-9a-f]+) >$',t)):
            if R[int(mm.group(1))]!=R[int(mm.group(2))]: nxt=addrs.index(int(mm.group(3),16))
        else: raise SystemExit('unknown: '+t)
        pc=nxt
    assert sp==SP, 'stack'
    return [s32(rd(OUT+4*i)) for i in range(32)]
random.seed(1); bad=0; n=0
FNS=[(p+v,mo,ad) for p in ('fm6_op_','fm6_opr_','fm6_opt_') for v,mo,ad in (('ma',1,1),('ms',1,0),('na',0,1),('ns',0,0))]
for fn,mod,add in [f for f in FNS if '\n'+f[0]+':' in dis]:
    for t in range(300):
        out=[random.randint(-2**28,2**28) for _ in range(32)]
        inp=[random.randint(-2**31,2**31-1) if t%3==0 else random.randint(-2**24,2**24) for _ in range(32)] if mod else None
        ph=random.randint(-2**31,2**31-1); fr=random.randint(0,2**26)
        G=[1<<22,1<<23,3,0x1FFFFFF,1<<26,7,random.randint(0,2**26),random.randint(0,2**26)]
        g1=random.choice(G); g2=random.choice(G)
        dg=(g2-g1+16)>>5
        r=ref(out,inp,ph,fr,g1,g2,add); s=run(fn,out,inp,ph,fr,g1,dg); n+=1
        if r!=s: bad+=1; print(fn,t,'MISMATCH', [i for i in range(32) if r[i]!=s[i]][:5]); 
print(n,'cases,',bad,'mismatches')
sys.exit(1 if bad else 0)
