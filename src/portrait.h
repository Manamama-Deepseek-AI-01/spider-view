// Keratin, feather tracts and the corneal surface.
enum Tract { MANTLE, MASK, PATCH, GORGET, BIB, BELLY, FLANK, THROAT };
static inline int tract(float u,float phi,float variance){
    float facing=cosf(phi),width=fabsf(sinf(phi));
    V shape=contour(u);
    float dep=shape[2]*facing+shape[3];
    float f=-.70f*u+.715f*dep, h=-.715f*u-.7f*dep;
    float z=variance;
    float cheek=gauss((f+2.31f)*.67f)*gauss((h-.48f-f*.039f)*1.63f);
    if(cheek>.28f+z*.274f&&width>.74f)return PATCH;
    if(u<7&&h<1.13f+.19f*f+z&&h>-1.73f+.095f*f+z*.59f&&f>-5.31f+z)return MASK;
    float edge=9.9f-.39f*facing+1.27f*gauss((facing-.57f)*6)+z*.61f;
    if(h<-1.42f+.071f*f+z&&u<edge&&facing>.183f+.087f*smooth(1,13,u)+z*.038f){
        if(facing<.31f+z*.076f)return THROAT;
        return GORGET;
    }
    if(u>7.3f&&u<15.f+sq(1-facing)*1.72f+z&&facing>.035f+z*.057f)return BIB;
    if(u>=14&&facing>.61f+.17f*sinf(.29f*u+1)+z*.09f)return BELLY;
    if(u>=10&&facing>-.18f+z*.09f)return FLANK;
    return MANTLE;
}
static inline V plumage(V p,V n,float u,float phi,float variation,int pat){
    V view=norm(cam.p-p);
    V key=norm(v(-.54f,.64f,-.62f)),top=norm(v(.42f,.86f,-.26f));
    float toward=sat(dot(n,view));
    float sunlit=sat(dot(n,sun)),skylit=sat(dot(n,top)*.84f+.16f),front=sat(dot(n,key)*.77f+.23f);
    float sheen=sat(dot(n,norm(key+view)));
    float edge=sq(1-toward);
    float facing=cosf(phi);
    float lit=.075f+.40f*skylit+.45f*front+.89f*sunlit+.21f*toward*sat(-facing*.26f+.38f);
    float shadow=1-.29f*gauss((u-7.1f)*.36f)*sq(1-sat(facing))-.14f*gauss((u-12)*.77f);
    V c;
    if(pat==MASK){
        c=v(.016f,.019f,.022f)*lit+v(.004f,.0036f,.0033f);
    }else if(pat==PATCH||pat==BIB||pat==BELLY){
        V pale=pat==BELLY?v(.75f,.728f,.621f):v(1.04f,1.049f,.96f);
        if(pat==BELLY)pale=blend(pale,v(.58f,.484f,.253f),.46f*sq(variation));
        c=pale*(lit+.06f)*blend(v(.725f,.872f,1.05f),v(1.115f,.929f,.691f),sat(sunlit+.3f));
        if(pat==PATCH)c*=1.14f;
        if(pat==BIB){
            float collar=9.9f-.39f*facing+1.27f*gauss((facing-.57f)*6);
            float underside=gauss((u-collar-.12f)*1.35f);
            float border=smooth(.26f,.07f,facing)*smooth(15,9,u);
            c*=(1-.59f*underside)*(1-.37f*border);
        }
    }else if(pat==GORGET||pat==THROAT){
        float gleam=sat(dot(n,norm(view+key*.56f+v(.34f,-.6f,0))));
        float light=.052f+.75f*powf(gleam,6)+.29f*powf(sheen,6)+.3f*sunlit;
        float shift=sat(.39f+.18f*variation+.125f*sinf(phi*3+.18f*u)+.33f*gleam-.18f*skylit);
        V gem=blend(v(.19f,.003f,.058f),v(.71f,.01f,.025f),smooth(.1f,.63f,shift));
        gem=blend(gem,v(1.31f,.096f,.018f),smooth(.6f,1.095f,shift));
        float quench=smooth(.08f,.64f,gleam+variation*.16f+sunlit*.59f);
        float facet=powf(gleam,11)*.86f+.134f;
        float scarf=.06f+.94f*smooth(-2,3.2f,u);
        float fade=smooth(.18f,.95f,facing)*.57f+.48f;
        c=v(.007f,.0034f,.0052f)+gem*(light*(.14f+.85f*quench)*facet*fade*scarf*1.67f);
        if(pat==THROAT)c*=.22f;
    }else{
        float shift=sat(.52f+.23f*variation+.25f*sunlit-.29f*toward+.07f*sinf(4*phi+u*.28f));
        float spec=powf(sheen,6)*.55f+.43f*powf(sat(dot(n,norm(view+top))),5)+.36f*sq(toward);
        V emerald=blend(v(.0034f,.137f,.113f),v(.096f,.308f,.054f),smooth(.14f,.74f,shift));
        emerald=blend(emerald,v(.426f,.368f,.096f),smooth(.64f,1.04f,shift));
        if(pat==FLANK)emerald=blend(emerald,v(.227f,.294f,.117f),sat(.21f+.42f*variation));
        c=emerald*(.033f+lit*.48f+spec*.77f)*(.32f+.95f*skylit+.38f*sunlit)+v(.003f,.007f,.008f);
    }
    float wingOcclusion=sat((cosf(brd.phase-.31f)+.6f)*.44f)*gauss((u-17.4f)/8.47f);
    float shaft=.31f*wingOcclusion*sat(sinf(phi)*1.33f);
    float bounce=smooth(.02f,.89f,toward);
    c*=shadow*(.918f+.352f*variation)*(1-shaft);
    c+=v(.004f,.007f,.008f)*(bounce*.64f);
    c+=skyTint*(.007f*edge+.008f*powf(sheen,16));
    c+=sunTint*((.71f*sunlit+.006f)*edge+.061f*sq(sunlit));
    return c;
}
static void smoothBody(Surface* s){
    const int n=184,m=234;
    V prevP[185],prevC[185];
    for(int i=0;i<=m;i++){
        V leftC=ZERO,leftP=ZERO;
        float u=mix(-7.618f,38.48f,(1-cosf(i*PI/m))*.5f);
        for(int j=0;j<=n;j++){
            float phi=TAU*j/n;
            V p=bodySurf(u,phi),nn=bodyNormal(u,phi);
            int pat=tract(u,phi,0);
            V c=plumage(p,nn,u,phi,0,pat);
            // A darker undercoat is visible through the contour feathers.
            if(pat==BIB||pat==PATCH||pat==BELLY){
                bool edge=tract(u,phi,-.864f)!=pat||tract(u,phi,.864f)!=pat;
                c*=edge?.26f:.74f;
            }
            V px=project(&s->eye,p);
            if(i>0&&j>0)quad2(s,prevP[j-1],prevP[j],px,leftP,prevC[j-1],prevC[j],c,leftC);
            if(j>0){prevP[j-1]=leftP;prevC[j-1]=leftC;}
            leftP=px;leftC=c;
        }
        prevP[n]=leftP;prevC[n]=leftC;
    }
}
static inline V billPos(float t,float phi,int mandible){
    float width=.048f+.811f*powf(1-t,.73f)+3.66f*expf(-t*8.06f);
    float base=mix(5.22f,27.1f,t),lateral=cosf(phi)*width;
    float bend=-.27f-.37f*t-1.17f*cub(t);
    float z=mandible?.022f-brd.opening*t*1.7f:0;
    float high=sinf(phi)*width*(mandible?-.604f:.783f);
    return headPos(base,bend+z+high,lateral);
}
static inline V billShade(V p,V n,float t,float phi,int mandible){
    V look=norm(cam.p-p);
    float facing=sat(dot(n,look)),back=sat(dot(n,sun));
    float glint=powf(sat(dot(n,norm(look+sun))),43);
    float glint2=powf(sat(dot(n,norm(look+norm(v(-.44f,.97f,-.62f))))),35);
    float keratin=fbm(t*68+phi*4.f,phi*16.3f);
    float q=.31f+.34f*noise2(t*13,phi*19)+.088f*sinf(35*phi+13*t)+.312f*keratin;
    float edge=sq(1-facing);
    V color=blend(v(.004f,.005f,.008f),v(.036f,.049f,.058f),sat(.15f+n[1]*.69f))*q;
    if(mandible)color=blend(color,v(.099f,.034f,.023f)*q,.41f*smooth(.82f,.11f,t));
    color+=v(.055f,.087f,.093f)*(sq(sat(dot(n,norm(v(.36f,1,-.38f)))))*q);
    color+=skyTint*((glint2*.26f+.064f*edge)*q);
    color+=sunTint*(glint*.87f+edge*.37f*back);
    color*=.149f+.851f*smooth(.022f,.11f,fabsf(sinf(phi)));
    color+=skyTint*(gauss((phi-.45f-.12f*t)*23)*(.035f+.021f*sinf(19*t))*(mandible?.07f:1));
    color*=.6f+.4f*smooth(.12f,.32f,t);
    return color;
}
static void beak(Surface* s){
    for(int k=0;k<2;k++){
        int n=46,m=125;
        V savedP[48],savedC[48];
        for(int i=0;i<=m;i++){
            V leftP=ZERO,leftC=ZERO;
            float u=i/(float)m;
            for(int j=0;j<=n;j++){
                float phi=j*PI/n;
                V p=billPos(u,phi,k);
                V a=billPos(u+.0001f*(u<.999f),phi,k)-billPos(u-.0001f,phi,k);
                V b=billPos(u,phi+.002f,k)-billPos(u,phi-.002f,k);
                V nn=norm(cross(a,b))*(k?-1.f:1.f);
                V c=billShade(p,nn,u,phi,k);
                V px=project(&s->eye,p);
                if(i&&j)quad2(s,savedP[j-1],savedP[j],px,leftP,savedC[j-1],savedC[j],c,leftC);
                if(j){savedP[j-1]=leftP;savedC[j-1]=leftC;}
                leftP=px;leftC=c;
            }
            savedP[n]=leftP;savedC[n]=leftC;
            if(i){
                V black=v(.003f,.0019f,.002f);
                float u0=(i-1)/(float)m;
                quad(s,billPos(u0,0,k),billPos(u,0,k),billPos(u,PI,k),billPos(u0,PI,k),black,black,black,black);
            }
        }
    }
    // The compressed nostril sits partway up each side of the culmen.
    for(int sign=-1;sign<=1;sign+=2){
        float phi=sign>0?.78f:PI-.78f;
        V dark=v(.0013f,.001f,.0016f),light=v(.071f,.088f,.084f);
        V p=billPos(.158f,phi,0),q=billPos(.192f,phi,0),r=billPos(.237f,phi,0);
        hair(s,p+brd.hU*.028f,q+brd.hU*.014f,.045f,.143f,dark,dark,1);
        hair(s,q+brd.hU*.014f,r,.143f,.004f,dark,dark,1);
        hair(s,p+brd.hU*.146f,q+brd.hU*.157f,.031f,.021f,light,light,1);
    }
}
static inline V cornea(V p,V n,float r,float t){
    V view=norm(cam.p-p),d=refl(-view,n);
    V env=sky(d);
    float f=sat(dot(n,view));
    float a=.046f+.159f*fourth(1-f);
    float cx=r*cosf(t),cy=r*sinf(t);
    float pigment=noise2(cx*19.7f,cy*19.7f);
    float aperture=.74f+.038f*sinf(1.67f*T)+.016f*cosf(4.6f*T)+.019f*(pigment-.5f);
    float iris=gate(aperture-.058f,aperture+.032f,.905f,.961f,r);
    V irisC=blend(v(.047f,.0164f,.0036f),v(.156f,.083f,.033f),.39f*noise2(r*8,t*22))*(.9f-.56f*sinf(t));
    V c=v(.0014f,.0012f,.0016f)+irisC*(iris*.21f);
    c+=env*a;
    V key=norm(v(-.52f,.73f,-.52f));
    V rim=norm(v(.084f,.69f,-.71f));
    float h=sat(dot(key,d)),h2=sat(dot(rim,d));
    c+=v(.63f,.874f,1.02f)*(.051f*powf(sat(d[1]),3.f)+.075f*expf(19*(h2-1)));
    c+=v(1,.968f,.88f)*(6*expf((h-1)*217)+.36f*expf((h-1)*56));
    c+=skyTint*(1.03f*expf((h2-1)*429));
    float h3=sat(dot(d,norm(v(.68f,.674f,-.361f))));
    c+=v(.97f,.971f,1.07f)*(1.74f*expf((h3-1)*223)+.166f*expf((h3-1)*51));
    c*=1-.24f*smooth(.42f,.88f,r*sinf(t));
    c+=sunTint*(3.39f*expf((dot(sun,d)-1)*158.6f));
    float closure=gate(17.065f,17.129f,17.148f,17.228f,T)+gate(23.354f,23.44f,23.467f,23.556f,T)
               +gate(28.472f,28.544f,28.59f,28.68f,T);
    float q=r*sinf(t)-.102f*sq(r*cosf(t));
    float seam=q+.166f;
    float shut=smooth(-.056f,.025f,fabsf(seam)-(1-closure)*1.41f);
    float tone=(.061f+.25f*noise2(r*cosf(t)*14,q*49))*(.37f+.41f*sat(q+.53f));
    V lid=blend(v(.018f,.016f,.017f),v(.084f,.092f,.079f),tone);
    lid*=.21f+.79f*smooth(0,.122f,fabsf(seam));
    lid+=skyTint*(.034f*gauss((seam-.11f)*16));
    return blend(c,lid,shut);
}
static void eyes(Surface* s){
    for(int k=-1;k<=1;k+=2){
        float side=(float)k;
        V n=norm(brd.hS*side+brd.hF*.29f+brd.hU*.096f);
        V center=headPos(1.84f,.48f,side*6.563f);
        if(dot(n,cam.p-center)<-8)continue;
        V up=norm(brd.hU-dot(brd.hU,n)*n),dir=norm(cross(up,n))*(-side);
        int around=176,across=64;
        V prevC[180],prevP[180];
        for(int i=0;i<=across+16;i++){
            V leftC=ZERO,leftP=ZERO;
            for(int j=0;j<=around;j++){
                float phi=TAU*j/around,st=sinf(phi),ct=cosf(phi);
                float r=(float)i/across;
                V a=up*(st*(.874f-.031f*ct)-.057f*ct)+dir*ct;
                float z=1.f,radius=1.87f;
                V q=ZERO,c=ZERO;
                if(i<=across){
                    float rad=2.71f;
                    z=sqrtf(sq(rad)-sq(radius*r));
                    q=center+(z-1.7f)*n+a*(r*radius);
                    V normal=norm(a*(radius*r)+z*n);
                    c=cornea(q,normal,r,phi);
                }else{
                    float h=(i-across)/16.f;
                    float broad=noise2(4.31f*ct,4.31f*st);
                    float rough=.25f*broad+.47f*noise2(18.1f*ct+h*.41f,18.1f*st)
                               +.28f*noise2(29.8f*ct+h*3.44f,29.8f*st-h);
                    z=.212f+.093f*sinf(h*PI)+.061f*rough-.281f*h;
                    float margin=.309f+.103f*broad+.049f*st;
                    q=center+n*z+a*(radius+margin*h);
                    float tone=(.018f+.026f*rough)*(.71f+st*.18f);
                    c=blend(v(.046f,.038f,.027f),v(.22f,.197f,.159f),rough)*(.31f+.39f*st);
                    c+=v(.049f,.043f,.036f)*(.51f+.34f*st);
                    c*=gate(0,.12f,.79f,1.f,h)*(.46f+.53f*rough);
                    c+=v(.038f,.028f,.025f)*(1+st*.33f)*rough;
                    c*=.25f+.445f*rough;
                    c+=skyTint*(tone*gauss((h-.34f)*10.14f)*(.51f+.41f*st));
                    c+=skyTint*((.025f+.076f*rough)*gauss((h-.133f)*20.f)*sq(sat(-st+.11f)));
                }
                V px=project(&s->eye,q);
                if(i&&j)quad2(s,prevP[j-1],prevP[j],px,leftP,prevC[j-1],prevC[j],c,leftC);
                if(j){prevP[j-1]=leftP;prevC[j-1]=leftC;}
                leftC=c;leftP=px;
            }
            prevP[around]=leftP;prevC[around]=leftC;
        }
    }
}
