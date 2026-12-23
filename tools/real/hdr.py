import numpy as np,cv2,glob,os
def load(f):
    if f.endswith('.exr'):
        import OpenEXR
        c=OpenEXR.File(f).channels()
        a=c['RGB'].pixels if 'RGB' in c else (c['RGBA'].pixels[...,:3] if 'RGBA' in c else np.dstack([c[k].pixels for k in 'RGB']))
        return np.nan_to_num(a.astype('f')[...,::-1]).copy()
    im=cv2.imread(f,cv2.IMREAD_UNCHANGED)[...,:3].astype('f')
    if f.endswith('.jpg'): im=(im/255)**2.2
    return np.nan_to_num(im)
def tone(v,k=1,sat=1.0,g=2.2):
    v=np.maximum(v*k,0);v=v*(1+v/16)/(1+v);v=np.minimum(v,1)**(1/g);m=v.mean(2,keepdims=True);return np.clip(m+(v-m)*sat,0,1)
def persp(im,yaw,pitch,fov,N,ss=1):
    h,w=im.shape[:2];f=N/2/np.tan(np.radians(fov)/2);x,y=np.meshgrid(np.arange(N)-N/2+.5,np.arange(N)-N/2+.5);z=np.full(x.shape,f);p=np.radians(pitch);Y=-y*np.cos(p)+z*np.sin(p);Z=z*np.cos(p)+y*np.sin(p);lon=np.arctan2(x,Z)+np.radians(yaw);lat=np.arcsin(Y/np.sqrt(x*x+Y*Y+Z*Z))
    big=cv2.copyMakeBorder(im,0,0,4,4,cv2.BORDER_WRAP)
    return np.maximum(cv2.remap(big,(((lon/2/np.pi+.5)%1)*w+3.5).astype('f'),((.5-lat/np.pi)*h-.5).astype('f'),cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE),0)
