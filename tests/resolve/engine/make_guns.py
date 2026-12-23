import sys,os,struct
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from make_hilts import surf,write
def box(x0,x1,y0,y1,z0,z1):
    v=[];t=[]
    for n,q in (((1,0,0),[(x1,y0,z0),(x1,y1,z0),(x1,y1,z1),(x1,y0,z1)]),((-1,0,0),[(x0,y1,z0),(x0,y0,z0),(x0,y0,z1),(x0,y1,z1)]),
      ((0,1,0),[(x1,y1,z0),(x0,y1,z0),(x0,y1,z1),(x1,y1,z1)]),((0,-1,0),[(x0,y0,z0),(x1,y0,z0),(x1,y0,z1),(x0,y0,z1)]),
      ((0,0,1),[(x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)]),((0,0,-1),[(x0,y1,z0),(x1,y1,z0),(x1,y0,z0),(x0,y0,z0)])):
        b=len(v); v+=[(n,p,(0,0)) for p in q]; t+=[(b,b+2,b+1),(b,b+3,b+2)]
    return v,t
def join(*bs):
    v=[];t=[]
    for a,b in bs: k=len(v); v+=a; t+=[tuple(i+k for i in x) for x in b]
    return v,t
def tag(x,z): n=(0,1,0); return [(n,(x,0,z-.6),(0,0)),(n,(x+1.2,0,z),(0,0)),(n,(x,0,z),(0,0))],[(0,1,2)]
def md3(path,surfaces,tags):
    ofsF=108; f=struct.pack('<10f',-20,-20,-20,20,20,20,0,0,0,30)+b'f'.ljust(16,b'\0')
    tg=b''.join(n.encode().ljust(64,b'\0')+struct.pack('<12f',*o,1,0,0,0,1,0,0,0,1) for n,o in tags)
    ofsT=ofsF+len(f); ofsS=ofsT+len(tg); sb=b''
    for sh,(v,t) in surfaces:
        s_sh=108; s_t=s_sh+68; s_st=s_t+12*len(t); s_v=s_st+8*len(v); e=s_v+8*len(v)
        import math
        def nn(n):
            lat=int(math.atan2(n[1],n[0])*255/(2*math.pi))&255; lng=int(math.acos(n[2])*255/(2*math.pi))&255; return (lat<<8)|lng
        sb+=b'IDP3'+b'body'.ljust(64,b'\0')+struct.pack('<10i',0,1,1,len(v),len(t),s_t,s_sh,s_st,s_v,e)+sh.encode().ljust(64,b'\0')+struct.pack('<i',0)
        sb+=b''.join(struct.pack('<3i',*x) for x in t)+b'\0'*(8*len(v))+b''.join(struct.pack('<3hH',*[int(c*64) for c in p],nn(n)) for n,p,u in v)
    open(path,'wb').write(b'IDP3'+struct.pack('<i',15)+b'x'.ljust(64,b'\0')+struct.pack('<9i',0,1,len(tags),len(surfaces),0,ofsF,ofsT,ofsS,ofsS+len(sb))+f+tg+sb)
d=sys.argv[1]
G={'blaster_pistol/blaster_pistol':9,'briar_pistol/briar_pistol':10,'blaster_r/blaster':16,'disruptor/disruptor':24,'bowcaster/bowcaster':16,'heavy_repeater/heavy_repeater':18,'demp2/demp2':15,'golan_arms/golan_arms':15,'merr_sonn/merr_sonn':22,'concussion/c_rifle':22}
from PIL import Image
for n,L in G.items():
    p=d+'/models/weapons2/'+n; os.makedirs(os.path.dirname(p),exist_ok=True); w=.7 if L<12 else 1.1
    rear=-2 if L<12 else -.45*L
    v,t=join(box(rear,L*.7,-w,w,1,3.6),box(L*.7,L,-.4,.4,1.8,2.8),box(-1,1,-.6,.6,-3.5,1),box(0,4,-.3,.3,3.6,4.6))
    sh='models/weapons2/'+os.path.dirname(n)+'/body'; Image.new('RGB',(16,16),(70,74,84) if L>12 else (120,96,70)).save(d+'/'+sh+'.jpg')
    write(p+'_w.glm',[('w_gun',sh,0,-1,[1],surf(0,v,t)),('*flash','',1,0,[],surf(1,*tag(L,2.3)))])
    md3(p+'.md3',[(sh,(v,t))],[('tag_flash',(L,0,2.3)),('tag_weapon',(0,0,0))])
    md3(p+'_hand.md3',[(sh,box(-.1,.1,-.1,.1,-.1,.1))],[('tag_weapon',(12,-4,-6))])
os.makedirs(d+'/gfx/hud',exist_ok=True)
from PIL import ImageDraw
for ic in 'stunbaton lightsaber blaster_pistol bryar_pistol briar_pistol blaster disruptor bowcaster repeater demp2 flechette merrsonn thermal tripmine detpack c_rifle melee'.split():
    for na in ('','_na'):
        im=Image.new('RGBA',(64,64),(0,0,0,0)); q=ImageDraw.Draw(im); c=(230,170,60,255) if not na else (120,40,40,255)
        q.rectangle((6,24,50,34),fill=c); q.rectangle((14,34,24,52),fill=c); q.text((26,38),ic[:5],fill=c); im.save(d+'/gfx/hud/w_icon_%s%s.png'%(ic,na))
