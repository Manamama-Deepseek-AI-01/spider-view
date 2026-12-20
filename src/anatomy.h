// Tucked tarsi and toes, rictal bristles, small down plumes and coverts
// that blend the wing root into the breast.
static inline void smoothTube(Surface* s,V a,V ctrl,V b,float first,float last,V base,int ridges){
    int n=17,m=12;
    V rowP[13],rowC[13],x=perp(norm(ctrl-a));
    for(int i=0;i<=n;i++){
        float u=i/(float)n;
        V p=bez(a,ctrl,b,u),axis=norm(blend(ctrl-a,b-ctrl,u));
        x=norm(x-dot(x,axis)*axis);
        V y=cross(axis,x);
        float radius=mix(first,last,u)*(.95f+.05f*cosf(u*TAU*ridges));
        V lc=ZERO,lp=ZERO;
        for(int j=0;j<=m;j++){
            float angle=j*TAU/m;
            V normal=x*cosf(angle)+y*sinf(angle);
            V q=p+normal*radius;
            V px=project(&s->eye,q);
            float light=sat(dot(normal,sun));
            float spec=powf(sat(dot(normal,norm(norm(cam.p-p)+v(-.41f,.78f,-.52f)))),19);
            float sky=sat(normal[1]);
            float scale=.55f+.38f*sinf(u*TAU*ridges);
            V color=base*((.71f+scale*.45f)*(.29f+.76f*sky+.6f*light));
            color+=sunTint*(light*.057f)+skyTint*(spec*.14f);
            if(i&&j)quad2(s,rowP[j-1],rowP[j],px,lp,rowC[j-1],rowC[j],color,lc);
            if(j){rowP[j-1]=lp;rowC[j-1]=lc;}
            lp=px;lc=color;
        }
        rowP[m]=lp;rowC[m]=lc;
    }
}
static void tuckedFeet(Surface* s){
    for(int k=-1;k<=1;k+=2){
        float side=(float)k;
        float toe=gate(15.28f,15.83f,16.48f,17.28f,T)+.49f*gate(20.21f,20.55f,20.99f,21.37f,T)
                    +.36f*gate(24.56f,25.34f,25.91f,26.39f,T);
        float along=20.75f+side*.48f+.34f*toe;
        float spread=.263f+.16f*toe+side*.094f+.098f*sinf(T*4.73f);
        V l=brd.B,h=brd.S*side;
        V d=brd.D*cosf(spread)-h*sinf(spread);
        h=brd.D*sinf(spread)+h*cosf(spread);
        V foot=bodyPos(along,9.55f+.79f*toe,side*(3.52f+.24f*toe));
        V ankle=bodyPos(along+2.55f,7.93f+.61f*toe,side*3.47f);
        V c=v(.037f,.029f,.027f);
        smoothTube(s,bodyPos(along+.62f,6.1f,side*3.04f),ankle+h*.38f,ankle,.49f,.32f,c,7);
        smoothTube(s,ankle,foot+d*1.32f+l*.47f,foot,.307f,.19f,c,5);
        for(int j=-1;j<3;j++){
            float width=j==2?-.21f:j*(.707f+.141f*toe);
            V direction=j==2?d:-d;
            float extension=j==2?1.42f:1.97f-.26f*fabsf(j)+.09f*j;
            V end=foot+direction*extension;
            end+=h*width+l*(.47f+j*.162f-.161f*toe);
            V joint=blend(foot,end,.498f)+l*(.339f+.108f*toe);
            V digit=foot+h*(width*.19f);
            smoothTube(s,digit,blend(digit,joint,.77f)+l*.077f,joint,.15f,.134f,c,4);
            smoothTube(s,joint,blend(joint,end,.54f)+l*.167f,end,.139f,.087f,c,3);
            V tip=end-direction*(.65f-.18f*toe)-l*(.617f+.17f*toe);
            V control=end+direction*.334f-l*.73f;
            smoothTube(s,end,control,tip,.094f,.003f,c*.41f,1);
        }
    }
}
static void loralFeathers(Surface* s){
    U seed=1192730U;
    for(int k=-1;k<=1;k+=2){
        float side=k;
        LOOP(i,196){
            float angle=ran(&seed,-1.17f,1.21f);
            float latitude=sinf(angle),width=cosf(angle);
            V n=brd.hS*(width*side)+brd.hU*latitude;
            V p=headPos(7.17f,-.21f,0)+n*ran(&seed,1.22f,2.04f);
            V end=headPos(ran(&seed,8.74f,9.94f),-.32f,0)+n*ran(&seed,1.17f,1.84f);
            float w=ran(&seed,.014f,.059f);
            V c=blend(v(.008f,.007f,.006f),v(.029f,.025f,.018f),rnd(&seed));
            if(latitude<-.69f)c+=v(.022f,.005f,.004f);
            hair(s,p,end,w,.00094f,c,c*1.31f,1);
        }
        // The tiny whisker-like feathers at the gape are visible against the sky.
        LOOP(i,17){
            float ang=ran(&seed,-1.2f,1.3f);
            V n=brd.hS*(cosf(ang)*side)+brd.hU*sinf(ang);
            V p=headPos(7.93f,-.38f,0)+n*1.53f;
            V end=p+brd.hF*ran(&seed,.7f,2.41f)+n*ran(&seed,.003f,.78f);
            V c=v(.019f,.016f,.013f);
            hair(s,p,end,.018f,.0021f,c,c*1.14f,.84f);
        }
    }
}
static void shoulderCoverts(Surface* s){
    for(int k=-1;k<=1;k+=2){
        float side=(float)k;
        Fan f=wingPose(brd.phase,side);
        U seed=91871U+k*3701;
        LOOP(j,504){
            float u=ran(&seed,7.31f,15.43f);
            float phi=ran(&seed,1.26f,2.39f)*side;
            V p=bodySurf(u,phi),n=bodyNormal(u,phi);
            float a=gauss((u-10.89f)/3.13f)*gauss((phi*side-1.88f)/.57f);
            V flow=norm(blend(brd.D,f.tangent,.27f+.46f*a));
            V tangent=norm(flow-n*dot(n,flow));
            float tilt=sym(&seed)*.13f;
            V dir=rot(tangent,n,tilt);
            V c=plumage(p,blend(n,dir,.142f),u,phi,ran(&seed,-.33f,.51f),MANTLE);
            c*=ran(&seed,.81f,1.42f);
            float L=ran(&seed,2.82f,4.53f);
            float w=ran(&seed,.47f,.85f);
            float rise=ran(&seed,.45f,.97f);
            Plume plume={.p=p+n*(.04f+a*.84f),.forward=dir,.side=norm(cross(n,dir)),.out=n,.color=c,
                .halfWidth=w,.length=L,.rise=rise,.curve=.021f,.twist=.03f,.phase=phi,
                .depth=.073f,.base=.09f,.fray=.071f,.type=MANTLE};
            if(dot(n,cam.p-p)>-9)vane(s,&plume,hash(j*734113));
        }
    }
}
