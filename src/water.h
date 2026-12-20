// Water ellipsoids. Trace through both interfaces, preserve Fresnel reflection
// and show the inverted forest in each bead. A second ray samples the fiber.
static V* birdPlate;
// Project a sunlight ray from the surface to the feather layer. The wing
// alpha is the fraction of exposure during which it covers the source.
static inline float skyVisibility(V p){
    if(!birdPlate)return 1;
    float d=dot(sun,cam.f);
    float z=birdFocus+9;
    if(d<.27f)return 1;
    float range=(z-dot(p-cam.p,cam.f))/d;
    if(range<=0)return 1;
    V a=local(&cam,p-cam.p+sun*range);
    float i=a[0]*cam.focal/z+cam.halfW,j=cam.halfH-a[1]*cam.focal/z;
    float boundary=minf(minf(i,W-i),minf(j,H-j));
    if(boundary<=0)return 1;
    float t=cam.focal*.0102f;
    float disc=bilinear(birdPlate,W,H,i,j)[3]*.34f;
    disc+=.22f*(bilinear(birdPlate,W,H,i-t,j+.51f*t)[3]+bilinear(birdPlate,W,H,i+t,j+.51f*t)[3]
                +bilinear(birdPlate,W,H,i,j-t)[3]);
    return 1-sat(disc)*smooth(1,.04f*W,boundary);
}
static inline float lightAccess(V p){
    return (.12f+.88f*skyVisibility(p))*(1-.72f*legShade(p));
}
static inline V gardenRay(V dir,V center){
    V env=foliageRay(sky(dir),dir);
    if(birdPlate&&dot(dir,cam.f)>.6f){
        // Reproject from the drop, accounting for the separation of the two lenses.
        V eye=local(&cam,center-cam.p);
        float f=(birdFocus-eye[2])/dot(dir,cam.f);
        float u=cam.halfW+(eye[0]+dot(dir,cam.r)*f)*cam.focal/birdFocus;
        float vv=cam.halfH-(eye[1]+dot(dir,cam.u)*f)*cam.focal/birdFocus;
        if(f>0&&u>2&&vv>2&&u<W-3&&vv<H-3){
            float edge=minf(minf(u,W-u),minf(vv,H-vv));
            V bird=bilinear(birdPlate,W,H,u,vv)*smooth(2,filmScale*38,edge);
            env=rgb(bird)+env*(1-bird[3]);
        }
    }
    return env;
}
static inline V bend(V i,V n,float ratio){
    float d=dot(i,n);
    return i*ratio-n*(ratio*d+sqrtf(maxf(0,1-ratio*ratio*(1-d*d))));
}
static inline float fresnel(float ci,float ct){
    return .5f*(sq((ci-1.333f*ct)/(ci+1.333f*ct))+sq((1.333f*ci-ct)/(1.333f*ci+ct)));
}
// The quadratic form is I + k aa^T. Its determinant sets the transverse
// radius so stretching an oscillating drop conserves water volume.
typedef struct {
    V center,axis,offset,longAxis;
    float thread,pixels,brightness,k,radius,access;
} Drop;
static inline V metric(V d,const Drop* bead){
    return d+bead->longAxis*(bead->k*dot(bead->longAxis,d));
}
static inline V waterShader(V ray,V entrance,const Drop* bead){
    float rw=bead->thread,px=bead->pixels,brightness=bead->brightness;
    V center=bead->center;
    V g=metric(entrance,bead);
    V n=norm(g);
    float ci=sat(-dot(ray,n));
    V inward=bend(ray,n,.7501875f);
    float ct=-dot(inward,n);
    V internal=inward,exitPoint=entrance,exitN=n;
    float gain=1.f;
    // A deformed surface can cause total internal reflection near the rim.
    for(int bounce=0;bounce<3;bounce++){
        float traverse=-2*dot(internal,g)/dot(internal,metric(internal,bead));
        exitPoint+=internal*traverse;
        g=metric(exitPoint,bead);
        exitN=norm(g);
        if(dot(internal,exitN)>.66125f)break;
        internal=refl(internal,exitN);
        gain*=.86f;
    }
    V outward=norm(bend(internal,-exitN,1.333f));
    V reflected=refl(ray,n);
    float fr=fresnel(ci,ct);
    V rc=gardenRay(reflected,center+entrance*bead->radius);
    V tc=gardenRay(outward,center+exitPoint*bead->radius)*gain;
    float fac=(1-fr)/(1+fr);
    float proximity=smooth(12,34,px/(filmScale*SS))*smooth(16,10,dot(center-cam.p,cam.f));
    if(numNodes&&proximity>0){
        rc=closeRay(rc,center+entrance*bead->radius,reflected,px,proximity);
        tc=closeRay(tc,center+exitPoint*bead->radius,outward,px,proximity);
    }
    tc*=v(.85f,.946f,.996f);
    if(rw>.0001f){
        V h=norm(cross(bead->axis,inward));float d=fabsf(dot(bead->offset-entrance,h));
        float m=1-smooth(rw-.5f/px,rw+.7f/px,d);
        float power=.52f+2.1f*sq(1-fabsf(dot(h,sun)));
        tc=blend(tc,blend(skyTint,sunTint,.48f)*power,m*.27f);
    }
    // Sunlit meniscus, the bright gap in the crown above the lens, and
    // a narrow caustic on the rear circumference.
    float corona=sq(1-ci);
    V key=norm(v(-.727f,.674f,-.265f));
    V strip=norm(v(.57f,.795f,-.196f));
    float catch1=maxf(0,dot(reflected,key));
    float catch2=maxf(0,dot(reflected,strip));
    float ca=dot(outward,sun);
    float sunDot=dot(reflected,sun);
    float glint=expf((catch1-1)*69.f)*45+expf((catch1-1)*679.f)*682;
    float streak1=expf((catch2-1)*85.f)*21.f;
    rc+=v(1.0f,.984f,.941f)*(glint+streak1);
    rc+=sunTint*(45.f*expf((sunDot-1)*150.f)*bead->access);
    float back=powf(sat(dot(ray,sun)*.5f+.5f),6)*bead->access;
    float arc=sq(sat(.42f-dot(n,norm(sun-ray*dot(ray,sun)))));
    float focus=gauss((ci-.54f)*10.6f)*arc*back;
    float glimmer=gauss((ci-.462f)*30)*arc*sq(back);
    rc+=v(.58f,.869f,1.14f)*(.17f+.11f*reflected[1]);
    rc+=sunTint*(glimmer*.95f);
    tc*=1.f-.6f*gauss((ci-.41f)*5.5f);
    V color=(tc*fac+rc*fr)*(.73f+.27f*brightness);
    color+=sunTint*((.035f+.57f*back)*corona+.002f*back+focus*.35f);
    color+=skyTint*(.046f*sq(1-ci)+.001f);
    color+=sunTint*(10*expf((ca-1)*430.f)*bead->access);
    return clamped(color,0,84);
}
static void liquid(Surface* s,V center,float r,V axis,V off,float fiber,float bright,float impulse){
    Camera* c=&s->eye;
    float z=dot(center-c->p,c->f);
    if(z<.36f+r||z>160)return;
    V sc=project(c,center);
    float rp=r*c->focal/z;
    float x=sc[0],y=sc[1],w=s->w,h=s->h;
    float extent=rp*(1.55f+r/z)+1;
    if(x+extent<0||x-extent>w||y+extent<0||y-extent>h)return;
    float apparent=rp/(filmScale*s->ss);
    float fresnelWeight=smooth(.56f,2.94f,apparent);
    float access=lightAccess(center);
    float solar=powf(sat(dot(norm(center-c->p),sun)),21)*access;
    if(rp<1.18f){
        V light=blend(skyTint,sunTint,.66f)*(.182f+bright*(.87f+1.76f*solar));
        int u=(int)x,vv=(int)y;
        for(int j=maxi(0,vv-2);j<=mini(h-1,vv+2);j++)
        for(int i=maxi(0,u-2);i<=mini(w-1,u+2);i++){
            float a=sat(rp+.52f-sqrtf(sq(i+.5f-x)+sq(j+.5f-y)))*sat(1.84f*rp);
            if(a>0)paint(s,j*s->w+i,z-r,light,a);
        }
        return;
    }
    int loX=maxi(0,(int)floorf(x-extent)),hiX=mini((int)w-1,ceilf(x+extent));
    int loY=maxi(0,(int)floorf(y-extent)),hiY=mini((int)h-1,ceilf(y+extent));
    V toCenter=center-c->p;
    // Surface tension damps the deformation of the smallest beads.
    float swell=smooth(.093f,.64f,r);
    float phase=center[0]*.57f+center[2]*.83f;
    float load=attack(T);
    float breathing=sinf(14.2f*T+phase)+.46f*sinf(22.6f*T-phase);
    float aspect=1+impulse+swell*(fiber>0?.044f+.019f*load*breathing:.004f*breathing);
    float radius=r*powf(aspect,-1.f/3.f);
    V gravity=norm(Y+axis*(.116f*sinf(phase+2.9f*T)*load)+Z*(.18f*load*cosf(8.44f*T+phase)));
    float invR=1/radius,r2=radius*radius;
    Drop bead={center,axis,off*invR,gravity,fiber*invR,rp,bright,1/sq(aspect)-1,radius,access};
    V gCenter=metric(toCenter,&bead);

    V screenVec=c->f*c->focal-c->r*(c->halfW-.5f)+c->u*(c->halfH-.5f);
    #pragma omp parallel for if(rp>120) schedule(static,5)
    for(int j=loY;j<=hiY;j++){
        V start=screenVec-c->u*(float)j;
        for(int i=loX;i<=hiX;i++){
            int index=j*s->w+i;if(s->z[index]>0&&s->z[index]<z-1.22f*r)continue;
            V ray=norm(start+c->r*(float)i);
            float inv=1/dot(ray,metric(ray,&bead));
            float t=dot(ray,gCenter)*inv;
            V middle=ray*t-toCenter;
            float q=(r2-dot(middle,metric(middle,&bead)))*inv;
            if(q<0)continue;
            float chord=sqrtf(q);
            float front=(t-chord)*dot(c->f,ray);
            if(!nearer(s,index,front))continue;
            if(fresnelWeight<.999f){
                float spec=gauss((middle[0]+.36f*r)*invR*3.2f)*gauss((middle[1]-.61f*r)*invR*3.2f);
                V light=blend(skyTint,sunTint,.64f)*(.131f+bright*(.51f+.93f*solar+spec*5.09f));
                if(fresnelWeight>0){
                    V entrance=(middle-ray*chord)*invR;
                    V color=waterShader(ray,entrance,&bead);
                    light=blend(light,color,fresnelWeight);
                }
                point(s,i,j,front,light);
            }else{
                V entrance=(middle-ray*chord)*invR;
                V color=waterShader(ray,entrance,&bead);
                point(s,i,j,front,color);
            }
        }
    }
}
static inline void droplet(Surface* s,V center,float r,V axis,V off,float fiber,float bright){
    liquid(s,center,r,axis,off,fiber,bright,0);
}
