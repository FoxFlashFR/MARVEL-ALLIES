# fabrique les programmes Vulkan : placement de l'interface (etape de geometrie, un par nombre de sorties) et panneaux (compteur, F12, succes)
import subprocess,struct,re
REGLE='''
layout(buffer_reference,std430,buffer_reference_align=16) readonly buffer Zones{uvec4 g[36];vec4 q;};
layout(buffer_reference,std430,buffer_reference_align=16) writeonly buffer Mesure{vec4 p[];};
layout(push_constant) uniform P{vec4 r;Zones z;Mesure m;uint deb;uint opt;};
// la meme regle que Etape() dans interface.inc. opt : 1 noter la position, 2 devant la boite de dialogue, 4 combat, 8 deja place par la fenetre, 16 tout au milieu
vec2 regle(vec2 a,vec2 b){vec2 c=(a+b)*.5;float d=0,Z=r.x,w=b.x-a.x,h=b.y-a.y;bool uni=r.z==1,menu=r.y==2,ph=(opt&2)!=0;int n=int(r.z)-1;if((opt&8)!=0)return vec2(0,1);
 int x=int(clamp(c.x*64,0,63)),y=int(clamp(c.y*36,0,35));uint k=(z.g[y][x/16]>>((x%16)*2))&3;vec4 q=ph?z.q:vec4(0);
 if(ph&&c.x>q.x-.03&&c.x<q.z+.03&&c.y>q.y-.05&&c.y<q.w+.05&&h<(q.w-q.y)*1.4+.06)d=0;
 else if(w>=.9){if(uni||(!menu&&h<(n==1?0.:.62)))Z=1;}
 else if(!menu&&(opt&4)!=0&&!ph){
  if(n==2)d=1;else if(n==3)d=c.x*2-1;else if(n==5)d=c.x<.08&&c.y>.58?-1:0;
  else if((c.x>.74&&c.y<.42)||(c.x>.8&&c.y>.8)||(c.x>.7&&c.y>.47&&c.y<.6))d=1;
  else if((c.x<.199&&c.y>.58&&n!=4)||(c.y>.26&&c.y<.52&&(c.x<.34||(n==4&&c.x<.45))))d=-1;
  else if(a.x<.02&&b.x<.72)d=-1;else if(b.x>.98&&a.x>.28)d=1;}
 else if(menu||(k==1&&!uni&&w<.45))d=0;
 else if(a.x<.02&&b.x<.72)d=-1;else if(b.x>.98&&a.x>.28)d=1;else if(h>.9)d=0;else if(w>.5&&b.x>.93&&a.x>.25)d=1;else if(w>.5&&a.x<.07&&b.x<.75)d=-1;
 else d=k==1?0:k==2?-1:k==3?1:c.x<.36?-1:c.x>.64?1:0;
 if((opt&16)!=0)d=0;return vec2(d,Z);}'''
def gs(n,ample):
    io=''.join(f'layout(location={i}) in vec4 i{i}[];' for i in range(n))+''.join(f'layout(location={i}) out vec4 o{i};' for i in range(30))
    cop=''.join(f'o{i}=i{i}[v];' for i in range(n)); pla=''.join(f'o{i}=i{i}[0]+e.x*(i{i}[1]-i{i}[0])+e.y*(i{i}[2]-i{i}[0]);' for i in range(n))
    s='#version 460\n#extension GL_EXT_buffer_reference:require\nlayout(triangles'+(',invocations=9' if ample else '')+') in;layout(triangle_strip,max_vertices='+('4' if ample else '3')+') out;in gl_PerVertex{vec4 gl_Position;}gl_in[];out gl_PerVertex{vec4 gl_Position;};'+io+REGLE
    s+='\nvoid main(){vec2 q[3];for(int v=0;v<3;++v){vec4 p=gl_in[v].gl_Position;q[v]=vec2(.5+.5*p.x/p.w,.5-.5*p.y/p.w);}vec2 a=min(min(q[0],q[1]),q[2]),b=max(max(q[0],q[1]),q[2]);float Z=r.x;if((opt&1)!=0'+('&&gl_InvocationID==0' if ample else '')+')for(int v=0;v<3;++v)m.p[deb+uint(gl_PrimitiveIDIn)*3+v]=gl_in[v].gl_Position;'
    if ample:
        s+='''float w=b.x-a.x,h=b.y-a.y;vec2 A=q[1]-q[0],B=q[2]-q[0];float dt=A.x*B.y-A.y*B.x;int N=gl_InvocationID;
 if(r.y!=2&&(opt&10)==0&&r.z==2&&a.x<.03&&b.x>.97&&w>=.95&&h>1.05&&abs(abs(dt)-w*h)<.002){if((gl_PrimitiveIDIn&1)!=0)return;float lb=w*.25,na=.5+(a.x-.5)*Z,nb=.5+(b.x-.5)*Z,ga=max(na,0),gb=max(1-nb,0);
  for(int j=0;j<4;++j){float u=(N+(j>>1))/9.0,f=u<4/9.0?1-u*9/4:u>5/9.0?(u*9-5)/4:0,X0=u<.5?a.x+lb*(1-f):b.x-lb*(1-f),Y0=(j&1)!=0?b.y:a.y,X=.5+(X0-.5)*Z+(u<.5?-ga:gb)*f*f;vec2 t=vec2(X0,Y0)-q[0],e=vec2(t.x*B.y-t.y*B.x,A.x*t.y-A.y*t.x)/dt;
   vec4 p0=gl_in[0].gl_Position,p1=gl_in[1].gl_Position,p2=gl_in[2].gl_Position,p=p0+e.x*(p1-p0)+e.y*(p2-p0);p.x=(X*2-1)*p.w;gl_Position=p;'''+pla+'''EmitVertex();}EndPrimitive();return;}
 if(r.w==1&&a.x<=.02&&b.x>=.98&&h>=.95){if(N>2)return;for(int j=0;j<3;++j){int v=N==0?j:2-j;vec4 p=gl_in[v].gl_Position;float x=p.x*Z;if(N==1)x=-2*Z*p.w-x;if(N==2)x=2*Z*p.w-x;p.x=x;gl_Position=p;'''+cop+'''EmitVertex();}EndPrimitive();return;}
 if(N>0)return;'''
    s+='vec2 dz=regle(a,b);for(int v=0;v<3;++v){vec4 p=gl_in[v].gl_Position;p.x=p.x*dz.y+dz.x*(1-dz.y)*p.w;gl_Position=p;'+cop+'EmitVertex();}EndPrimitive();}'
    return s
