// An irregular orb web. Segment endpoints are shared by radius and spiral.
// A catenary approximation gives a little extra slack to each capture thread.
#define SPOKES 35
#define RINGS 25
static inline float radiusK(int k){
    return .79f+1.08f*k+.061f*k*k;
}
static inline V webKnot(int i,int k){
    int j=(i+SPOKES)%SPOKES;
    float a=TAU*j/SPOKES;
    float r=radiusK(k);
    if(j){
        a+=.046f*sinf(3*a)+.026f*sinf(7*a)+.024f*(rand01(j*1321)-.5f)+.007f*sinf(.141f*r+j);
        r+=.81f*sinf(4*a+.23f*k)*smooth(0,8,r)+.014f*r*sinf(5*a-1.6f);
        r+=.24f*(rand01(k*731+j*31877)-.5f);
    }
    return v(sinf(a)*r,0,-cosf(a)*r);
}
typedef struct {
    V a,b;
    float length,slack,phase,bow,radius;
    int kind;
    U seed;
} Cable;
static inline V onCableAt(const Cable* c,float t,float now){
    V pt=blend(c->a,c->b,t);
    float u=4*t*(1-t);
    float x=pt[0],z=pt[2];
    float r=maxf(.001f,sqrtf(x*x+z*z));
    x+=u*c->bow*x/r;z+=u*c->bow*z/r;
    V p=webPoint(x,z,now);
    if(c->kind!=2)p[1]+=pt[1]+u*(-c->slack+.008f*sinf(c->phase+4*t+now*1.78f));
    return p;
}
static inline V onCable(const Cable* c,float t){return onCableAt(c,t,T);}
static inline V silkLight(V p,V tangent,float u,float phase,int kind){
    V toEye=norm(cam.p-p),h=norm(sun+toEye);
    float diff=fabsf(dot(tangent,h));
    float e=sat(dot(-toEye,sun)*.5f+.5f);
    float b=.41f+.381f*e+.21f*sinf(phase+u*.91f);
    float highlight=.205f+1.78f*gauss(diff*6.1f)+3.75f*gauss(diff*21);
    float wave=sinf(phase+u*6.69f+dot(p,sun))*.36f+sinf(phase*1.68f+u*26.31f)*.26f;
    float sparkle=7.6f*gauss((diff+.16f*wave)*29)*powf(sat(.48f+wave),4);
    float trans=powf(e,16)*(.197f+.316f*kind);
    V pearl=blend(v(.449f,.89f,1.19f),v(1.16f,.907f,.62f),powf(e,5.87f));
    float access=lightAccess(p);
    V lit=pearl*(.31f+.34f*b+trans*access+.24f*wave)+blend(skyTint,sunTint,.48f+.49f*sq(e))*((highlight+sparkle)*(.16f+.55f*b)*access);
    float fiber=.84f+.21f*sinf(phase*1.7f+u*2.9f)+.134f*cosf(phase*4.f+u*17.2f);
    float shade=1-.25f*sat((p[2]+25)*.019f);
    return lit*(shade*fiber);
}
static void makeSilk(Surface* s,const Cable* c){
    V a=onCable(c,0),b=onCable(c,1),dir=norm(b-a);
    V t0=perp(dir),t1=cross(dir,t0);
    float phase=c->phase,r=c->radius;
    float dist0=dist(a,cam.p);
    float size=cam.focal*r/(maxf(1,dist0)*filmScale);
    int count=maxi(2,ceilf(c->length*clamp(size*8.91f,3.65f,22)));
    V last=a,light=silkLight(a,dir,0,phase,c->kind);
    V p0=ZERO,p1=ZERO;
    float r0=r;
    for(int i=0;i<=count;i++){
        float f=(float)i/count,u=c->length*f;
        V next=onCable(c,f);
        float rad=r*(.956f+.057f*sinf(19.3f*u+phase)+.09f*sinf(72*u+phase));
        V tangent=i?norm(next-last):dir;
        V color=silkLight(next,tangent,u,phase,c->kind);
        if(i)hair(s,last,next,r0,rad,light*.70f,color*.70f,.85f);
        if(size>.187f){
            float twist=36.f*u+phase;
            V spin=(t0*sinf(twist)+t1*cosf(twist))*rad;
            V q0=next+spin*.9f,q1=next-spin*1.19f;
            if(i){
                hair(s,p0,q0,r*.243f,r*.225f,light*1.8f,color*1.68f,.67f);
                hair(s,p1,q1,r*.19f,r*.19f,light*.32f,color*.4f,.62f);
            }
            p0=q0;p1=q1;
        }
        r0=rad;last=next;light=color;
    }
    U seed=c->seed+9122U;
    int fibers=(int)(c->length*(c->kind==2?1.8f:.26f)+.65f);
    if(size>.18f)LOOP(k,fibers){
        float start=ran(&seed,0,.82f),end=minf(1,start+ran(&seed,.02f,.7f)/c->length);
        V axis=rot(t0,dir,ran(&seed,0,TAU));float w=ran(&seed,.008f,.093f);
        V old=onCable(c,start);
        for(int j=1;j<=6;j++){
            float u=j/6.f;V p=onCable(c,mix(start,end,u))+axis*(w*sinf(PI*u));
            hair(s,old,p,.0013f,.001f,light,light,.58f);old=p;
        }
    }
}
// A large lens of water held at the far edge of the hub. The last pulse
// pulls the silk away fast enough to lose this drop.
static V lensKnot(void){return webKnot(16,2);}
static void suspendedLens(Surface* s){
    const float releaseTime=24.935f;
    float dt=T-releaseTime;
    if(dt>1.15f)return;
    V point=lensKnot(),axis=norm(webKnot(17,2)-point);
    V p=webPoint(point[0],point[2],minf(T,releaseTime));
    V off=v(0,-.102f,0);
    if(dt>0){
        V launch=v(-3.65f,11.34f,-8.08f);
        p+=launch*dt-Y*(19.86f*sq(dt));
    }
    float wobble=dt>0?.037f*cosf(61.51f*dt)*expf(-6.48f*dt):0;
    liquid(s,p+off,.494f,axis,dt>0?ZERO:-off,dt>0?0:.008f,1.21f,wobble);
}
static void beads(Surface* s,const Cable* c){
    U seed=c->seed+964133U;
    float rBase=c->kind==0?.067f:.052f;
    if(c->kind==2)rBase=.04f;
    float abundance=ran(&seed,.58f,1.63f);
    float d=ran(&seed,.04f,.27f);
    // Larger beads formed where smaller drops have coalesced.
    const int stations[][2]={{0,19},{34,16},{1,13},{34,10},{0,9},{34,5}};
    const float xx[]={1.95f,-2.69f,5.54f,-2.37f,1.82f,-.95f};
    const float radii[]={.691f,.54f,.38f,.43f,.37f,.268f};
    float clearAt=-4,clearWidth=0;
    if(!c->kind)LOOP(ix,ARRAY_LEN(xx)){
        if(c->seed!=183713U+stations[ix][0]*73213U+stations[ix][1]*3713U+731812)continue;
        float u=sat((xx[ix]-c->a[0])/(c->b[0]-c->a[0]));
        float r=radii[ix];
        V p=onCable(c,u),off=-Y*(r*.205f);
        V dir=norm(onCable(c,u+.001f)-onCable(c,u-.001f));
        droplet(s,p+off,r,dir,-off,c->radius,1);
        clearAt=u*c->length;clearWidth=r*1.04f;
    }
    int no=0;
    while(d<c->length-.028f&&no<950){
        float chance=rnd(&seed);
        float r=rBase*(.19f+powf(rnd(&seed),2.63f)*1.07f)*abundance;
        if(chance<.086f)r=ran(&seed,.092f,.183f)*abundance;
        if(chance<.020f)r=ran(&seed,.188f,.327f)*abundance;
        if(chance<.0031f)r=ran(&seed,.34f,.563f)*abundance;
        if(c->kind==2)r=minf(r,.112f);
        r=minf(r,(c->length-d)*.76f);
        float bright=ran(&seed,.15f,1.3f);
        float gap=ran(&seed,.01f,.132f)+cub(rnd(&seed))*(c->kind==0?.47f:.71f);
        float u=(d+r)/c->length;
        if(r>0)r*=mix(.49f,1.f,smooth(1.4f,19.f,len(c->a)));
        if(c->kind==1&&len(c->a)<1.1f)r*=.22f;
        float turn=ran(&seed,0,TAU);
        if(u<1&&r>.007f&&fabsf(u*c->length-clearAt)>clearWidth+r&&
                len2(blend(c->a,c->b,u)-lensKnot())>sq(.531f+r)){
            V center=onCable(c,u);
            float z=dot(center-cam.p,cam.f);
            if(z>0&&z<150){
                V axis=norm(onCable(c,u+.007f)-onCable(c,u-.007f));
                V down=norm(cross(axis,cross(-Y,axis)));
                float extra=.105f*sinf(6*T+turn)*attack(T);
                V off=rot(down,axis,.51f*sinf(turn)+extra)*(r*(.15f+.14f*sinf(turn+1)+r*.29f));
                float onset=15.37f+rand01(seed+134)*.95f;
                float spray=rand01(seed+3649);
                if(spray<.57f)onset=20.44f+rand01(seed+101)*.76f;
                if(spray<.31f)onset=25.05f+rand01(seed+276)*.68f;
                float dt=T-onset;
                bool loose=rand01(seed+6812)<.184f&&c->kind!=2&&r>.044f&&mix(c->a[2],c->b[2],u)>-10&&fabsf(mix(c->a[0],c->b[0],u))<24;
                if(loose&&dt>0){
                    if(dt<2.1f){
                        float speed=rand01(seed+7126);
                        V flight=v(sinf(turn)*11*dt,(12.7f+10.3f*speed)*dt-25.2f*dt*dt,cosf(turn)*8.1f*dt);
                        V origin=onCableAt(c,u,onset);
                        droplet(s,origin+off+flight,r,axis,ZERO,0,bright);
                    }
                }else{
                    droplet(s,center+off,r,axis,-off,c->radius,bright);
                }
            }
        }
        no++;
        d+=2*r+gap;
    }
}
static Cable cableBuild(V a,V b,float radius,int kind,U key){
    float length=dist(a,b);
    U seed=hash(key);
    float slack=ran(&seed,.008f,.045f)*length*(kind==0?1:.34f);
    float phase=ran(&seed,0,TAU);
    float bow=ran(&seed,-.065f,.027f)*length*(kind==0?1:.065f);
    if(kind==2)slack=bow=0;
    Cable c={a,b,length,slack,phase,bow,radius,kind,key};
    return c;
}
static void tether(Surface* s,V a,V b,float radius,int kind,U key,int pass){
    Cable c=cableBuild(a,b,radius,kind,key);
    float length=c.length;
    V mid=onCable(&c,.5f);
    if(!pass&&quality>=2&&len2(mid-cam.p)<sq(22.f+length)){
        int segments=maxi(1,(int)(2.88f*length+.8f));
        V p=onCable(&c,0);
        for(int i=1;i<=segments;i++){
            V q=onCable(&c,(float)i/segments);
            addFilament(p,q,radius,radius,0);p=q;
        }
    }
    V look=local(&cam,mid-cam.p);float r=length*.69f+1.27f;
    if(look[2]<-r||fabsf(look[0])>look[2]*.9f+r*1.45f||fabsf(look[1])>look[2]*.55f+r*1.25f)return;
    if(pass==0)makeSilk(s,&c);else beads(s,&c);
}
static void hub(Surface* s){
    U seed=973133;
    V prev=v(.18f,0,0);
    for(int ix=0;ix<241;ix++){
        float u=ix/240.f;
        float theta=ix*.302f;
        float rad=.31f+1.51f*u+.24f*sinf(theta*2.15f+1.43f)*u+.11f*sym(&seed);
        V p=v(cosf(theta)*rad,.007f*sinf(theta)+sym(&seed)*.017f,sinf(theta)*rad);
        float radius=ran(&seed,.0028f,.0067f);
        if(rnd(&seed)>.049f)tether(s,prev,p,radius,0,hash(seed),0);
        prev=p;
    }
    LOOP(i,37){
        float phi=ran(&seed,0,TAU),a=ran(&seed,1,3.6f);
        float r1=ran(&seed,.47f,1.75f),r2=ran(&seed,.39f,1.47f);
        V p=v(cosf(phi)*r1,0,sinf(phi)*r1),q=v(cosf(phi+a)*r2,0,sinf(phi+a)*r2);
        tether(s,p,q,ran(&seed,.0025f,.006f),0,hash(seed),0);
    }
}
static void landing(Surface* s){
    float time=T-7.22f;
    if(time<-.71f)return;
    V p=webKnot(5,7);
    V knot=webPoint(p[0],p[2],T);
    V axis=norm(webKnot(6,7)-p);
    float radius=.538f;
    if(time<=0){
        V pos=knot+v(time*.98f,-20.1f*time-9.64f*time*time-.03f,time*.36f);
        liquid(s,pos,radius,axis,ZERO,0,1.23f,.048f+.013f*sinf(time*23));
    }else{
        V off=Y*(-.082f+.079f*expf(-6.1f*time)*cosf(57.3f*time));
        float impulse=-.196f*expf(-6.91f*time)*sinf(time*46.13f);
        liquid(s,knot+off,radius*.984f,axis,-off,.007f,1.24f,impulse);
        if(time>1.89f)return;
        V start=webPoint(p[0],p[2],7.22f);
        U key=7218992;
        LOOP(i,14){
            float theta=ran(&key,0,TAU),vel=ran(&key,2,8);
            float h=ran(&key,5.5f,13.8f);
            V d=v(cosf(theta)*vel,h,sinf(theta)*vel);
            V q=start+d*time-Y*(23.f*sq(time));
            float r=ran(&key,.014f,.074f);
            droplet(s,q,r,axis,ZERO,0,1);
        }
    }
}
static void weave(Surface* s){
    hub(s);
    for(int pass=0;pass<2;pass++){
        if(pass){
            if(numLines>0)partitionLines(0,numLines,0);
            suspendedLens(s);
            landing(s);
        }
        for(int i=0;i<SPOKES;i++){
            for(int k=0;k<=RINGS;k++){
                V a=webKnot(i,k),b=webKnot(i+1,k);
                U seed=183713U+(i*73213U+k*3713U);
                V inside=k?webKnot(i,k-1):v((rand01(seed+79)-.5f)*.49f,0,(rand01(seed+180)-.5f)*.49f);
                float rad=i?.0089f+.0024f*rand01(i*73):.015f;
                tether(s,inside,a,rad,i?1:2,seed,pass);
                if(k==0||(k<2&&i%3)||rand01(seed+401)<.013f)continue;
                float r=.0061f+.0028f*rand01(seed+17);
                if(k%6==2)r*=1.25f;
                tether(s,a,b,r,0,seed+731812,pass);
                if(!pass&&k>3&&rand01(seed+88)<.105f)
                    tether(s,blend(inside,a,.88f),blend(a,b,.13f),.0037f,0,seed+4002,pass);
            }
        }
    }
}
