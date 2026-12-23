import struct,math,sys
def surf(idx,verts,tris):
    # verts: (n,p,uv)
    hdr=40; bones=struct.pack('<i',0)
    ofsT=hdr; ofsV=ofsT+12*len(tris); ofsB=ofsV+40*len(verts); end=ofsB+4
    b=b''.join(struct.pack('<3i',*t) for t in tris)
    v=b''.join(struct.pack('<6f',*n,*p)+struct.pack('<I4B',0,255,0,0,0) for n,p,uv in verts)
    uv=b''.join(struct.pack('<2f',*u) for n,p,u in verts)
    return lambda ofsHeader: struct.pack('<10i',0,idx,ofsHeader,len(verts),ofsV,len(tris),ofsT,1,ofsB,end)+b+v+uv+bones
def tag(o,sgn=1):
    x,y,z=o; n=(0,1,0)
    return [(n,(x,y,z-.6*sgn),(0,0)),(n,(x+1.2,y,z),(0,0)),(n,(x,y,z),(0,0))],[(0,1,2)]
def lathe(prof,seg=12):
    v=[];t=[]
    for r,z in prof:
        for s in range(seg):
            a=2*math.pi*s/seg; v.append(((math.cos(a),math.sin(a),0),(r*math.cos(a),r*math.sin(a),z),(s/seg,0)))
    for i in range(len(prof)-1):
        for s in range(seg):
            a=i*seg+s;b=i*seg+(s+1)%seg;c=a+seg;d=b+seg
            t+=[(a,c,b),(b,c,d)]
    return v,t
def write(path,surfs):
    n=len(surfs); name=path.split('/base/')[-1].encode() if '/base/' in path else b'x.glm'
    H=8+128+28; hier=b'';offs=[];pos=4*n
    for i,(nm,sh,fl,par,ch,_) in enumerate(surfs):
        offs.append(pos); h=nm.encode().ljust(64,b'\0')+struct.pack('<I',fl)+sh.encode().ljust(64,b'\0')+struct.pack('<iii',0,par,len(ch))+struct.pack('<%di'%len(ch),*ch)
        hier+=h; pos+=len(h)
    hier=struct.pack('<%di'%n,*offs)+hier
    ofsL=H+len(hier); q=4*n; body=b'';so=[]
    for i,s in enumerate(surfs):
        so.append(q); d=s[5](-(ofsL+4+q)); body+=d; q+=len(d)
    lod=struct.pack('<i',4+q)+struct.pack('<%di'%n,*so)+body
    end=ofsL+len(lod)
    open(path,'wb').write(b'2LGM'+struct.pack('<i',6)+name.ljust(64,b'\0')+b'*default'.ljust(64,b'\0')+struct.pack('<7i',0,1,1,ofsL,n,H+4*n,end)+hier+lod)
def hilt(path,half,shader,staff=False):
    prof=[(0.01,-half),(.75,-half),(.75,-half*.6),(.55,-half*.5),(.55,half*.5),(.85,half*.6),(.95,half),(0.01,half)]
    if staff: prof=[(0.01,-half),(.95,-half),(.55,-half*.8),(.55,half*.8),(.95,half),(0.01,half)]
    v,t=lathe(prof); s=[]
    s.append(('w_hilt',shader,0,-1,[1,2] if staff else [1],surf(0,v,t)))
    s.append(('*blade1','',1,0,[],surf(1,*tag((0,0,half)))))
    if staff: s.append(('*blade2','',1,0,[],surf(2,*tag((0,0,-half),-1))))
    write(path,s)
if __name__=='__main__':
    import os
    d=sys.argv[1]
    for n,h,st in (('saber_1',5.5,0),('saber_staff',12,1)):
        os.makedirs(d+'/models/weapons2/'+n,exist_ok=True); hilt(d+'/models/weapons2/%s/saber_w.glm'%n,h,'models/weapons2/%s/hilt'%n,st)
