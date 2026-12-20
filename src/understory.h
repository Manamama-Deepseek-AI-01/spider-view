// Nearer leaves and pendulous, tubular blooms on independent depth planes.
// The focal plane never reaches them. Resolve the defocused image at a
// constant angular sampling rate, with an overscan for the pupil radius.
#define GARDEN_W 896
#define GARDEN_H 504
#define PAD 36
static Surface plants;
static inline V breeze(V p,float strength){
    float a=sinf(T*1.53f+p[2]*.019f+p[0]*.064f)*.72f+.43f*sinf(.74f*T+p[0]*.12f-p[1]*.06f);
    float b=sinf(2.41f*T+p[0]*.053f+p[1]*.036f);
    float gust=attack(T)*sinf(T*3.9f-p[1]*.12f);
    return p+v(a*1.8f+.7f*gust,b*.81f-gust*.88f,a*1.4f)*strength;
}
static void stem(Surface* s,V a,V b,V c,float wide,V tint,float motion){
    V last=breeze(a,motion);
    LOOP(i,18){
        float u=(i+1)/18.f;
        V next=breeze(bez(a,b,c,u),motion);
        V t=norm(next-last);
        float l=.63f+.382f*dot(t,sun);
        V color=tint*l;
        hair(s,last,next,wide*(1-u*.51f),wide*(1-u*.52f),color,color,1);
        last=next;
    }
}
static inline V leafLocal(V a,V b,V c,V lat,V normal,float width,float u,float t,float phase){
    float w=width*powf(sat(sinf(PI*u)),.77f)*(1.16f-.31f*u);
    float edge=1+.043f*sinf(u*TAU*14+phase)*t*t;
    V p=bez(a,b,c,u)+lat*(w*t*edge);
    float rib=cosf(62*u+phase-5*fabsf(t));
    p+=normal*(w*(.237f*t*t+.042f*rib+.317f*t*(u-.5f)));
    return p;
}
static void leaf(Surface* s,V p,V q,float width,V around,V tint,float twist,float curvature,U seed,float motion){
    V a=breeze(p,motion),c=breeze(q,1.33f*motion);
    V axis=norm(c-a);
    V lat=rot(norm(cross(around,axis)),axis,twist),normal=cross(axis,lat);
    V b=blend(a,c,.5f)+Y*curvature+normal*(sym(&seed)*width);
    float phase=ran(&seed,0,TAU),gloss=rnd(&seed);
    V toEye=norm(cam.p-b);
    float facing=dot(normal,toEye);
    float shading=.42f+.39f*fabsf(dot(normal,sun))+.21f*fabsf(facing);
    V rowP[15],rowC[15];
    const int n=22,k=10;
    for(int i=0;i<=n;i++){
        float u=i/(float)n;
        V leftP=ZERO,leftC=ZERO;
        for(int j=0;j<=k;j++){
            float t=-1+j*(2.f/k);
            V pos=leafLocal(a,b,c,lat,normal,width,u,t,phase);
            V n2=norm(normal-lat*(.53f*t+.38f*(u-.5f))+axis*(.46f*(u-.37f)));
            float glint=powf(fabsf(dot(n2,norm(sun+toEye))),17);
            float rim=powf(fabsf(t),5);
            float veins=gauss(t*23)*.28f+.127f*cosf(62*u+phase-5*fabsf(t));
            float key=.57f+.41f*u+.25f*t+.21f*rim+veins;
            V col=tint*(shading*key*(.46f+.71f*noise2(t*7+phase,12*u)));
            col+=v(.34f,.683f,.719f)*(glint*gloss*.18f);
            col+=v(.002f,.007f,.005f)+sunTint*(glint*.061f);
            V px=project(&s->eye,pos);
            if(i&&j)quad2(s,rowP[j-1],rowP[j],px,leftP,rowC[j-1],rowC[j],col,leftC);
            if(j){rowP[j-1]=leftP;rowC[j-1]=leftC;}
            leftP=px;leftC=col;
        }
        rowP[k]=leftP;rowC[k]=leftC;
    }
    if(gloss>.66f){
        int sparkles=(int)ran(&seed,1,6);
        LOOP(i,sparkles){
            float u=ran(&seed,.16f,.93f),t=ran(&seed,-.85f,.85f);
            V pos=leafLocal(a,b,c,lat,normal,width,u,t,phase);
            float r=width*ran(&seed,.016f,.047f);
            V light=blend(skyTint,sunTint,gloss)*ran(&seed,2,17);
            hair(s,pos,pos+Y*.02f,r,r,light,light,1);
        }
    }
}
static void frond(Surface* s,V base,V ctrl,V end,float size,int count,U seed,float value,float motion){
    V tint=blend(v(.065f,.171f,.064f),v(.339f,.421f,.063f),value*.55f);
    stem(s,base,ctrl,end,size*.029f+1.11f,tint,motion);
    float hue=ran(&seed,0,TAU);
    for(int i=0;i<count;i++){
        float t=(i+.26f)/count;
        float arc=t*TAU*1.83f+hue;
        V a=bez(base,ctrl,end,t);
        float sign=i&1?1.f:-1.f;
        V f=norm(blend(ctrl-base,end-ctrl,t));
        V around=norm(v(sinf(arc)*.66f,-.53f,1));
        V side=norm(cross(f,around))*sign;
        V j=norm(f*ran(&seed,.29f,1.08f)+side+Z*sym(&seed)*.47f);
        float length=size*(.8f+.41f*sinf(t*PI)-.59f*t)*ran(&seed,.79f,1.22f);
        V b=a+j*length-Y*ran(&seed,.09f,.53f)*length;
        float w=length*ran(&seed,.124f,.262f);
        float color=rnd(&seed),light=ran(&seed,.2f,1.31f);
        V color1=blend(v(.013f,.081f,.058f),v(.238f,.423f,.061f),color*value)*(light*value);
        float tilt=ran(&seed,-.93f,.91f);
        leaf(s,a,b,w,around,color1,tilt,.39f*length,hash(seed),motion);
    }
}
static void blossom(Surface* s,V p,V dir,float length,float width,U seed,float light){
    V a=breeze(p,1.16f),b=breeze(p+dir*length,1.44f);
    V n=norm(b-a);
    V x=perp(n),y=cross(n,x);
    float phase=ran(&seed,0,TAU);
    V ctrl=blend(a,b,.46f)-Y*(.189f*length);
    V sideTint=blend(v(.74f,.019f,.031f),v(.559f,.005f,.063f),rnd(&seed));
    V rowP[50],rowC[50];
    for(int i=0;i<=24;i++){
        float u=i/24.f;
        V leftP=ZERO,leftC=ZERO;
        for(int j=0;j<=40;j++){
            float phi=j*(TAU/40);
            float lobe=sinf(5*phi+phase);
            float rim=smooth(.56f,1,u);
            float r=width*(.101f+.21f*smooth(0,.12f,u)+.16f*u+(.63f+.22f*lobe)*sq(rim));
            V side=x*cosf(phi)+y*sinf(phi);
            V q=bez(a,ctrl,b,u)+side*r+n*(lobe*.097f*length*rim);
            float lit=.27f+.76f*sat(dot(sun,side)*.74f+.26f)+.126f*lobe;
            V c=blend(sideTint,v(1.33f,.121f,.037f),rim*.84f);
            c=blend(v(.143f,.193f,.029f),c,smooth(.02f,.26f,u));
            c*=lit*light*(.67f+.45f*u);
            c+=sunTint*(.226f*gauss((u-.91f)*8)*sat(dot(side,sun)));
            V px=project(&s->eye,q);
            if(i&&j)quad2(s,rowP[j-1],rowP[j],px,leftP,rowC[j-1],rowC[j],c,leftC);
            if(j){rowP[j-1]=leftP;rowC[j-1]=leftC;}
            leftP=px;leftC=c;
        }
        rowP[40]=leftP;rowC[40]=leftC;
    }
    LOOP(j,6){
        float phi=TAU*j/6.f;
        V lateral=x*cosf(phi)+y*sinf(phi);
        V tip=b+n*ran(&seed,.2f,.39f)*length+lateral*(.46f*width);
        V gold=v(1.39f,.64f,.129f);
        hair(s,b-n*(length*.12f),tip,.33f,.18f,sideTint,gold,.91f);
        hair(s,tip,tip+n*1.18f,.69f,.48f,gold*.43f,gold,1);
    }
}
static void garden(V* plate){
    int w=GARDEN_W+2*PAD,h=GARDEN_H+2*PAD;
    float scale=GARDEN_W/(float)W;
    Camera view=cam;view.focal*=scale;view.halfW=w*.5f;view.halfH=h*.5f;
    plants=(Surface){w,h,1,view,mem(w*h,sizeof(V)),mem(w*h,sizeof(float))};
    Surface* s=&plants;
    frond(s,v(-102,-132,115),v(-94,-18,84),v(-30,-14,73),48,11,87923,.93f,.71f);
    frond(s,v(119,-120,104),v(73,-5,79),v(36,-18,65),36,9,92856,.83f,1.11f);
    frond(s,v(-46,-106,79),v(-7,-76,65),v(26,-64,54),38,12,9198,.46f,.52f);
    frond(s,v(114,-72,136),v(119,41,146),v(74,83,131),38,15,78969,.83f,1.09f);
    frond(s,v(-136,-21,134),v(-114,87,151),v(-36,95,121),43,13,81869,.82f,.976f);
    frond(s,v(49,-134,46),v(28,-53,28),v(42,-23,18),25,10,51958,.98f,.39f);
    frond(s,v(-68,-87,47),v(-61,-44,18),v(-39,-7,23),22,8,28529,.74f,.64f);
    U seed=17629;
    LOOP(j,7){
        float u=j/6.f;
        V a=v(115-16*u,8+46*u,142);
        V p=a+v(-ran(&seed,3,22),sym(&seed)*9,sym(&seed)*15);
        stem(s,a,a+v(-11,12,0),p,1.44f,v(.119f,.156f,.024f),1.16f);
        V dir=norm(v(-ran(&seed,.07f,.85f),-1,sym(&seed)*.44f));
        float length=ran(&seed,17,26),width=ran(&seed,4.5f,8.35f);
        float light=ran(&seed,.19f,.71f);
        blossom(s,p,dir,length,width,hash(seed),light);
    }
    LOOP(j,4){
        V p=v(-79-j*5,-19+2*j,82+j*4);
        V dir=norm(v(.87f,-.55f+j*.37f,-.76f));
        blossom(s,p,dir,15.6f+j,5.6f,hash(j+15),.38f);
    }
    V* blur=mem(w*h,sizeof(V));
    float r=GARDEN_W*(.0167f+.0036f*smooth(2,9,T)-.0094f*focusBird);
    discBlur(blur,s->color,w,h,r);
    #pragma omp parallel for
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        V p=bilinear(blur,w,h,(x+.5f)*scale+PAD-.5f,(y+.5f)*scale+PAD-.5f);
        plate[y*W+x]=over(p,plate[y*W+x]);
    }
    free(blur);
}
static inline V foliageRay(V base,V d){
    float aim=dot(d,plants.eye.f);
    if(!plants.color||aim<.61f)return base;
    float scale=plants.eye.focal/aim;
    float x=plants.eye.halfW+dot(d,plants.eye.r)*scale;
    float y=plants.eye.halfH-dot(d,plants.eye.u)*scale;
    if(x<1||y<1||x>plants.w-2||y>plants.h-2)return base;
    V p=bilinear(plants.color,plants.w,plants.h,x,y);
    float edge=minf(minf(x,plants.w-x),minf(y,plants.h-y));
    float coverage=smooth(1,41,edge)*smooth(.61f,.7f,aim);
    return rgb(over(p*coverage,base));
}
