// Um unico WebGL desenha as quatro cenas de luz e copia para os canvas 2D
const GLC=document.createElement('canvas');GLC.width=GLC.height=360;
const gl=GLC.getContext('webgl',{preserveDrawingBuffer:true,antialias:false});
const PRE=`precision highp float;uniform float T;uniform vec3 S;uniform vec2 V;uniform sampler2D A,B;
float h1(float n){return fract(sin(n)*43758.5453);}float h2(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
float n2(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h2(i),h2(i+vec2(1,0)),f.x),mix(h2(i+vec2(0,1)),h2(i+vec2(1,1)),f.x),f.y);}
float fb(vec2 p){float a=.5,s=0.;for(int i=0;i<5;i++){s+=a*n2(p);p=p*2.03+17.3;a*=.5;}return s;}
vec3 stars(vec2 p,float d){vec2 g=floor(p*d),f=fract(p*d)-.5;float r=h2(g);vec2 o=vec2(h2(g+3.1),h2(g+7.7))-.5;float m=smoothstep(.12,.0,length(f-o*.7))*step(.86,r);float b=pow(h2(g+1.7),3.);return mix(vec3(1.,.85,.7),vec3(.75,.86,1.),h2(g+9.))*m*(.25+b)*(.8+.2*sin(T*2.+r*90.));}
void main(){vec2 p=(gl_FragCoord.xy-180.)/180.;vec3 c=vec3(0);`;
const POS=`c+=(h2(gl_FragCoord.xy+fract(T)*7.)-.5)/160.;gl_FragColor=vec4(c,1);}`;
const FR={
// ---- Terra: texturas da NASA, sombra pela posicao real do Sol ----
terra:`vec2 q=(p-vec2(0,-.27))/.80;float r=length(q);c=stars(p+.3,34.)+stars(p*1.3+2.,60.)*.6;
if(r<1.){vec3 n=vec3(q,sqrt(1.-r*r));float a=V.y;vec3 m=vec3(n.x,n.y*cos(a)+n.z*sin(a),-n.y*sin(a)+n.z*cos(a));float lat=asin(clamp(m.y,-1.,1.)),lon=atan(m.x,m.z)+V.x;
vec3 w=vec3(cos(lat)*sin(lon),sin(lat),cos(lat)*cos(lon));float l=dot(w,S);vec2 u=vec2(lon/6.2831853+.5,.5-lat/3.1415927);vec3 d=texture2D(A,u).rgb,nt=texture2D(B,u).rgb;d=pow(d,vec3(1.25))*1.25;
float day=smoothstep(-.10,.22,l);float sea=smoothstep(.02,.14,d.b-d.r)*step(d.r,.35);
vec2 cu=vec2(lon*2.4+T*.004,lat*4.2);float cl=smoothstep(.50,.82,fb(cu+fb(cu*1.7)*1.3)+.10*sin(lat*6.));
vec3 sun=mix(vec3(1.,.55,.32),vec3(1.,.98,.95),smoothstep(.0,.3,l));vec3 dc=mix(d,vec3(.93,.95,.98),cl*.82)*sun*(.12+1.05*max(l,0.));
vec3 hv=normalize(vec3(0,0,1));vec3 sv=vec3(S.x*cos(V.x)-S.z*sin(V.x),S.y,S.x*sin(V.x)+S.z*cos(V.x));sv=vec3(sv.x,sv.y*cos(a)-sv.z*sin(a),sv.y*sin(a)+sv.z*cos(a));dc+=sea*(1.-cl)*pow(max(dot(normalize(hv+sv),n),0.),14.)*vec3(1.,.86,.66)*.22;
float ct=max(nt.r-.065,0.);vec3 nc=vec3(1.,.74,.42)*pow(ct*3.4,1.15)*1.5*(1.-cl*.5)+d*vec3(.05,.075,.12)+vec3(.004,.007,.015);c=mix(nc,dc,day);
float f=pow(1.-n.z,2.6);c+=vec3(.25,.52,1.)*f*(.10+.95*smoothstep(-.25,.35,l));c+=vec3(.95,.36,.12)*f*.5*smoothstep(.22,.0,abs(l));}
else{vec3 n=vec3(q/r,0.);vec3 sv=vec3(S.x*cos(V.x)-S.z*sin(V.x),S.y,0.);float l=dot(n,sv);c+=vec3(.24,.5,1.)*exp(-(r-1.)*26.)*(.07+.75*smoothstep(-.35,.55,l));}
c*=1.-.45*smoothstep(.35,.9,p.y);`,
// ---- Buraco negro: caminho da luz calculado, disco girando ----
buraco:`float inc=.165;vec3 ro=vec3(0,sin(inc),cos(inc))*24.;vec3 fw=normalize(-ro),ri=vec3(1,0,0),up=cross(ri,fw);vec2 s=p*.315;s=mat2(.995,-.10,.10,.995)*s;vec3 rd=normalize(fw+s.x*ri+s.y*up);
vec3 x=ro+rd*13.,v=rd;vec3 hh=cross(x,v);float h=dot(hh,hh);vec3 col=vec3(0);float tr=1.;bool cap=false;int nc=0;
for(int i=0;i<150;i++){float r2=dot(x,x),r=sqrt(r2);if(r<1.02){cap=true;break;}if(r>16.&&dot(x,v)>0.)break;float dt=clamp(r*.085,.03,.55);vec3 o=x;v+=-1.5*h*x/(r2*r2*r)*dt;x+=v*dt;
if(o.y*x.y<0.&&nc<3){nc++;vec3 k=mix(o,x,o.y/(o.y-x.y));float R=length(k.xz);if(R>2.55&&R<6.3){float an=atan(k.z,k.x),om=2.6/pow(R,1.5);float sw=an+T*om*1.1;
float d1=n2(vec2(R*7.,sin(sw)*2.2+5.))*.5+n2(vec2(R*19.,cos(sw+R*.6)*3.+9.))*.35+n2(vec2(R*44.,sin(sw*2.+R)*2.))*.25;
float e=smoothstep(2.55,3.,R)*smoothstep(6.3,3.6,R);float g=1.+.62*(-sin(an)*0.+cos(an)*-1.)*inversesqrt(R)*1.35;g=pow(max(g,.1),2.6);float t=pow(3./R,.9);
vec3 cc=mix(vec3(1.,.36,.08),vec3(1.,.84,.62),clamp(t*g*.62,0.,1.));cc=mix(cc,vec3(1.,.97,.95),clamp(t*g*.55-.45,0.,1.));float al=e*(.25+1.1*d1);col+=tr*cc*al*t*g*1.55;tr*=1.-clamp(al*.75,0.,.92);}}}
if(!cap){vec3 q=normalize(v);vec2 sp=vec2(atan(q.x,-q.z),q.y);col+=tr*(stars(sp*1.2+4.,46.)*1.2+stars(sp*1.1,90.)*.8+vec3(.05,.05,.09)*pow(fb(sp*5.+3.),2.)*1.4);}
c=1.-exp(-col*1.25);c+=vec3(1.,.5,.2)*.05*exp(-abs(p.y)*6.);`,
// ---- Aurora sobre as montanhas, com o lago ----
aurora:`float W=-.30;float mir=step(p.y,W);vec2 q=p;if(mir>.5){float d=W-p.y;q.y=W+d*1.12;q.x+=(n2(vec2(p.x*5.,p.y*60.-T*.5))-.5)*.05*(.2+d*2.);}
float y=q.y-W;c=mix(vec3(.03,.075,.12),vec3(.008,.014,.045),smoothstep(0.,1.1,y));if(mir<.5)c+=stars(p+5.,30.)*1.1+stars(p*1.2,56.)*.7;
vec3 au=vec3(0);for(int i=0;i<3;i++){float k=float(i);float b=.30+k*.17+.17*sin(q.x*(1.9+k*.5)+T*.11*(1.+k*.3)+k*2.1)+.13*(n2(vec2(q.x*2.2+k*9.,T*.09))-.5)*2.;float hgt=y-b;
float wx=q.x*(1.+.2*k)+hgt*.10+.12*sin(T*.13+q.x*3.+k);float ray=.35+.65*pow(n2(vec2(wx*15.+k*31.,T*.35)),1.4)+.35*n2(vec2(wx*42.,T*.8));
float I=smoothstep(-.035,.02,hgt)*exp(-max(hgt,0.)*(3.6+k*1.2))*ray*(.55+.6*n2(vec2(q.x*1.4-T*.10+k*4.,k)));
au+=I*mix(vec3(.16,1.,.48),mix(vec3(.15,.55,.75),vec3(.72,.2,.75),smoothstep(.2,.5,hgt)),smoothstep(.02,.38,hgt))*(1.-k*.18);}
c+=au*.95;float m1=.10+.17*fb(vec2(q.x*2.1+3.,1.))+.10*abs(fract(q.x*1.35+.2)-.5)+.03*fb(vec2(q.x*13.,4.));float m2=.03+.13*fb(vec2(q.x*3.4+9.,2.))+.02*n2(vec2(q.x*70.,1.));
if(y<m1){float sn=smoothstep(.45,.65,fb(vec2(q.x*9.+y*11.,y*20.)))*smoothstep(.05,.2,y);c=vec3(.012,.026,.045)+sn*vec3(.07,.15,.16)*(.6+.4*sin(T*.2))+vec3(.0,.03,.03)*smoothstep(.0,.16,y);}
if(y<m2)c=vec3(.004,.010,.016)+vec3(.0,.01,.01)*y;
if(mir>.5){c=c*.62*(1.-.6*smoothstep(0.,.8,W-p.y))+vec3(.004,.011,.018);}c*=1.-.35*smoothstep(-.5,-1.,p.y);`,
// ---- Fogueira ----
fogo:`float B0=-.27;c=mix(vec3(.030,.018,.022),vec3(.010,.011,.026),smoothstep(-.5,.8,p.y));c+=stars(p+8.,30.)*smoothstep(.1,.8,p.y)*.7;
float fl=.86+.14*n2(vec2(T*4.,1.));vec2 q=p-vec2(0,B0);c+=vec3(1.,.34,.08)*.34*fl*exp(-dot(q*vec2(1.,.8),q*vec2(1.,.8))*2.4);
if(p.y<-.36){float g=smoothstep(-.36,-.48,p.y);float gr=.55+.5*n2(p*vec2(24.,66.))+.2*n2(p*90.);c=mix(c,vec3(.20,.085,.032)*gr*fl*exp(-length((p-vec2(0,-.44))*vec2(1.05,2.3))*1.7)*2.1,g);}
float y=q.y,I=0.,H=0.;vec2 wr=vec2(fb(vec2(q.x*3.2,y*2.6-T*1.9))-.5,0.);
for(int i=0;i<9;i++){float k=float(i),s=(k-4.)/4.;float ht=(.92-.55*s*s)*(.62+.62*n2(vec2(T*1.25+k*7.3,k)));float yy=y/ht;if(yy<-.12||yy>1.)continue;float yp=max(yy,0.);
float cx=s*.30*(1.-.55*yp)+wr.x*.34*yp*(1.+yp)+.055*sin(T*2.3+k*2.+y*7.)*yp;float w=.135*pow(1.-yp,.75)*(.55+.9*sqrt(yp+.06)*(1.-yp*.35));float d=1.-abs(q.x-cx)/(w+.001);if(d>0.){I=max(I,d*(1.15-.55*yp));H+=d*(.55-.35*yp);}}
float n=fb(vec2(q.x*7.+wr.x*3.,y*4.2-T*2.6));I=clamp(I*(.62+.75*n)+H*.18,0.,1.35);I*=smoothstep(-.09,.06,y);
vec3 fc=vec3(pow(I,.85)*1.55,pow(I,1.9)*.92,pow(I,5.)*.34);fc*=.95;
for(int i=0;i<5;i++){float k=float(i);vec2 a=vec2(-.50,-.42),b=vec2(.40,-.24);if(i==1){a=vec2(.52,-.42);b=vec2(-.36,-.20);}if(i==2){a=vec2(-.30,-.50);b=vec2(.10,-.14);}if(i==3){a=vec2(.34,-.51);b=vec2(-.08,-.12);}if(i==4){a=vec2(-.42,-.475);b=vec2(.45,-.485);}
vec2 d=b-a;float t=clamp(dot(p-a,d)/dot(d,d),0.,1.);vec2 e=p-a-d*t;float R=.060-.012*t,ds=length(e);R*=.93+.10*n2(vec2(t*22.,k));if(ds<R){float s=dot(e,normalize(vec2(-d.y,d.x)))/R;float z=sqrt(max(0.,1.-s*s));float bk=fb(vec2(t*22.+k*3.,s*3.4+k*7.));float br=smoothstep(.15,.9,i==4?1.-abs(t-.5)*2.:t);
vec3 lg=mix(vec3(.17,.092,.048),vec3(.030,.024,.024),br)*(.4+.9*bk)*(.30+.8*z)*(1.+.9*fl*smoothstep(-.4,1.,s*sign(d.x)));float cr=fb(vec2(t*34.+k*5.,s*5.+k*2.));float em=smoothstep(.055,.0,abs(cr-.5))*br*(.55+.45*n2(vec2(t*9.+k,T*.8)));lg+=vec3(1.5,.40,.06)*em*z;lg+=vec3(.9,.16,.02)*br*z*.20*fl;c=lg;fc*=.45+.55*smoothstep(.0,.16,y);}}
c+=fc;c=1.-exp(-c*1.3);`};
FR.auroraBase=FR.aurora.replace('c+=au*.95;','');
FR.auroraMask=FR.aurora.replace('c=c*.62*(1.-.6*smoothstep(0.,.8,W-p.y))+vec3(.004,.011,.018);','')+'c=vec3((y>=m1&&mir<.5)?1.:0.);';
FR.fogoBase=FR.fogo.replace('float fl=.86+.14*n2(vec2(T*4.,1.));','float fl=.93;').replace('c+=fc;c=1.','c=1.');
FR.fogoChama=FR.fogo.replace('vec3 fc=vec3(pow(I,.85)*1.55,pow(I,1.9)*.92,pow(I,5.)*.34);fc*=.95;','vec3 fc=vec3(I/1.35);')+'c=fc;';
const PG={},TX={};let glOK=!!gl;
function tex(img,u){const t=gl.createTexture();gl.activeTexture(gl.TEXTURE0+u);gl.bindTexture(gl.TEXTURE_2D,t);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGB,gl.RGB,gl.UNSIGNED_BYTE,img);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.REPEAT);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR)}
if(gl){const b=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,b);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array([-1,-1,3,-1,-1,3]),gl.STATIC_DRAW);gl.enableVertexAttribArray(0);
  GLC.addEventListener('webglcontextlost',()=>{glOK=false})}
