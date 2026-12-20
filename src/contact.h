// Horizon occlusion in millimetres, evaluated on the sub-pixel depth field.
// Opposite directions cancel the apparent slope of a smooth tilted plane.
static inline float horizon(float z,float nearZ,float radius){
    float d=z-nearZ;
    if(nearZ<=0||fabsf(d)>2.6f)return -.75f;
    return d/sqrtf(d*d+radius*radius);
}
static void contactLight(Surface* s){
    int w=s->w,h=s->h;
    #pragma omp parallel for schedule(dynamic,16)
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        int i=y*w+x;
        float z=s->z[i];if(z<=0)continue;
        float units=z/s->eye.focal;
        float sum=0,occlusion=0;
        int dirs=quality>1?7:5;
        for(int j=0;j<dirs;j++){
            float phi=(j+.17f)*PI/dirs,dx=cosf(phi),dy=sinf(phi);
            float f=-1,b=-1;
            for(float r=1.35f;r*units<1.67f;r*=1.92f){
                int ax=(int)nearbyintf(dx*r),ay=(int)nearbyintf(dy*r);
                if(x+ax<0||x-ax<0||x+ax>=w||x-ax>=w||y+ay>=h||y-ay<0)break;
                int step=ay*w+ax;
                float distance=r*units;
                float forward=horizon(z,s->z[i+step],distance);
                float back=horizon(z,s->z[i-step],distance);
                f=maxf(f,forward-minf(.58f,distance*.34f));
                b=maxf(b,back-minf(.58f,distance*.34f));
            }
            sum+=sat(.5f*(f+b));
            occlusion+=sat(.5f*(f+b))*sat(b)*.93f;
        }
        float ao=1-sat((sum*.93f+occlusion*.31f)/dirs);
        V c=s->color[i];float a=c[3];
        c*=.17f+.83f*sq(ao);
        c[3]=a;s->color[i]=c;
    }
}
// Transmitted sunlight through the thin outer layer of feathers. Measure
// the remaining thickness in the two projected directions to the canopy.
static inline float edgeDistance(Surface* s,int x,int y,float z,float scale,float dx,float dy,float maxRange){
    float left=0,right=maxRange;
    float r=.026f;
    while(r<maxRange){
        int i=(int)nearbyintf(x+dx*scale*r),j=(int)nearbyintf(y+dy*scale*r);
        if((U)i>=(U)s->w||(U)j>=(U)s->h)return 0;
        float zz=s->z[j*s->w+i];
        if(zz<=0||zz-z>6.21f){right=r;break;}
        left=r;r*=1.67f;
    }
    if(right>=maxRange)return 0;
    LOOP(k,3){
        float a=(left+right)*.5f;
        int i=(int)nearbyintf(x+dx*scale*a),j=(int)nearbyintf(y+dy*scale*a);
        if((U)i>=(U)s->w||(U)j>=(U)s->h)return 0;
        float zz=s->z[j*s->w+i];
        if(zz<=0||zz-z>6.21f)right=a;
        else left=a;
    }
    return expf(-(left+right)*2.19f/maxRange);
}
static void transmitted(Surface* s){
    int w=s->w,h=s->h;V light=local(&s->eye,sun);
    #pragma omp parallel for schedule(dynamic,6)
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        int i=y*w+x;float z=s->z[i];if(z<=0)continue;
        float scale=s->eye.focal/z;
        float dx=light[0]-(x-s->eye.halfW)*(light[2]/s->eye.focal);
        float dy=-light[1]-(y-s->eye.halfH)*(light[2]/s->eye.focal);
        float r=sqrtf(dx*dx+dy*dy)+.0001f;
        V c=s->color[i],rgb0=rgb(c);float m=lum(rgb0);
        float sunlight=edgeDistance(s,x,y,z,scale,dx/r,dy/r,1.83f);
        float skylight=edgeDistance(s,x,y,z,scale,-.25f,-.9682f,3.16f);
        float intensity=smooth(.09f,.44f,r);
        float thin=sq(sunlight);
        float warm=(sunlight*.198f+thin*.598f)*intensity;
        float variance=clamp(.55f+m*2,.66f,1.6f);
        V scattering=sunTint*(warm*variance)+v(.79f,.952f,1.092f)*(.069f*skylight);
        c+=scattering*c[3];
        s->color[i]=c;
    }
}
