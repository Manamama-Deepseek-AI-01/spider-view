// Small airborne particles are integrated through the same lens as the web.
static inline void pollenDisk(V* plate,float x,float y,float radius,V light){
    int left=maxi(0,(int)floorf(x-radius)),right=mini(W-1,(int)ceilf(x+radius));
    int top=maxi(0,(int)floorf(y-radius)),bottom=mini(H-1,(int)ceilf(y+radius));
    V color=light/(PI*sq(radius));
    for(int j=top;j<=bottom;j++)for(int i=left;i<=right;i++){
        float d2=sq(x-i)+sq(y-j);
        if(d2>sq(radius+.5f))continue;
        float weight=sat(radius+.5f-sqrtf(d2));
        plate[j*W+i]+=color*weight;
    }
}
static void motes(V* plate,int foreground){
    U seed=518224U;
    for(int k=0;k<586;k++){
        float x=ran(&seed,-132,104),y=ran(&seed,-84,65),z=ran(&seed,-39,192);
        float phase=ran(&seed,0,TAU);
        float size=ran(&seed,.011f,.097f);
        float velocity=ran(&seed,.27f,.78f);
        float peak=ran(&seed,.31f,2.7f);
        float puff=attack(T)*expf(-.00061f*(x*x+sq(z-22)))*smooth(14,16,T);
        x+=T*velocity+3.6f*sinf(T*.73f+phase)+puff*4.3f*sinf(T*3.18f+phase);
        y+=(1-velocity)*T*.51f+2.19f*cosf(T*.83f+phase)-puff*(1+1.7f*cosf(T*4+phase));
        z+=sinf(T*1.25f+phase)*2.11f;
        V pos=v(x,y,z);
        V p=project(&cam,pos);
        float depth=p[2];
        if(depth<3.2f||p[0]<-77||p[1]<-77||p[0]>W+76||p[1]>H+76)continue;
        if((depth<43)!=foreground)continue;
        V dir=norm(pos-cam.p);
        float a=sat(dot(dir,sun));
        float angle=powf(a,8);
        float sparkle=.12f+.68f*sq(sinf(phase+T*1.94f))+.21f*sq(cosf(T*7.21f));
        float r=maxf(.74f,filmScale*1.16f*.94f+minf(27*filmScale,cam.focal*.097f*fabsf(1/depth-1/cam.focus)));
        float k0=size*cam.focal/depth;
        r=sqrtf(r*r+k0*k0);
        float power=peak*(.024f+1.41f*angle)*sparkle*minf(PI*k0*k0,2.81f*r*r)*smooth(3.2f,13.4f,depth);
        if(depth<16)power*=.29f;
        V color=blend(skyTint,sunTint,.61f+angle*.31f);
        pollenDisk(plate,p[0]-.5f,p[1]-.5f,r,color*power);
    }
}
static void shafts(V* plate,float available){
    V disk=project(&cam,cam.p+sun*1000.f);
    float az=(disk[0]-W*.5f)/W,el=(disk[1]-H*.5f)/W;
    float vis=1.f-smooth(.39f,.76f,sqrtf(sq(az)+sq(el)));
    #pragma omp parallel for
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        int i=y*W+x;
        float dx=(x+.5f-disk[0])/W,dy=(y+.5f-disk[1])/W;
        float r2=dx*dx+dy*dy;
        float direction=atan2f(dy,dx);
        float a=direction+.012f*sinf(.42f*T)+.71f;
        float cone=.36f+.64f*smooth(-.1f,.58f,direction)*smooth(2.1f,.71f,direction);
        float shafts=sq(noise1(a*9.3f)+.38f*noise1(a*41.f)+.14f*noise1(a*103.f));
        float falloff=expf(-7.34f*r2);
        float angular=shafts*cone*.039f*falloff*smooth(.00034f,.009f,r2);
        V scatter=v(1,.627f,.278f)*(angular*vis+.057f*expf(-r2*87.f));
        V bloom=skyTint*(vis*.0017f);
        V p=plate[i];
        p+=scatter*(.25f+.75f*available)+bloom;
        p[3]=1;
        plate[i]=p;
    }
}