function prog(k){if(PG[k])return PG[k];const sh=(t,s)=>{const o=gl.createShader(t);gl.shaderSource(o,s);gl.compileShader(o);if(!gl.getShaderParameter(o,gl.COMPILE_STATUS))console.error(k,gl.getShaderInfoLog(o));return o};
  const p=gl.createProgram();gl.attachShader(p,sh(gl.VERTEX_SHADER,'attribute vec2 a;void main(){gl_Position=vec4(a,0,1);}'));gl.attachShader(p,sh(gl.FRAGMENT_SHADER,PRE+FR[k]+(k==='auroraMask'||k==='fogoChama'?'gl_FragColor=vec4(c,1);}':POS)));gl.bindAttribLocation(p,0,'a');gl.linkProgram(p);
  const u=n=>gl.getUniformLocation(p,n);return PG[k]={p,T:u('T'),S:u('S'),V:u('V'),A:u('A'),B:u('B')}}
function luz(g,k,t,S=[0,0,1],V=[0,0]){if(!glOK){g.fillStyle='#0a0c10';g.fillRect(0,0,360,360);return}
  const o=prog(k);gl.useProgram(o.p);gl.vertexAttribPointer(0,2,gl.FLOAT,false,0,0);gl.uniform1f(o.T,t);gl.uniform3fv(o.S,S);gl.uniform2fv(o.V,V);gl.uniform1i(o.A,0);gl.uniform1i(o.B,1);gl.viewport(0,0,360,360);gl.drawArrays(gl.TRIANGLES,0,3);g.drawImage(GLC,0,0)}
