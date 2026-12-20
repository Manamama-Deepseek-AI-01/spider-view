// Microgeometry for the contour plumage. Local, gently cambered vanes
// overlap along the skin. Fine separate barbs break up their terminal fringe.
typedef struct {
    V p,forward,side,out,color;
    float halfWidth,length,rise,curve,twist,phase,depth,base,fray;
    int type;
} Plume;
static inline V plumePoint(const Plume* plume,float u,float w){
    float x=plume->length*(u-.68f),y=plume->halfWidth*w;
    float h=plume->base+plume->rise*(u-.34f)-.051f*x*x-.064f*y*y;
    h+=plume->twist*y*(u-.5f)-plume->depth*w*w;
    float bow=plume->curve*x*x;
    return plume->p+plume->forward*x+plume->side*(y+bow)+plume->out*h;
}
static inline float vaneWidth(float t,int type){
    float tip=type==GORGET?.75f:type==MANTLE?.61f:.47f;
    float w=.36f+.64f*smooth(0,tip,t);
    if(t>tip)w*=sqrtf(maxf(.002f,1-sq((t-tip)/(1-tip))));
    return w;
}
static inline float vaneTone(float u,float w,int type){
    float g=smooth(.29f,.86f,u),spot=1-sq(w);
    float tonal=.29f+.77f*g;
    if(type==GORGET||type==THROAT||type==MANTLE){
        tonal*=.65f+.33f*spot+.24f*gauss((u-.88f)*11);
        tonal*=1-.39f*smooth(.917f,1,u);
    }else tonal*=.87f+.12f*spot;
    return tonal;
}
static void vane(Surface* s,const Plume* f,U seed){
    int n=quality>=1?9:6,m=quality>=1?6:4;
    V rowP[10],rowC[10];
    float asym=sym(&seed)*.042f;
    for(int i=0;i<=n;i++){
        float t=i/(float)n,w=vaneWidth(t,f->type);
        V p0=ZERO,c0=ZERO;
        for(int j=0;j<=m;j++){
            float v1=j*(2.f/m)-1;
            float u=t+(asym*v1+sym(&seed)*f->fray)*smooth(.51f,1,t);
            V p=plumePoint(f,u,v1*w);
            float s0=vaneTone(t,v1*w,f->type);
            float gleam=(.844f+.34f*rnd(&seed))*(1+.18f*v1*sinf(f->phase));
            V color=f->color*(s0*gleam);
            V px=project(&s->eye,p);
            if(i&&j)quad2(s,rowP[j-1],rowP[j],px,p0,rowC[j-1],rowC[j],color,c0);
            if(j){rowP[j-1]=p0;rowC[j-1]=c0;}
            p0=px;c0=color;
        }
        rowP[m]=p0;rowC[m]=c0;
    }
    if(!quality)return;
    // Pennaceous filaments splay to both sides of a central shaft.
    V src=plumePoint(f,.39f,0)+f->out*.009f;
    V q0=plumePoint(f,.976f,0)+f->out*.009f;
    hair(s,src,q0,.017f,.004f,f->color*.66f,f->color*1.29f,.72f);
    bool soft=f->type==BIB||f->type==BELLY||f->type==FLANK;
    int cnt=mini(49,9+(int)(f->length*(quality>1?9:5.3f)));
    for(int side=-1;side<=1;side+=2){
        float shag=ran(&seed,.6f,1.26f);
        LOOP(j,cnt){
            float t=(j+rnd(&seed))/cnt;
            float u=.39f+.607f*t;
            float r=vaneWidth(u,f->type);
            float split=1+.21f*sinf(f->phase+27*t);
            float width=side*r*ran(&seed,.94f,1.29f);
            float root=(.18f+.57f*t)-.053f*split;
            float tip=u+ran(&seed,.019f,.129f)*(soft?1.57f:.82f)*shag;
            float puff=ran(&seed,.003f,.088f)*(soft?1.97f:.68f);
            V a=plumePoint(f,root,width*.066f)+f->out*.013f;
            V b=plumePoint(f,tip,width)+f->out*puff;
            float strand=.34f+1.57f*rnd(&seed);
            if(rnd(&seed)<.129f)strand*=.251f;
            if(soft)strand=mix(.924f,strand,.745f);
            float thick=ran(&seed,.005f,.016f)*(soft?1.11f:.81f);
            V c=f->color*(strand*vaneTone(u,width*.78f,f->type));
            V d=c*(1.17f+sym(&seed)*.38f);
            if(soft||quality>1){
                V mid=plumePoint(f,mix(root,tip,.49f),width*.61f)+f->out*(puff*.5f+.017f);
                hair(s,a,mid,thick,thick*.81f,c*.46f,c,.78f);
                hair(s,mid,b,thick*.81f,.0014f,c,d,.82f);
            }else hair(s,a,b,thick,.0021f,c*.58f,d,.87f);
        }
    }
}
static void featherCoat(Surface* s){
    float u=-7.605f;int row=0;
    while(u<37.2f){
        U seed=hash(173120U+23981U*row);
        V diameter=contour(u);
        float size=.295f+.155f*smooth(-3.f,10,u)+.31f*smooth(11.f,24,u);
        float pitch=ran(&seed,.84f,1.18f)*size;
        int count=maxi(7,(int)(.5f*TAU*(diameter[1]+diameter[2])/pitch));
        float shift=ran(&seed,0,TAU);
        // Compute the spacing from the undeformed mantle so the same set of
        // follicles is present in every pose.
        V diff=(contour(u+.04f)-contour(u-.04f))*(1/.08f);
        float inc=size*(.79f+.16f*rnd(&seed))/sqrtf(1+.5f*(sq(diff[1])+sq(diff[2])));
        LOOP(j,count){
            U key=hash(row*1231177U+j*5591U);
            float phi=shift+(j+ran(&key,-.28f,.28f))*TAU/count;
            float along=clamp(u+sym(&key)*.41f*inc,-7.609f,37.8f);
            V p=bodySurf(along,phi),n=bodyNormal(along,phi);
            V look=norm(cam.p-p);
            float facing=dot(n,look);
            if(facing<-.54f)continue;
            float noise=sym(&key);
            int patch=tract(along,phi,noise*.73f);
            float softness=patch==BIB||patch==BELLY||patch==FLANK;
            bool ruby=patch==GORGET||patch==THROAT;
            bool crown=patch==MANTLE;
            float side=sinf(phi)>0?1:-1;
            V fromEye=p-headPos(1.84f,.48f,side*6.65f);
            float nearEye=dist(p,headPos(1.84f,.48f,side*6.65f));
            if(nearEye<1.73f)continue;
            float eyeZone=smooth(4.4f,1.91f,nearEye);
            V transect=bodySurf(along+.032f,phi)-bodySurf(along-.032f,phi);
            V meridian=norm(transect);
            V dir=-brd.hF;
            if(crown)dir+=brd.hU*.22f;
            if(ruby)dir=norm(-brd.hU-brd.hF*.295f);
            float slope=gate(-4,1,9,14,along)*sq(sinf(phi));
            dir+=brd.hS*(side*.39f*slope);
            dir=blend(dir,brd.D,smooth(crown?-1:3,13,along));
            if(eyeZone>0){
                V ring=norm(cross(n,fromEye));if(dot(ring,dir)<0)ring=-ring;
                dir=blend(dir,ring,eyeZone*.87f);
            }
            dir-=n*dot(dir,n);
            dir=norm(blend(meridian,dir,smooth(0,.25f,len(dir))));
            float swirl=ran(&key,-.18f,.18f)+.075f*sinf(5.1f*phi+.74f*along);
            dir=rot(dir,n,swirl);
            V sideAxis=norm(cross(n,dir));
            float l=size*ran(&key,3.63f,4.62f);
            float w=size*ran(&key,.604f,.931f);
            float puff=ran(&key,.66f,1.32f);
            float rise=size*puff*.849f,base=.018f;
            if(softness){l*=1.11f;w*=.991f;rise*=1.22f;base=.057f;}
            if(ruby){l*=1.07f;w*=.96f;rise*=1.08f;base=.113f+.31f*gate(2,6,9,11,along);}
            if(crown){rise*=1.06f;base=.044f;}
            // The coverts lift slightly in the wake of each stroke. The
            // crest and eye ring stay smooth, the flanks lag behind.
            float wake=smooth(1,15,along)*(.87f-.44f*cosf(phi));
            float az=brd.phase-.194f*along-.67f*cosf(phi);
            float flutter=.135f*sinf(az)+.045f*sinf(2*az+3.41f*phi+.73f*along);
            rise*=1+flutter*wake;
            float collar=patch==BIB?smooth(12.87f,7.67f,along):0;
            rise*=1-.44f*collar;
            l*=1-.26f*collar;
            base-=.17f*collar;
            float upper=.43f*gate(1,5,10,15,along);
            base+=upper;
            float down=ran(&key,.09f,.26f);
            V n2=norm(n+sideAxis*(sym(&key)*.21f)-dir*down);
            float tint=ran(&key,-.77f,.805f);
            float change=fbm(3.1f*phi,.42f*along);
            tint+=.64f*(change-.5f);
            V c=plumage(p,n2,along,phi,tint,patch);
            float glisten=rnd(&key);
            if(crown||ruby)c*=.774f+.806f*glisten;
            else c*=.94f+.361f*glisten;
            if(ruby&&rnd(&key)<.128f)c*=.241f;
            if(ruby&&rnd(&key)<.099f)c*=1.69f;
            c*=1-.55f*collar;
            float shine=sat(dot(sun,n2)*.66f+.34f);
            c+=sunTint*(sq(shine)*.83f*gauss(facing*7)*glisten);
            l*=1-.53f*eyeZone;w*=1-.46f*eyeZone;rise*=1-.65f*eyeZone;
            Plume plume={.p=p,.forward=dir,.side=sideAxis,.out=n,.color=c,.halfWidth=w,.length=l,.rise=rise,
                  .curve=ran(&key,-.13f,.13f),.twist=ran(&key,-.267f,.267f),.phase=ran(&key,0,TAU),
                  .depth=.063f*size,.base=base,.fray=softness?.072f:.034f,.type=patch};
            vane(s,&plume,hash(key+128));
        }
        row++;u+=inc;
    }
}
