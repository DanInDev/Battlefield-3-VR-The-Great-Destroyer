# A mesh of the game's as plain triangles: reads the game's own files (only reads), for tools/seatroommake.cpp (docs/research/seat-rooms.md).
#   python -I meshtris.py <the game's folder> list <part of a name>
#   python -I meshtris.py <the game's folder> <mesh> <out>   e.g. vehicles/f18_sp03/f16_sp_ride_mesh jet
#   python -I meshtris.py <the game's folder> res <resource> <out file>   any resource as it lies there (an animation package: tools/ant reads it)
# writes out.tri (a triangle: nine numbers, metres in the mesh's own frame, x, y up, z the nose; its section; its part) and out.txt (the sections).
# The first level of detail; a mesh of parts (a vehicle) has each part where it is at rest. The levels' and the shared bundles are looked through: a minute.
import os,struct,sys,zlib
GAME=sys.argv[1] if len(sys.argv)>1 else ''
ROOTS=[os.path.join(GAME,'Update','Patch','Data'),os.path.join(GAME,'Data')]
def unscramble(v):
    if len(v)<0x22C or v[:3]!=b'\x00\xd1\xce' or v[3] not in(0,1): return v
    tab=v[0x128:0x128+257]; body=v[0x22C:]
    key=bytes(b^0x7B for b in tab); n=len(body)
    k=(key*(n//257+1))[:n]
    return (int.from_bytes(body,'little')^int.from_bytes(k,'little')).to_bytes(n,'little')
class End(Exception): pass
def leb(v,p):
    r=s=0
    while True:
        c=v[p]; p+=1; r|=(c&0x7F)<<s
        if not c&0x80: return r,p
        s+=7
def node(v,p):
    tag=v[p]; p+=1
    if not tag: return None,None,p
    t=tag&0x1F; name=''
    if not tag&0x80:
        e=v.index(b'\0',p); name=v[p:e].decode('latin1'); p=e+1
    if t==1:
        n,p=leb(v,p); end=p+n; L=[]
        while p<end:
            a,b,p=node(v,p)
            if a is None: break
            L.append(b)
        return name,L,end
    if t==2:
        n,p=leb(v,p); end=p+n; D={}
        while p<end:
            a,b,p=node(v,p)
            if a is None: break
            D[a]=b
        return name,D,end
    if t in(7,0x13):
        n,p=leb(v,p); d=v[p:p+n]
        return name,(d.rstrip(b'\0').decode('latin1') if t==7 else d),p+n
    size={5:8,6:1,8:4,9:8,0xF:16,0x10:20}[t]
    d=v[p:p+size]
    if t==8: d=struct.unpack('<i',d)[0]
    elif t in(5,9): d=struct.unpack('<q',d)[0]
    elif t==6: d=d[0]
    return name,d,p+size
def catalogue():
    cat={}
    for r,root in enumerate(ROOTS):
        p=os.path.join(root,'cas.cat')
        if not os.path.exists(p): continue
        v=unscramble(open(p,'rb').read()); assert v[:16]==b'NyanNyanNyanNyan'
        for at in range(16,len(v)-31,32):
            k=v[at:at+20]
            if k not in cat: cat[k]=(r,)+struct.unpack_from('<III',v,at+20)
    return cat
def raw(sha):
    r,off,size,no=cat[sha]
    with open(os.path.join(ROOTS[r],'cas_%02d.cas'%no),'rb') as f: f.seek(off); return f.read(size)
def payload(sha):
    b=raw(sha); out=b''; at=0
    if b[:4]==b'\xce\xd1\xb2\x0f': return b
    while at+8<=len(b):
        full,typ,st=struct.unpack_from('>IHH',b,at); at+=8
        if typ==0x0270 or (0<st<full and b[at]==0x78): out+=zlib.decompressobj().decompress(b[at:at+st]); at+=st
        elif typ in(0x70,0x71,0): n=st or full; out+=b[at:at+n]; at+=n
        else: raise ValueError('block %04x'%typ)
    return out
def scan():
    res={}; chunks={}; ebx={}
    for r,root in enumerate(ROOTS):
        for d,_,fs in os.walk(os.path.join(root,'Win32')):
            for f in sorted(fs):
                if not f.lower().endswith('.toc'): continue
                p=os.path.join(d,f); key=os.path.relpath(p,os.path.join(root,'Win32'))[:-4].replace('\\','/').lower()
                if key.startswith('levels/') and not key.startswith('levels/sp_'): continue
                if key.startswith(('loc/','sound')): continue
                try: _,toc,_=node(unscramble(open(p,'rb').read()),0)
                except Exception as e: print('toc',key,repr(e)); continue
                if not isinstance(toc,dict): continue
                for c in toc.get('chunks',[]):
                    if isinstance(c,dict) and 'sha1' in c: chunks.setdefault(bytes(c['id']),c['sha1'])
                sbp=p[:-4]+'.sb'
                if not os.path.exists(sbp): continue
                sb=open(sbp,'rb').read() if os.path.getsize(sbp)<300<<20 else None
                if sb is None: print('big',key); continue
                for k in toc.get('bundles',[]):
                    if not isinstance(k,dict) or 'base' in k or 'offset' not in k: continue
                    at=k['offset']
                    if at<0 or at>=len(sb) or sb[at]&0x1F!=2: continue
                    try: _,b,_=node(sb,at)
                    except Exception as e: print('bundle',key,repr(e)); continue
                    for x in b.get('res',[]):
                        n=x.get('name','').lower()
                        res.setdefault(n,(x.get('resType',0)&0xFFFFFFFF,x.get('sha1'),x.get('resMeta',b''),set()))[3].add(key)
                    for x in b.get('ebx',[]):
                        n=x.get('name','').lower(); ebx.setdefault(n,x.get('sha1'))
                    for x in b.get('chunks',[]):
                        if 'sha1' in x: chunks.setdefault(bytes(x['id']),x['sha1'])
    return res,chunks,ebx
def half(h):
    s=h>>15&1;e=h>>10&31;m=h&1023
    v=(m/1024)*2**-14 if e==0 else (1+m/1024)*2.0**(e-15)
    return -v if s else v
H=[half(h) for h in range(65536)]
def cstr(b,o):
    return b[o:b.index(b'\0',o)].decode('latin1') if 0<o<len(b) else ''
def load(name,want=0):
    b=payload(res[name.lower()][1])
    lod=struct.unpack_from('<6I',b,0x30)[want]
    I=lambda o:struct.unpack_from('<I',b,o)[0]
    ns,sat=I(lod+4),I(lod+8); ib,vb=I(lod+0x48),I(lod+0x4c); gid=b[lod+0x54:lod+0x64]
    sha=chunks.get(bytes(gid))
    if sha is None: raise KeyError('chunk '+gid.hex())
    c=payload(sha); assert len(c)>=vb+ib,(len(c),vb,ib)
    # parts: the count and boxes offset after the lod's names
    parts=None
    for o in range(lod+0x80,lod+0xb0,4):
        n,at=I(o),I(o+4)
        if 0<n<256 and at and at+n*(32+64)<=len(b) and at%16==0 and at>sat+ns*0x94-16:
            t=[struct.unpack_from('<16f',b,at+32*n+64*k) for k in range(n)]
            if all(abs(sum(x*x for x in m[:3])-1)<0.4 for m in t): parts=(n,at,t)
            break
    out=[]
    for s in range(ns):
        q=sat+s*0x94
        cnt,st,vo,nv=I(q+0x14)*3,I(q+0x18),I(q+0x1c),I(q+0x20); stride,nb=b[q+0x24],b[q+0x27]; bl=I(q+0x28)
        bones=struct.unpack_from('<%dH'%nb,b,bl) if nb and bl else ()
        decl=[]
        for k in range(16):
            u,f,o2,st2=b[q+0x30+4*k:q+0x34+4*k]
            if u==0xff or u==0 and f==0: break
            decl.append((u,f,o2,st2))
        out.append(dict(name=cstr(b,I(q+8)),count=cnt,start=st,vb=vo,nv=nv,stride=stride,bones=bones,decl=decl))
    return dict(b=b,c=c,vbytes=vb,sections=out,parts=parts)
def tris(m,s,move=None):
    S=m['sections'][s]; c=m['c']; pb=next((o for u,f,o,_ in S['decl'] if u==2),None)
    V=[]
    for v in range(S['nv']):
        o=S['vb']+v*S['stride']; p=[H[x] for x in struct.unpack_from('<3H',c,o)]; part=-1
        if pb is not None and S['bones'] and m['parts']:
            part=c[o+pb]
            t=m['parts'][2][part]
            p=[p[0]*t[i]+p[1]*t[4+i]+p[2]*t[8+i]+t[12+i] for i in range(3)]
            if move and part in move: p=move[part](p)
        V.append((p,part))
    ix=struct.unpack_from('<%dH'%S['count'],c,m['vbytes']+S['start']*2)
    return V,[(ix[i],ix[i+1],ix[i+2]) for i in range(0,len(ix),3)]
def dump(name,out,lod=0):
    m=load(name,lod); n=0
    with open(out+'.tri','wb') as f, open(out+'.txt','w') as t:
        for s,S in enumerate(m['sections']):
            V,T=tris(m,s)
            t.write('%d %s stride %d bones %s decl %s nv %d\n'%(s,S['name'],S['stride'],list(S['bones']),S['decl'],S['nv']))
            for a,b,c in T: f.write(struct.pack('<9f2i',*V[a][0],*V[b][0],*V[c][0],s,V[a][1])); n+=1
    print(name,n,'triangles',m['parts'] and m['parts'][0],'parts')
if __name__=='__main__':
    if len(sys.argv)<4: sys.exit('see the top of this file')
    res,chunks,ebx=scan(); cat=catalogue()
    if sys.argv[2]=='list':
        for n in sorted(res):
            if sys.argv[3].lower() in n: print('%08x'%res[n][0],n)
    elif sys.argv[2]=='res':
        v=payload(res[sys.argv[3].lower()][1])
        open(sys.argv[4],'wb').write(zlib.decompressobj().decompress(v) if v[:1]==b'x' else v)
    else: dump(sys.argv[2],sys.argv[3])
