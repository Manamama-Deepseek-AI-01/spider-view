// The shoulder, wrist and tip describe a flexible span. The chord rotates
// about it, with the outer primaries lagging at each change of direction.
typedef struct {V o,span,flex,tangent,chord,twist;float len,sgn,side,phase;int tail;} Fan;
enum FlightTract { PRIMARY, SECONDARY, COVERT, LESSER, TAIL };
static inline Fan wingPose(float phase,float sign){
    V base=bodyPos(10.9f,-2.93f,sign*5.17f);
    float a=phase+sign*.047f*sinf(2.1f*T);
    float c=cosf(a),b=sinf(a);
    float bank=sign*brd.bank;
    float angle=.208f+.611f*c+bank*.61f;
    float sweep=.196f+.584f*cosf(a-.21f)-.055f*cosf(2*a)-.163f*(1-brd.hover);
    V axis=brd.S*sign;
    V away=-brd.F;
    V n=norm((axis*cosf(sweep)+away*sinf(sweep))*cosf(angle)+Y*sinf(angle));
    float outer=.36f+.64f*brd.hover;
    float a2=a-.36f*outer;
    float angle2=.196f+.646f*cosf(a2)+bank*.91f;
    float sweep2=.19f+.64f*cosf(a2-.19f)-.081f*cosf(2*a2)-.141f*(1-brd.hover);
    V n2=norm((axis*cosf(sweep2)+away*sinf(sweep2))*cosf(angle2)+Y*sinf(angle2));
    float pitch=.853f+.561f*b+.139f*cosf(2*a);
    V h=norm(away*cosf(pitch)-Y*sinf(pitch));
    V root=norm(axis*.935f+away*.11f+Y*(.21f+.33f*c));
    return (Fan){.o=base,.span=n,.flex=n2,.tangent=root,.chord=h,.twist=v(.45f*b,0,0),.len=47,
        .sgn=sign,.side=sign,.phase=phase,.tail=0};
}
static inline Fan tailPose(){
    float angle=brd.lean-.277f+.105f*sinf(T*2.64f)+.034f*cosf(brd.phase-.84f);
    V d=norm(-brd.F*cosf(angle)-Y*sinf(angle));
    V n=norm(-brd.F*cosf(angle-.15f)-Y*sinf(angle-.15f));
    return (Fan){.o=bodyPos(21.f,-.91f,0),.span=d,.flex=n,.tangent=brd.D,.chord=brd.S,
        .twist=ZERO,.len=30,.sgn=1,.side=0,.phase=brd.phase,.tail=1};
}
static inline V fanPoint(const Fan* f,V pt){
    float x=pt[0],u=sat(x/f->len);
    V q=blend(f->span,f->flex,sq(u));
    q=blend(f->tangent,q,.33f+.67f*smooth(0,.43f,u));
    q=norm(q);
    V e=norm(f->chord-q*dot(q,f->chord));
    V n=norm(cross(q,e))*f->sgn;
    float angle=f->twist[0]*(u-.28f);
    V width=e*cosf(angle)+n*sinf(angle);
    V normal=n*cosf(angle)-e*sinf(angle);
    return f->o+q*x+width*pt[1]+normal*pt[2];
}
static inline V flightColor(V pixel,V n,V dir,float u,float t,float tone,int type,U seed){
    V eye=norm(cam.p-pixel);
    V skyKey=norm(v(-.41f,.789f,-.605f));
    if(dot(eye,n)<0)n=-n;
    float edge=1-sat(dot(eye,n));
    float angle=sat(dot(n,skyKey)*.72f+.28f);
    float back=sat(dot(n,-sun));
    float hi=sat(dot(n,sun));
    float spec=powf(sat(dot(n,norm(eye+skyKey))),17);
    float irid=.21f+.66f*sq(sat(dot(n,norm(eye+Y))))+.21f*angle;
    float shade=.076f+.408f*angle+.367f*hi+.197f*spec+.08f*sq(edge);
    float rim=powf(fabsf(t),5);
    V base=blend(v(.031f,.026f,.032f),v(.112f,.084f,.07f),tone);
    float spread=sat(1.09f-fabsf(t));
    if(type==TAIL){
        base=blend(v(.028f,.035f,.054f),v(.075f,.161f,.117f),.81f*irid*smooth(.96f,.61f,u));
        shade*=1.28f;
    }
    if(type==COVERT||type==LESSER){
        V bronze=blend(v(.012f,.102f,.073f),v(.181f,.194f,.051f),tone);
        base=blend(base,bronze,sat(.31f+.77f*irid));
        shade*=1.13f;
    }
    float streak=powf(sat(1-fabsf(dot(norm(eye+sun),dir))),7);
    float rachis=gauss(t*21);
    float light=(.71f+.29f*sinf(PI*u))*(.78f+.22f*spread);
    V c=base*(shade*light*(.73f+.56f*tone));
    c+=v(.19f,.209f,.231f)*(spec*.34f+edge*.016f);
    c+=sunTint*(.13f*sq(hi)+.081f*streak*hi);
    float transmission=(.003f+.081f*sq(back)+.014f*sat(-dot(sun,eye)))*(.43f+.67f*u);
    if(type==COVERT||type==LESSER){
        transmission*=.39f;
        c*=.77f+.41f*irid;
        c+=v(.017f,.067f,.046f)*(sq(irid)*light*(1-fabsf(t)));
    }
    c+=v(1,.693f,.419f)*transmission*(.67f+rim*.79f);
    if(type==PRIMARY||type==SECONDARY){
        c*=.67f+.33f*smooth(.15f,.73f,u);
        c*=1-.24f*gauss((fabsf(t)-.82f)*7.f);
    }
    c+=sunTint*(.009f*rim+.022f*rachis+.11f*rim*hi);
    c*=.88f+.24f*rand01(seed);
    return c;
}
typedef struct {V root,tip,across,axis;float w,bend,lift,curl,twist,power,tipAt;int kind;} FlightFeather;
static inline float widthAt(const FlightFeather* m,float u){
    float full=smooth(.018f,m->power,u);
    float end=sqrtf(maxf(.000012f,1-sq(sat((u-m->tipAt)/(1-m->tipAt)))));
    return (.16f+.84f*full)*end*m->w;
}
static inline V remexPoint(const FlightFeather* m,float u,float across){
    float width=widthAt(m,u);
    float x=across*width;
    float arch=4*u*(1-u);
    float shape=m->kind==PRIMARY||m->kind==SECONDARY?(.95f+.23f*across):1;
    V p=blend(m->root,m->tip,u)+m->across*(x*shape+m->bend*arch);
    p[2]+=m->lift*arch+m->curl*sq(across)*width+m->twist*x*(u-.52f);
    return p;
}
static void flightFeather(Surface* s,const Fan* fan,V start,V end,float wid,float bend,int type,U key,int detail){
    U seed=hash(key);
    float lift=ran(&seed,-.19f,.33f);
    float curl=ran(&seed,-.24f,-.08f),twist=ran(&seed,-.23f,.28f);
    V diff=end-start;V axis=norm(diff);
    V across=norm(v(-axis[1],axis[0],0));
    float tone=ran(&seed,.16f,.86f);
    float tipAt=type==PRIMARY?ran(&seed,.762f,.916f):.851f;
    if(type==LESSER||type==COVERT)tipAt=.73f;
    FlightFeather m={start,end,across,axis,wid,bend,lift,curl,twist,type==PRIMARY?.26f:.42f,tipAt,type};
    int n=detail?27:13,k=detail?10:4;
    if(type==COVERT||type==LESSER)n=detail?13:8;
    if(type==TAIL)n=36;
    V savedP[16],savedC[16];V old=ZERO,oldC=ZERO;
    for(int i=0;i<=n;i++){
        float u=i/(float)n;
        if(u>.7f)u=.7f+.30f*(1-sq((1-u)/.3f));
        V center=fanPoint(fan,remexPoint(&m,u,0));
        V chord=norm(fanPoint(fan,remexPoint(&m,u,1))-fanPoint(fan,remexPoint(&m,u,-1)));
        V dir=norm(fanPoint(fan,remexPoint(&m,u+.006f,0))-fanPoint(fan,remexPoint(&m,u-.006f,0)));
        V normal=norm(cross(dir,chord));
        V leftP=ZERO,leftC=ZERO;
        for(int j=0;j<=k;j++){
            float t=j*(2.f/k)-1;
            float notch=(j==0||j==k)?.047f*rand01(key*4823U+i*371U+j):0;
            V spot=fanPoint(fan,remexPoint(&m,u,t*(1-notch)));
            V adj=norm(normal-chord*(curl*2*t));
            V color=flightColor(spot,adj,dir,u,t,tone,type,key*313+i*94+j);
            V px=project(&s->eye,spot);
            if(i&&j)quad2(s,savedP[j-1],savedP[j],px,leftP,savedC[j-1],savedC[j],color,leftC);
            if(j){savedP[j-1]=leftP;savedC[j-1]=leftC;}
            leftP=px;leftC=color;
        }
        savedP[k]=leftP;savedC[k]=leftC;
        V color=flightColor(center,normal,dir,u,0,tone,type,key*13+i);
        if(i&&detail)hair(s,old,center,.057f*(1-u)+.011f,.051f*(1-u)+.01f,oldC,color,.85f);
        old=center;oldC=color;
    }
    if(detail>1){
        float total=dist(start,end);
        int barbs=mini(244,total*11);
        for(int j=0;j<barbs;j++){
            float u=ran(&seed,.21f,1.f),sign=(j&1)?1:-1;
            float w=widthAt(&m,u);
            float a=u-ran(&seed,1,2.04f)*w/total;
            V p0=fanPoint(fan,remexPoint(&m,a,.02f*sign));
            V p1=fanPoint(fan,remexPoint(&m,u,sign*ran(&seed,.924f,1.065f)));
            V p=fanPoint(fan,remexPoint(&m,(a+u)*.5f,sign*.65f));
            V dir=norm(p1-p0);
            V n=norm(cross(dir,p-p0));
            V c=flightColor(p,n,dir,u,.6f*sign,tone,type,key+j)*ran(&seed,.23f,1.46f);
            hair(s,p0,p,.014f,.015f,c*.7f,c,.65f);hair(s,p,p1,.015f,.0019f,c,c*.66f,.68f);
        }
    }
}
static void tail(Surface* s){
    Fan pose=tailPose();
    float spread=.84f+.42f*gate(14.83f,15.53f,16.7f,18.3f,T)+.24f*gate(20,20.73f,22.25f,23.56f,T)+.08f*sinf(T*4.19f);
    for(int j=0;j<10;j++){
        float side=(j-4.5f)/4.5f;
        float shift=fabsf(side);
        float length=25.45f+9.28f*sq(shift)+.51f*sinf(j*3.41f);
        V p=v(1,side*3.09f,1.14f*shift);
        V q=v(length,side*9.43f*spread,.41f*shift+.42f*cosf(j*2.86f));
        flightFeather(s,&pose,p,q,2.47f,-side*.47f,TAIL,j*9241U+2,quality>0?2:1);
    }
}
static inline V leadingEdgeLocal(float u,float t){
    float x=-2.4f+34.f*u;
    float w=2.49f*(1-.47f*u)*smooth(1.02f,.48f,u);
    float y=.43f-1.93f*smooth(0,.53f,u)+.49f*smooth(.56f,1,u);
    float z=1.34f+.13f*sinf(PI*u)-1.12f*smooth(.51f,1,u);
    return v(x,y+w*cosf(t),z+w*1.06f*sinf(t));
}
static void leadingEdge(Surface* s,Fan* f,int detail){
    int n=detail>0?38:21,around=detail>0?19:12;
    V savedP[32],savedC[32];
    for(int j=0;j<=n;j++){
        float u=j/(float)n;
        V leftP=ZERO,leftC=ZERO;
        for(int k=0;k<=around;k++){
            float t=k*TAU/around;
            V p=fanPoint(f,leadingEdgeLocal(u,t));
            V axis=norm(fanPoint(f,leadingEdgeLocal(u+.01f,t))-p);
            V tangent=norm(fanPoint(f,leadingEdgeLocal(u,t+.05f))-p);
            V normal=norm(cross(tangent,axis))*f->sgn;
            V px=project(&s->eye,p);
            float back=sat(dot(normal,sun));
            float fill=sat(dot(normal,norm(v(-.5f,.8f,-.6f))));
            float variation=noise2(u*42,t*2);
            V color=blend(v(.011f,.034f,.023f),v(.118f,.213f,.079f),variation)*(.21f+.67f*fill+.38f*back);
            color=blend(color,v(.038f,.031f,.028f),smooth(.16f,.73f,u));
            color+=sunTint*((.026f+.16f*back)*sq(1-sat(dot(normal,norm(cam.p-p)))));
            if(j&&k)quad2(s,savedP[k-1],savedP[k],px,leftP,savedC[k-1],savedC[k],color,leftC);
            if(k){savedP[k-1]=leftP;savedC[k-1]=leftC;}
            leftP=px;leftC=color;
        }
        savedP[around]=leftP;savedC[around]=leftC;
    }
    if(detail){
        U seed=89661;
        LOOP(j,202){
            float u=ran(&seed,.03f,.706f),phi=ran(&seed,-PI,PI);
            V root=leadingEdgeLocal(u,phi);
            float radius=ran(&seed,.23f,.75f);
            V end=leadingEdgeLocal(u+.079f,phi+ran(&seed,-.39f,.39f));
            end+=v(0,cosf(phi),sinf(phi))*ran(&seed,.18f,.37f);
            flightFeather(s,f,root,end,radius,-.03f,LESSER,j*376U,0);
        }
    }
}
// Skin and inner coverts fill the triangle between the wrist and the
// leading edge. On stroke reversal this is seen nearly edge-on.
static void wingRoot(Surface* s,Fan* frame,int detail){
    const int n=26,m=11;
    V prevP[12],prevC[12];
    for(int j=0;j<=n;j++){
        float u=j/(float)n,x=.03f+28.23f*u;
        V lead=leadingEdgeLocal((x+2.4f)/34,0);
        float w=8.07f-5.44f*smooth(.37f,1,u);
        V lastP=ZERO,lastC=ZERO;
        for(int k=0;k<=m;k++){
            float y=k/(float)m;
            V spot=v(x,mix(lead[1]-.83f,w,y),.65f+.24f*u-.32f*y);
            V px=project(&s->eye,fanPoint(frame,spot));
            float shade=.46f+.33f*noise2(14*u,3*y)+.11f*sinf(76*u+3*y);
            V color=blend(v(.029f,.061f,.033f),v(.079f,.046f,.027f),y)*shade;
            if(j&&k)quad2(s,prevP[k-1],prevP[k],px,lastP,prevC[k-1],prevC[k],color,lastC);
            if(k){prevP[k-1]=lastP;prevC[k-1]=lastC;}
            lastP=px;lastC=color;
        }
        prevP[m]=lastP;prevC[m]=lastC;
    }
    if(detail>0){
        U seed=104391U;
        LOOP(i,22){
            float u=i/21.f;
            float x=1.54f+22.43f*u+sym(&seed)*.23f;
            V lead=leadingEdgeLocal((x+2.4f)/34,0);
            float width=ran(&seed,.91f,1.41f);
            float length=ran(&seed,4.12f,6.37f);
            V root=v(x,lead[1]-.92f,1.816f-.13f*u);
            V tip=v(x+length*(.36f+.85f*u),lead[1]+length*(.92f-.39f*u),
                    2.38f+.26f*sym(&seed)-.87f*u);
            flightFeather(s,frame,root,tip,width,-.14f,LESSER,3581U*i,0);
        }
    }
}
static void wing(Surface* s,float phase,int side,int detail){
    Fan pose=wingPose(phase,side);
    wingRoot(s,&pose,detail);
    leadingEdge(s,&pose,detail);
    const V tips[]={ {46.89f,1.48f,0}, {47.64f,3.26f,.19f}, {45.16f,5.52f,.41f}, {42.03f,7.47f,.62f},
        {38.49f,9.4f,.83f},{34.18f,10.9f,1.05f},{30.16f,12.38f,1.28f},{25.67f,13.46f,1.39f},
        {21.82f,14.11f,1.52f},{18.15f,14.32f,1.61f}};
    LOOP(j,10){
        float t=j/9.f;
        V p=v(15.63f-6.93f*t,-1.54f+4.82f*t,1.37f*t);
        float w=mix(1.27f,2.29f,smooth(0,6,j));
        flightFeather(s,&pose,p,tips[j],w,-1.26f+.85f*t,PRIMARY,5613U+j*523U,detail);
    }
    LOOP(j,7){
        float t=j/6.f;
        V p=v(1.28f+8.07f*t,.016f+1.1f*t,1.86f+.13f*t);
        V q=v(-1.07f+15.98f*t,10.65f+3.87f*sinf(t*1.61f),1.73f+.26f*t);
        flightFeather(s,&pose,p,q,2.18f,-.57f,SECONDARY,717U+j*887U,detail);
    }
    for(int layer=0;layer<3;layer++){
        int num=layer==0?13:11;
        for(int j=0;j<num;j++){
            float t=(float)j/(num-1);
            float x=17.1f*t,y=1.28f-1.97f*t;
            float a=1-.23f*layer;
            float z=1.91f+.56f*layer;
            V p=v(.817f+x*.9f,y-.93f,z*.65f);
            V q=v(x+.28f+12.43f*sq(t)*a,(y+9.39f*a-6.8f*t*t),z-(1.67f+.34f*layer)*t*t);
            q[1]+=rand01(j+layer*29)*.493f;
            flightFeather(s,&pose,p,q,1.54f-.13f*layer,-.38f,layer?LESSER:COVERT,j*1181U+layer*77U,detail>1?1:0);
        }
    }
}