def nu(b,entree):
    t=subprocess.run(['spirv-dis','--raw-id','-'],input=b,capture_output=True).stdout.decode().split('\n'); st=[re.match(r'\s*OpMemberDecorate (%\d+) 0 BuiltIn Position',l) for l in t]; blocs={m[1] for m in st if m}; o=[]; tab={}; ptr={}; var={}
    for l in t:
        m=re.match(r'\s*(%\d+) = OpTypeArray (%\d+) (%\d+)',l)
        if m and m[2] in blocs: tab[m[1]]=m[3]
        m=re.match(r'\s*(%\d+) = OpTypePointer (\w+) (%\d+)',l)
        if m and (m[3] in blocs or m[3] in tab): ptr[m[1]]=m[3]
        m=re.match(r'\s*(%\d+) = OpVariable (%\d+) (\w+)',l)
        if m and m[2] in ptr: var[m[1]]=ptr[m[2]] in tab
    v4=[re.match(r'\s*(%\d+) = OpTypeVector (%\d+) 4',l) for l in t]; fl=[re.match(r'\s*(%\d+) = OpTypeFloat 32',l)[1] for l in t if re.match(r'\s*(%\d+) = OpTypeFloat 32',l)][0]; v4=[m[1] for m in v4 if m and m[2]==fl][0]; fait=False
    for l in t:
        m=re.match(r'\s*OpMemberDecorate (%\d+)',l)
        if (m and m[1] in blocs) or (re.match(r'\s*OpDecorate (%\d+) Block',l) and re.match(r'\s*OpDecorate (%\d+) Block',l)[1] in blocs):
            if not fait: fait=True; o+=[f'OpDecorate {v} BuiltIn Position' for v in var]
            continue
        m=re.match(r'\s*(%\d+) = OpTypeStruct',l)
        if m and m[1] in blocs: continue
        for b_ in blocs: l=re.sub(re.escape(b_)+r'(?!\d)',v4,l)
        m=re.match(r'(\s*%\d+ = OpAccessChain %\d+ )(%\d+)( .*)$',l)
        if m and m[2] in var:
            ix=m[3].split()
            if var[m[2]]: l=m[1]+m[2]+' '+' '.join(ix[:-1])
            else: r_=re.match(r'\s*(%\d+) = OpAccessChain (%\d+)',l); l=f'{r_[1]} = OpCopyObject {r_[2]} {m[2]}'
        o.append(l)
    # plus de pointeur en double : on garde le premier de chaque sorte
    vu={}; ren={}; o2=[]
    for l in o:
        m=re.match(r'\s*(%\d+) = OpTypePointer (\w+) (%\d+)',l)
        if m:
            k=(m[2],m[3])
            if k in vu: ren[m[1]]=vu[k]; continue
            vu[k]=m[1]
        for a,b_ in ren.items(): l=re.sub(re.escape(a)+r'(?!\d)',b_,l)
        o2.append(l)
    r=subprocess.run(['spirv-as','--preserve-numeric-ids','--target-env','vulkan1.3','-','-o','/tmp/nu.spv'],input='\n'.join(o2).encode(),capture_output=True)
    if r.returncode: open('/tmp/nu.txt','w').write('\n'.join(o2)); print(r.stderr.decode()); raise SystemExit(1)
    r=subprocess.run(['spirv-val','--target-env','vulkan1.3','/tmp/nu.spv'],capture_output=True)
    if r.returncode: open('/tmp/nu.txt','w').write('\n'.join(o2)); print(r.stdout.decode(),r.stderr.decode()); raise SystemExit(1)
    return open('/tmp/nu.spv','rb').read()
