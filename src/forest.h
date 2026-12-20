// A spherical high dynamic range daylight set. Unfiltered rays are visible
// in reflections. The main camera sees an integral over its entrance pupil.
#define EW 4608
#define EH (EW/2)
#define EP (EW/TAU)
static V *canopy,*grove;
static const float solarAz=-.435f,solarEl=.173f;
static inline V envRead(V dir){
    float x=EW*.5f+atan2f(dir[0],dir[2])*EP;
    float y=EH*.5f-asinf(clamp(dir[1],-.99999f,.99999f))*EP;
    return bilinear(canopy,EW,EH,x,y);
}
static inline V sky(V dir){
    float s=maxf(0,1-dot(dir,sun));
    return envRead(dir)+sunTint*(77.f*expf(-s*24000.f)+1.6f*expf(-s*280.f));
}
static inline V skySource(V d){
    float m=dot(d,sun),s=maxf(0,1-m);
    V c=blend(v(.62f,1.04f,1.10f),v(.15f,.41f,.78f),smooth(.08f,.87f,d[1]));
    c=blend(c,v(.23f,.32f,.21f),smooth(.14f,-.27f,d[1]));
    c+=sunTint*(.095f/(.045f+s)+.035f/(.007f+s));
    return c;
}
static inline void markEnv(int x,int y,V c,float alpha){
    if((U)y>=(U)EH)return;
    if(x<0)x+=EW;else if(x>=EW)x-=EW;if((U)x>=(U)EW)return;
    V* p=canopy+y*EW+x;*p=blend(*p,c,alpha);
}
// Tapered, slightly curled lanceolate leaves and textured branches on the sky dome.
static void sprig(float x,float y,float a,float length,float wid,float curve,V color,int leaf,U seed){
    float co=cosf(a),si=sinf(a),normalLight=ran(&seed,.25f,.7f),shade=ran(&seed,.3f,.75f);
    int m=maxi(2,(int)(length*1.49f));
    float rip=sym(&seed)*.1f;
    float phase=ran(&seed,0,TAU);
    float sheen=rnd(&seed);
    for(int i=0;i<=m;i++){
        float t=(float)i/m,f=4*t*(1-t);
        float r=wid*(leaf?(f*(1.15f-.3f*t)):(1-t*.39f))+.33f;
        float twist=curve*f+wid*rip*sinf(13*t+phase);
        float xx=x+co*(length*t)-si*twist,yy=y+si*(length*t)+co*twist;
        float light=.65f+normalLight*t;
        int l=(int)(r*1.2f)+1;
        for(int j=-l;j<=l;j++){
            float d=(float)j/l;
            float diff=leaf?(1-shade*smooth(-.18f,.12f,d)):.74f-d*.21f;
            diff*=light;
            if(leaf&&wid>5){
                diff+=.13f*gauss(d*19)+.057f*sinf(t*57-fabsf(d)*6+phase);
                diff+=sheen*.26f*gauss((d+.55f)*4.f)*f;
            }
            markEnv((int)(xx-si*r*d),(int)(yy+co*r*d),color*maxf(.06f,diff),1);
        }
    }
}
static void cluster(float x,float y,float radius,float dir,float density,float age,float side,U* seed){
    float xSun=EW*.5f+solarAz*EP,ySun=EH*.5f-solarEl*EP;
    float warm=expf(-.6f*(sq((x-xSun)/(EP*.53f))+sq((y-ySun)/(EP*.58f))));
    float sunlit=powf(rnd(seed),1.5f)*smooth(EH*.5f+420,EH*.5f-320,y);
    float chroma=rnd(seed);
    float scale=mix(.008f,.044f,age);
    int count=(int)(density*ran(seed,36,87));
    V haze=blend(v(.011f,.041f,.046f),v(.18f,.185f,.088f),warm)*sq(1-age)*1.9f;
    float shadow=ran(seed,.21f,1.15f);
    LOOP(k,count){
        float q=ran(seed,0,TAU),len1=sqrtf(rnd(seed));
        float px=x+cosf(q)*len1*radius,py=y+sinf(q)*len1*radius*.68f;
        float ang=dir+bell(seed)*1.2f;
        if(rnd(seed)<.4f)ang=q;
        float leafLength=radius*ran(seed,.13f,.47f);
        float width=leafLength*ran(seed,.061f,.31f);
        float light=.34f+sq(rnd(seed))*1.6f;
        float heat=sat(chroma*.35f+warm*.57f+sym(seed)*.23f+sunlit*.5f);
        V c=blend(v(.032f,.149f,.13f),v(.169f,.285f,.037f),heat);
        float lit=powf(rnd(seed),3.f);
        c=blend(c,blend(v(.148f,.365f,.135f),v(.86f,.74f,.11f),heat),lit*(.3f+sunlit*.7f));
        c*=((shadow*light)*(.11f+sunlit*.95f+warm*.27f+side*.15f))*(1-.48f*age);
        c+=haze+v(.0015f,.004f,.004f);
        if(rnd(seed)<.014f)c*=ran(seed,2,7);
        float curve=width*sym(seed)*.72f;
        sprig(px,py,ang,leafLength,width,curve,c,1,hash(*seed));
        float glint=rnd(seed);
        if(glint<scale*(.22f+warm)&&age>.1f){
            V lightc=blend(v(.48f,.87f,1),v(1,.74f,.3f),warm)*ran(seed,4,34);
            int cx=(int)(px+cosf(ang)*leafLength*.62f),cy=(int)(py+sinf(ang)*leafLength*.62f);
            int gr=(int)ran(seed,1.f,3.1f);
            for(int j=-gr;j<=gr;j++)for(int i=-gr;i<=gr;i++)if(j*j+i*i<=gr*gr)markEnv(cx+i,cy+j,lightc,1);
        }
    }
}
static void makeEnvironment(){
    sun=polar(solarAz,solarEl);sunTint=v(1,.641f,.29f);skyTint=v(.51f,.83f,1.12f);
    canopy=mem(EW*EH,sizeof(V));grove=mem(EW*EH,sizeof(V));
    const char* cache="work/daylight.f32";struct stat file,source,optics;
    size_t np=EW*EH;
    if(!stat(cache,&file)&&!stat("src/forest.h",&source)&&!stat("src/optics.h",&optics)&&file.st_mtime>optics.st_mtime&&file.st_mtime>source.st_mtime&&file.st_size==(long)(sizeof(V)*np*2)){
        FILE* f=fopen(cache,"rb");
        if(f){
            int ok=fread(canopy,sizeof(V),np,f)==np&&fread(grove,sizeof(V),np,f)==np;
            fclose(f);if(ok){tick("read sky");return;}
        }
    }
    U seed=41349277;
    #pragma omp parallel for
    for(int y=0;y<EH;y++)for(int x=0;x<EW;x++){
        V d=polar((x-EW*.5f)/EP,(EH*.5f-y)/EP);
        float n=fbm(x*.0065f,y*.0065f),l=fbm(x*.023f,y*.023f);
        V grass=blend(v(.002f,.013f,.017f),v(.118f,.18f,.045f),smooth(.22f,.83f,n))*(.26f+sq(l));
        float pot=smooth(.03f,.2f+(n-.5f)*.45f,d[1]+(l-.5f)*.28f);
        canopy[y*EW+x]=blend(grass,skySource(d)*(.86f+l*.34f),pot);
    }
    LOOP(layer,5){
        float z=layer*.25f;
        int trees=(int)mix(76,12,z);
        LOOP(t,trees){
            float x0=ran(&seed,0,EW);
            float wid=ran(&seed,4,22)*(.72f+3*sq(z));
            float lean=sym(&seed)*.42f;
            float mid=EH*.5f;
            float yaw=(x0-EW*.5f)/EP;
            if(fabsf(yaw-solarAz)<.16f&&z>.3f)continue;
            V bark=blend(v(.015f,.025f,.021f),v(.062f,.113f,.085f),rnd(&seed))*(1.3f-z);
            sprig(x0+lean*800,mid+800,-PI*.5f-lean,2060,wid,67*sym(&seed),bark,0,hash(seed));
            LOOP(b,9){
                float side=sym(&seed)>0?1:-1;
                float ang=ran(&seed,.12f,1.02f);
                float dy=ran(&seed,-870,220);
                float d0=ran(&seed,110,376)*(1+z*.45f);
                float ex=x0+lean*dy,ey=mid+dy;
                float tx=ex+side*d0*cosf(ang),ty=ey-d0*sinf(ang);
                if(side<0)ang=PI-ang;
                sprig(ex,ey,-ang,d0,wid*ran(&seed,.095f,.335f),sym(&seed)*34,bark,0,hash(seed));
                int clumps=2+(int)ran(&seed,0,3);
                LOOP(i,clumps){
                    float f=ran(&seed,.42f,1.36f);
                    float cx=mix(ex,tx,f)+bell(&seed)*42,cy=mix(ey,ty,f)+bell(&seed)*40;
                    float r=ran(&seed,52,126)*(1+z*1.15f);
                    float dx=(cx-EW*.5f)/EP-solarAz,dy1=(EH*.5f-cy)/EP-solarEl;
                    if(sq(dx)+sq(dy1)<sq(.09f+r/EP*.52f)&&rnd(&seed)<.66f)continue;
                    cluster(cx,cy,r,-ang,.77f,z,side,&seed);
                }
            }
        }
        LOOP(k,130){
            float x=ran(&seed,0,EW),y=EH*.5f+ran(&seed,215,960);
            float r=ran(&seed,70,168)*(1+z*.55f);
            cluster(x,y,r,-1.4f,.67f,z,.18f,&seed);
        }
    }
    #pragma omp parallel for
    for(int y=0;y<EH;y++)for(int x=0;x<EW;x++){
        int i=y*EW+x;V c=canopy[i];
        float dx=(x-EW*.5f)/EP-solarAz,dy1=(EH*.5f-y)/EP-solarEl;
        float r2=dx*dx+dy1*dy1;
        float rays=noise1(atan2f(dy1,dx)*23)*.52f+noise1(atan2f(dy1,dx)*7)*.48f;
        float gl=.22f*expf(-r2*11)+.68f*expf(-r2*92.f)+.009f/(.005f+r2);
        float alt=(EH*.5f-y)/EP;
        float light=smooth(-.75f,.58f,alt);
        float f=fbm(x*.004f,y*.004f);
        V fog=blend(v(.002f,.012f,.021f),v(.09f,.185f,.17f),light)*f;
        float fb=fbm(x*.014f+57,y*.016f);
        float small=fbm(x*.049f,y*.048f+11);
        float bare=smooth(.27f,.98f,alt);
        float gaps=smooth(.59f,.618f,f*.32f+fb*.36f+small*.32f+.176f*bare);
        float open=gaps*smooth(-.108f,.42f,alt+fb*.25f-.16f);
        V skyCol=blend(v(.62f,1.34f,1.50f),v(.214f,.567f,1.35f),smooth(.31f,.92f,alt));
        c*=v(.82f,1.14f,.85f)*(.48f+1.28f*smooth(.27f,.71f,f));
        c=blend(c,skyCol*(.54f+fb*1.15f),open);
        c+=fog*(.074f+.54f*smooth(0,.63f,alt));
        c+=sunTint*(gl*(.21f+rays*.48f)+55*expf(-r2*6970.f));
        canopy[i]=c;
    }
    tick("canopy");
    discBlur(grove,canopy,EW,EH,EP*.021f);
    V* small=mem(np,sizeof(V));
    #pragma omp parallel for
    for(int i=0;i<EW*EH;i++)small[i]=clamped(canopy[i],0,2.8f);
    boxBlur(canopy,small,EW,EH,2);free(small);
    tick("pupil");
    char tmp[150];snprintf(tmp,150,"work/forest-%ld.tmp",(long)getpid());
    FILE* f=fopen(tmp,"wb");
    if(f){
        int ok=fwrite(canopy,sizeof(V),np,f)==np&&fwrite(grove,sizeof(V),np,f)==np;
        if(fclose(f)==0&&ok)rename(tmp,cache);
    }
}
static inline V distant(V d,float t){
    float u=atan2f(d[0],d[2])*EP;
    float q=asinf(clamp(d[1],-.9999f,.9999f))*EP;
    float px=EW*.5f+u+cam.p[0]*.24f-cam.p[2]*(u*.00014f)+1.9f*sinf(t*.69f+q*.016f+u*.01f);
    float py=EH*.5f-q-cam.p[1]*.25f+cam.p[2]*(q*.00017f)-2.5f*cosf(t*.86f+u*.011f);
    return bilinear(grove,EW,EH,px,py);
}
static void forest(V* plate){
    #pragma omp parallel for
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        V d=sight(&cam,x+.5f,y+.5f);
        plate[y*W+x]=opaque(distant(d,T));
    }
}
