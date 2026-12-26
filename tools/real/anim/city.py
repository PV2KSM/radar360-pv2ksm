# Cidade a noite, a beira d'agua (fundo parado do esboco de Ano Novo)
import numpy as np
from PIL import Image, ImageFilter
S=3; N=360*S; rng=np.random.default_rng(11)
H=int(226*S)   # linha d'agua
y=np.linspace(0,1,N)[:,None]
sky=np.stack([6+22*y**1.3*1.6,9+24*y**1.3*1.5,22+34*y**1.2*1.3],-1)*np.ones((N,N,1))
im=sky.copy()
def noise(n,b):
    a=np.array(Image.fromarray((rng.random((n,n))*255).astype('u1')).resize((N,N),Image.BICUBIC).filter(ImageFilter.GaussianBlur(b)))/255.; return a
cl=(noise(5,20)*.5+noise(11,8)*.3+noise(26,3)*.2); cl=np.clip((cl-.45)*3,0,1)
g=np.exp(-((np.arange(N)-H)/(70*S))**2)[:,None]
im+=cl[...,None]*(np.array([38,30,34])*g[...,None]+np.array([6,8,12])); im+=g[...,None]*np.array([58,38,26])*.55
light=np.zeros((N,N,3))
for depth,(hmin,hmax,w0,w1,base,k) in enumerate([(18,46,7,15,(30,30,44),.35),(26,78,10,20,(17,18,28),.65),(12,54,14,30,(8,9,15),1.)]):
    x=-10*S
    while x<N:
        w=int(rng.uniform(w0,w1)*S); c=np.exp(-((x-N*.42)/(N*.24))**2)*.75+np.exp(-((x-N*.8)/(N*.1))**2)*.5+.12
        h=int((hmin+(hmax-hmin)*min(1,c)*rng.uniform(.55,1.1))*S); x0,x1=max(0,x),min(N,x+w); y0=H-h
        if x1>x0:
            b=np.array(base)*rng.uniform(.8,1.25); im[y0:H,x0:x1]=b*(1+.25*np.linspace(0,1,H-y0)[:,None,None]); im[y0:H,x0:x0+S//2+1]*=1.35
            if h>50*S and rng.random()<.6: xm=(x0+x1)//2; im[y0-9*S:y0,xm:xm+S//2+1]=b*1.4; light[y0-9*S-2:y0-9*S+2,xm-1:xm+3]+=np.array([255,40,30])
            tone=[(255,196,120),(255,224,176),(190,214,255),(255,170,84)][rng.integers(4)]; lit=rng.uniform(.18,.62)
            px,py=int(rng.uniform(2.2,3.2)*S),int(rng.uniform(2.6,3.6)*S)
            for yy in range(y0+2*S,H-S,py):
                full=rng.random()<.06
                for xx in range(x0+S,x1-S,px):
                    if full or rng.random()<lit: light[yy:yy+int(1.1*S),xx:xx+int(1.4*S)]+=np.array(tone)*rng.uniform(.18,.95)*k
        x+=w+int(rng.uniform(-3,5)*S*(depth!=2))
for xx in range(0,N,int(6.5*S)): light[H-3*S:H-2*S,xx:xx+S]+=np.array([255,190,110])   # orla
L=Image.fromarray(np.clip(light,0,255).astype('u1')); im+=light+np.array(L.filter(ImageFilter.GaussianBlur(3*S)),float)*1.5+np.array(L.filter(ImageFilter.GaussianBlur(12*S)),float)*1.6
# agua: reflexo esticado e tremido
top=im[:H].copy(); out=im.copy()
for r in range(H,N):
    d=r-H; f=d/(N-H); src=int(H-1-d*.95-2); a=S*(1+9*f)
    off=(np.sin(d*.23/S+np.arange(N)*.01)*a*.6+rng.normal(0,a*.35)).astype(int)
    rows=[np.clip(src+int(q*(3+22*f)*S),0,H-1) for q in(-1,-.6,-.3,0,.3,.6,1)]
    line=np.mean([top[q][np.clip(np.arange(N)+off,0,N-1)] for q in rows],0)
    out[r]=line*(.66-.36*f)*(1+rng.normal(0,.07))+np.array([4,6,12])
out=Image.fromarray(np.clip(out,0,255).astype('u1')).resize((360,360),Image.LANCZOS); out.save('src/bg_city.png')