def comp(src,st):
    open(f'/tmp/s.{st}','w').write(src); r=subprocess.run(['glslangValidator','-V','--target-env','vulkan1.3','-g0','-o','/tmp/s.spv',f'/tmp/s.{st}'],capture_output=True,text=True)
    if r.returncode: print(r.stdout); raise SystemExit(1)
    subprocess.check_call(['spirv-opt','-O','--target-env=vulkan1.3','/tmp/s.spv','-o','/tmp/s2.spv']); subprocess.check_call(['spirv-val','--target-env','vulkan1.3','/tmp/s2.spv']); return open('/tmp/s2.spv','rb').read()
if __name__=='__main__':
  L=[nu(comp(gs(n,a),'geom'),1) for a in (0,1) for n in range(0,25)]
  L.append(comp('#version 460\nlayout(push_constant) uniform P{vec4 r;vec4 e;};layout(location=0) out vec2 u;void main(){vec2 q=vec2(gl_VertexIndex&1,gl_VertexIndex>>1);u=q*r.zw;gl_Position=vec4((r.xy+u)/e.xy*2-1,0,1);}','vert'))
  L.append(comp('#version 460\nlayout(push_constant) uniform P{vec4 r;vec4 e;};layout(set=0,binding=0,std430) readonly buffer B{uint px[];};layout(location=0) in vec2 u;layout(location=0) out vec4 c;void main(){ivec2 p=clamp(ivec2(floor(u)),ivec2(0),ivec2(r.zw)-1);uint v=px[p.y*int(r.z)+p.x];c=vec4((v>>16)&255,(v>>8)&255,v&255,v>>24)/255.;}','frag'))
  # decor des menus prolonge sur les cotes (les memes que dessous.inc)
  T="""#version 460
layout(push_constant) uniform P{float B;};layout(set=0,binding=0) uniform sampler2D a;layout(set=0,binding=1) uniform sampler2D b;layout(location=0) in vec2 u;layout(location=0) out vec4 o;
vec3 F(float e){float x=e/(1-2*B);if(u.x>.5)x=1-x;vec3 c=vec3(0);float w=0;for(int j=-3;j<=3;++j)for(int i=-3;i<=3;++i){float g=exp(-(i*i+j*j)*.13);c+=g*textureLod(b,vec2(x+i*1.25/80,u.y+j*1.25/45),0).rgb;w+=g;}return c/w;}
float N(vec2 p){return (fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453)-.5)/255;}
"""
  L.append(comp('#version 460\nlayout(push_constant) uniform P{float B;};layout(location=0) out vec2 u;void main(){int i=gl_VertexIndex;u=vec2(i&1,i>>1);gl_Position=vec4(u*2-1,0,1);}','vert'))
  L.append(comp('#version 460\nlayout(push_constant) uniform P{float B;};layout(location=0) out vec2 u;void main(){int id=gl_VertexIndex,n=id/6,k=id%6,i=k<3?k:(k==5?3:5-k);vec2 q=vec2(i&1,i>>1);u=vec2(n!=0?1-B+q.x*B:q.x*B,q.y);gl_Position=vec4(u*2-1,0,1);}','vert'))
  L.append(comp(T+'void main(){vec3 c=vec3(0);for(int y=0;y<8;++y)for(int x=0;x<8;++x)c+=textureLod(a,vec2(B+(1-2*B)*(u.x+(x-3.5)/8/80),u.y+(y-3.5)/8/45),0).rgb;o=vec4(c/64,1);}','frag'))
  L.append(comp(T+'void main(){float e=u.x<.5?B-u.x:u.x-1+B,k=clamp(e/B,0,1),x=u.x<.5?B+e:1-B-e,r=.4+14*k;vec2 W=vec2(textureSize(a,0));r*=W.x/2560;x=clamp(x,B+1/W.x,1-B-1/W.x);vec3 c=vec3(0);float w=0;for(int j=-3;j<=3;++j)for(int i=-3;i<=3;++i){float g=exp(-(i*i+j*j)*.16),q=clamp(x+i*r/W.x,B+.5/W.x,1-B-.5/W.x);c+=g*textureLod(a,vec2(q,u.y+j*r/W.y),0).rgb;w+=g;}c=mix(c/w,F(e),smoothstep(.0,.34,k))*(1-.38*smoothstep(.1,1,k));o=vec4(c+N(gl_FragCoord.xy),1);}','frag'))
  L.append(comp(T+'void main(){float e=u.x<.5?B-u.x:u.x-1+B,k=clamp(e/B,0,1);o=vec4(F(e)*(.62-.34*k)*(1-.55*exp(-e*170))+N(gl_FragCoord.xy),1);}','frag'))
  o=struct.pack('<I',len(L)); p=4+8*len(L)
  for b in L: o+=struct.pack('<II',p,len(b)); p+=len(b)
  open('vk.bin','wb').write(o+b''.join(L)); print(len(L),'programmes',p,'octets')
