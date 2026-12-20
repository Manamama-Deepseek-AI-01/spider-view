// Spider anatomy, gait, and chitin. Articulate the long front legs by solving
// the two joint planes outward from the planted terminal claws.
static V elbow(V a,V b,float ab,float bc,V pole){
    V f=norm(b-a);float d=dist(b,a);float l=(sq(ab)-sq(bc)+sq(d))/(2*maxf(d,.001f));
    V outward=norm(pole-f*dot(pole,f));
    return a+f*l+outward*sqrtf(maxf(0,sq(ab)-sq(l)));
}
static inline V bodyPoint(float z,float side,int pair){
    if(!pair)return guide(z,T);
    V goal=v(side*(1.95f+.97f*smooth(-23,-33,z)),0,z);
    float near=1e6f,uBest=0;Cable best={0};
    for(int i=0;i<SPOKES;i++){
        for(int k=1;k<=RINGS;k++){
            if(radiusK(k)>len(goal)+6)break;
            V a=webKnot(i,k),b=webKnot(i+1,k),c=webKnot(i,k-1);
            U seed=183713U+i*73213U+k*3713U;
            for(int l=0;l<2;l++){
                if(!l&&(rand01(seed+401)<.013f||k<2))continue;
                if(l&&i==0)continue;
                V dir=(l?c:b)-a;
                float u=sat(dot(dir,goal-a)/len2(dir));
                V p=a+dir*u;
                float m=len2(p-goal)+sq(maxf(0,1.3f-fabsf(p[0])))*3.5f;
                if(m<near){
                    near=m;uBest=l?1-u:u;
                    best=l?cableBuild(c,a,.009f,1,seed):cableBuild(a,b,.006f,0,seed+731812);
                }
            }
        }
    }
    return onCable(&best,uBest);
}
static V tarsusTarget(float side,int pair,float* lift){
    float d=walkDistance(T),stride=4.6f;
    float phase=gaitPhase(side,pair);
    float u=d/stride+phase,j=floorf(u),t=fract(u);
    float z=stepZ((j-phase)*stride,pair);
    float a=sat((t-.595f)/.405f);
    V p=bodyPoint(z,side,pair);
    if(a>0)p=blend(p,bodyPoint(z+stride,side,pair),ramp(0,1,a));
    float swing=sq(sinf(a*PI))*(pair?.87f:1.20f);
    float at=restAt(side,pair);
    float rest=ramp(at,at+.63f,T);
    float x=side*(pair?2.72f:.93f);
    float end=pair?-2.2f:(side>0?.2f:1.43f);
    if(!pair){x*=1.13f;}
    V fixed=webPoint(x,end,T);
    if(!pair){
        int spoke=side>0?13:21;
        V m=webKnot(spoke,1)*.90f;
        fixed=webPoint(m[0],m[2],T);
    }else fixed=bodyPoint(end,side,1);
    p=blend(p,fixed,rest);
    float reach=sinf(PI*rest);
    swing=swing*(1-rest)+reach*.84f;
    if(!pair){
        float check=side<0?gate(11.7f,12.1f,12.28f,12.82f,T):gate(13.03f,13.54f,13.77f,14.23f,T);
        swing+=check*.66f;
        float flinch=side>0?gate(15.47f,15.65f,15.85f,16.27f,T):gate(20.46f,20.76f,20.9f,21.19f,T);
        swing+=flinch*.82f;
        p[2]-=flinch*.63f;
    }
    *lift=swing;
    return p+v(side*swing*.64f,swing+.01f,0);
}
static float banding(float u,float a,int type,U id){
    u+=.043f*sinf(3*a+id%27)+.026f*sinf(10*a+u*7);
    float tone=0;
    if(type==1)tone=.82f*gate(.21f,.29f,.49f,.54f,u)+.41f*gate(.64f,.71f,.74f,.78f,u);
    if(type==2)tone=.69f*gate(.066f,.147f,.33f,.43f,u)+.76f*gate(.51f,.57f,.65f,.738f,u);
    if(type==3)tone=.59f*gate(.049f,.16f,.27f,.42f,u);
    if(type==0)tone=.52f*gate(.54f,.58f,.68f,.73f,u);
    return sat(tone);
}
static inline float segmentRadius(float u,float a,float r0,float r1,int type){
    float main=mix(r0,r1,u);
    float knob=1+.16f*gauss((u-.062f)*17)+.10f*gauss((u-.945f)*23);
    if(type==3)knob*=.84f+.25f*gauss((u-.685f)*3);
    if(type==4)knob=1;
    return main*knob*(1+.018f*sinf(7*a+u*7)+.007f*sinf(13*a-u*11));
}
static inline V cuticle(V p,V n,V axis,float u,float a,int type,U id){
    V view=norm(cam.p-p);
    float cosine=sat(dot(n,view));
    V main=norm(v(-.31f,.92f,-.27f));
    float light=sat(dot(n,sun));
    float rim=powf(1-cosine,2.84f);
    float diffuse=.071f+.23f*sat(dot(n,main))+.39f*light+.035f*(n[1]+1);
    float stripes=banding(u,a,type,id);
    float m1=fbm(a*1.84f+id%23,u*15);
    float m2=noise2(u*116+a*4.1f,a*33.8f);
    float pore=smooth(.62f,.77f,m2);
    V dark=blend(v(.029f,.012f,.008f),v(.205f,.07f,.018f),m1*m1);
    V lightBand=blend(v(.44f,.179f,.053f),v(.89f,.68f,.42f),sat(m1*.84f+stripes-.74f));
    V pigment=blend(dark,lightBand,stripes*(.34f+.84f*m1));
    if(type>=4)pigment=v(.032f,.013f,.006f);
    float joint=1-.58f*sq(sat(1-minf(u,1-u)*13));
    pigment*=joint*(.63f+.87f*m2)*(1-.46f*pore);
    V half1=norm(sun+view),half2=norm(main+view);
    float gloss=powf(sat(dot(n,half1)),44)*.61f;
    float wet=powf(sat(dot(n,half2)),47)*.061f;
    float transmit=sq(sat(dot(sun,-view)))*(.042f+.45f*stripes);
    V c=pigment*blend(skyTint,sunTint,.24f+.66f*light)*diffuse;
    c+=v(1,.28f,.051f)*(transmit*(.38f+rim)*(.58f+.46f*m1));
    c+=sunTint*((gloss*(.4f+m2))+.28f*rim*light)+skyTint*((wet+.012f*rim)*(.52f+m2));
    return c*joint;
}
static void legPiece(Surface* s,V a,V b,float r0,float r1,int type,U id){
    if(!s){if(type<4)addFilament(a,b,r0,r1,1);return;}
    float len1=dist(a,b);if(len1<.0001f)return;
    V d=norm(b-a),e0=norm(cross(d,Z)),e1=cross(d,e0);
    if(len2(e0)<.01f){e0=perp(d);e1=cross(d,e0);}
    if(dot(d,cam.f)<-.99f)d+=v(.00001f,0,0);
    int around=type==4?12:56,along=type==4?4:maxi(28,(int)(len1*37));
    V prevP[70],prevC[70];
    int cap=type==4?2:5;
    for(int k=-cap;k<=along+cap;k++){
        float u=sat((float)k/along),angle=minf(0,k)*(.49f*PI/cap)+maxf(0,k-along)*(.49f*PI/cap);
        V p=blend(a,b,u)+d*(sinf(angle)*(k<0?r0:r1)*.88f);
        V p0=ZERO,p1=ZERO,c0=ZERO,c1=ZERO;
        for(int j=0;j<=around;j++){
            float phi=j*TAU/around;
            V n=e0*cosf(phi)+e1*sinf(phi);float radius=segmentRadius(u,phi,r0,r1,type);
            V P=p+n*(cosf(angle)*radius);
            V N=n*cosf(angle)+d*sinf(angle);
            V color=cuticle(P,N,d,u,phi,type,id);
            V pt=project(&s->eye,P);
            if(k>-cap&&j){
                quad2(s,p0,p1,pt,prevP[j],c0,c1,color,prevC[j]);
            }
            if(k>-cap){p0=prevP[j];c0=prevC[j];}
            p1=pt;c1=color;prevP[j]=pt;prevC[j]=color;
        }
    }
    if(type>=4)return;
    // Short velvet undercoat and separate, longer sensory bristles.
    U seed=hash(id*139959U);
    int hairs=(int)(len1*(type==3?510:721)*minf(1.65f,r0/.152f));
    LOOP(k,hairs){
        float u=rnd(&seed),phi=ran(&seed,0,TAU);
        V n=e0*cosf(phi)+e1*sinf(phi);
        float radius=segmentRadius(u,phi,r0,r1,type);
        V p=blend(a,b,u)+n*(radius*.96f);
        float roll=ran(&seed,-.32f,.32f);
        float chance=rnd(&seed);
        bool spine=chance<.042f;
        float L=(spine?ran(&seed,.19f,.45f):ran(&seed,.044f,.22f))*(type==3?.65f:1);
        V dir=norm(n*(spine?ran(&seed,.46f,1.53f):ran(&seed,.17f,.89f))+d+cross(n,d)*roll);
        V r=p+dir*L;
        float thickness=spine?ran(&seed,.0037f,.0086f):ran(&seed,.0014f,.0039f);
        float glare=sat(dot(n,sun)*.5f+.5f);
        float band=banding(u,phi,type,id);
        float pale=ran(&seed,.13f,.79f)+band*.44f;
        float shine=powf(sat(dot(dir,cam.f)),2)*.07f;
        float edge=powf(1-fabsf(dot(n,norm(cam.p-p))),3);
        V tint=blend(v(.36f,.169f,.063f),v(1,.8f,.5f),sat(band+pale-.64f));
        V c=tint*((sq(glare)*.68f+shine+edge*glare*1.48f)*pale+.017f);
        if(spine)c*=.24f;
        V root=c*.14f,tip=c*1.26f;
        if(spine||L>.18f){
            V m=blend(p,r,.46f)+n*(L*.054f);
            hair(s,p,m,thickness,thickness*.61f,root,c,.95f);
            hair(s,m,r,thickness*.61f,.00034f,c,tip,.84f);
        }else hair(s,p,r,thickness,.0003f,root,tip,.87f);
    }
}
static void makeLeg(Surface* s,float side,int pair){
    U id=(pair?347U:788U)+(side>0?71:0);
    float lift;V tip=tarsusTarget(side,pair,&lift);
    float tension=attack(T);
    V delta=tip-cam.p;
    float reach=sat((delta[2]-5.75f)/3.19f);
    float gait=cosf(walkDistance(T)*TAU/4.6f)*side;
    V hip=cam.p+v(1.08f*side,-1.15f,-1.27f);
    V ankle=tip+norm(v(side*(.66f+.34f*lift),.91f,-.65f+.2f*reach))*(pair?.912f:1.23f);
    float arm=pair?4.54f:5.65f,lower=pair?4.57f:5.82f;
    float brace=.04f*sinf(3.33f*T+side)+.082f*gait+.17f*tension;
    float dip=side>0?.211f*gate(6.66f,7.15f,7.73f,8.31f,T):0;
    V pole=v(side,pair?-.3f:-.244f+brace*.48f-dip,0);
    V knee=elbow(hip,ankle,arm,lower,pole);
    V wrist=elbow(knee,ankle,pair?2.73f:3.44f,pair?2.18f:2.78f,v(side*.18f,1,.075f));
    float size=pair?.82f:1.065f;
    V kneecap=blend(knee,wrist,.183f)+v(side*.065f,.074f,0);
    legPiece(s,hip,knee,.249f*size,.219f*size,0,id);
    legPiece(s,knee,kneecap,.237f*size,.211f*size,0,id+1);
    legPiece(s,kneecap,wrist,.192f*size,.139f*size,1,id+2);
    legPiece(s,wrist,ankle,.139f*size,.087f*size,2,id+3);
    V toe=tip+v(side*.041f,.073f,-.037f);
    legPiece(s,ankle,toe,.084f*size,.053f*size,3,id+4);
    for(int j=-1;j<=1;j+=2){
        V p=toe+v(0,0,j*.023f);
        V ctrl=tip+v(-side*.085f,.041f,j*.037f);
        V end=tip+v(side*.018f,-.036f,j*.022f);
        for(int k=0;k<5;k++){
            float f=k*.2f;legPiece(s,bez(p,ctrl,end,f),bez(p,ctrl,end,f+.2f),.021f*(1-f),.021f*(.81f-f),4,id+5);
        }
    }
}
static void spider(Surface* s){
    makeLeg(s,-1,1);makeLeg(s,1,1);
    makeLeg(s,-1,0);makeLeg(s,1,0);
}
