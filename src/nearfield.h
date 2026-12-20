// Short secondary rays in the water also see the other side of the web.
// A small BVH indexes the envelopes of nearby threads and the articulated
// legs. Build once for each shutter instant and share it among all the drops.
#define LIMIT_LOCAL 16384
typedef struct {V first,axis;float length,base,tip;int leg;} Filament;
typedef struct {V lower,upper;int begin,end,skip;} Branch;
static Filament localLines[LIMIT_LOCAL];
static Branch localTree[LIMIT_LOCAL*2];
static int numLines,numNodes;
static Filament castLegs[24];
static int numLegs;
static inline float legShade(V p){
    if(!numLegs||len2(p-cam.p)>240)return 0;
    float mask=0;
    LOOP(j,numLegs){
        const Filament* link=castLegs+j;
        V q=p-link->first;
        float c=dot(sun,link->axis),v1=dot(q,sun);
        float u=clamp((dot(q,link->axis)-c*v1)/maxf(.0001f,1-c*c),0,link->length);
        float t=c*u-v1;
        if(t<-.1f||t>10.1f)continue;
        float r=mix(link->base,link->tip,u/link->length);
        float pen=.091f+.08f*maxf(0,t);
        float d2=len2(q+sun*t-link->axis*u);
        if(d2>sq(r+pen))continue;
        float f=smooth(r+pen,r-pen,sqrtf(d2))*smooth(10.1f,4.45f,t);
        mask=maxf(mask,f*minf(1,1.69f*r/pen));
    }
    return mask;
}
static inline V minV(V a,V b){return v(minf(a[0],b[0]),minf(a[1],b[1]),minf(a[2],b[2]));}
static inline V maxV(V a,V b){return v(maxf(a[0],b[0]),maxf(a[1],b[1]),maxf(a[2],b[2]));}
static inline void addFilament(V a,V b,float r0,float r1,int leg){
    float length=dist(a,b);
    if(length<.0001f||numLines>=LIMIT_LOCAL)return;
    localLines[numLines++]=(Filament){a,(b-a)/length,length,r0,r1,leg};
    if(leg&&numLegs<ARRAY_LEN(castLegs))castLegs[numLegs++]=localLines[numLines-1];
}
static void partitionLines(int first,int last,int depth){
    int root=numNodes++;Branch* node=localTree+root;
    V lo=gray(1e8f),hi=gray(-1e8f);
    for(int i=first;i<last;i++){
        const Filament* s=localLines+i;
        V a=s->first,b=a+s->axis*s->length;
        float margin=maxf(s->base,s->tip)+.078f;
        lo=minV(lo,minV(a,b)-margin);hi=maxV(hi,maxV(a,b)+margin);
    }
    node->lower=lo;node->upper=hi;node->begin=first;node->end=last;
    if(last-first>6&&depth<26){
        V d=hi-lo;
        int axis=d[0]>d[1]?0:1;
        if(d[2]>d[axis])axis=2;
        float split=.5f*(hi[axis]+lo[axis]);
        int mid=first;
        for(int j=first;j<last;j++){
            const Filament* s=localLines+j;
            if(s->first[axis]+.5f*s->axis[axis]*s->length<split){
                SWAP(Filament,localLines[j],localLines[mid]);mid++;
            }
        }
        if(mid==last||mid==first)mid=(last+first)/2;
        node->end=first;
        partitionLines(first,mid,depth+1);partitionLines(mid,last,depth+1);
    }
    node->skip=numNodes;
}
static inline V closeRay(V env,V origin,V ray,float pixels,float strength){
    if(strength<=0||!numNodes)return env;
    V inverse=1.f/(ray+1.e-14f);
    float range=8.67f,opacity=0;
    V color=ZERO;
    float cone=1.28f/pixels;
    int id=0;
    while(id<numNodes){
        const Branch* node=&localTree[id];
        V mn=(node->lower-origin)*inverse,mx=(node->upper-origin)*inverse;
        V a=minV(mn,mx),b=maxV(mn,mx);
        float near=maxf(.009f,maxf(a[0],maxf(a[1],a[2])));
        float far=minf(range,minf(b[0],minf(b[1],b[2])));
        if(near>far){id=node->skip;continue;}
        id++;
        for(int j=node->begin;j<node->end;j++){
            const Filament* s=localLines+j;
            V p=origin-s->first;
            float r=dot(p,ray),q=dot(p,s->axis),c=dot(ray,s->axis);
            float l=clamp((q-c*r)/maxf(.0000001f,1-c*c),0,s->length);
            float t=c*l-r;
            if(t<.011f||t>range)continue;
            float radius=mix(s->base,s->tip,l/s->length);
            float spread=minf(.075f,cone*(t+.27f));
            V normal=p+ray*t-s->axis*l;
            float distance=len2(normal);
            if(distance>=sq(radius+spread))continue;
            float alpha=smooth(radius+spread,radius-spread,sqrtf(distance));
            alpha*=minf(1,radius*1.52f/spread)*smooth(8.67f,3.7f,t);
            if(alpha<.008f)continue;
            range=t;
            if(s->leg){
                V n=norm(normal);
                float stripe=sq(sinf(3.31f*l+1.2f*n[1]));
                color=v(.096f,.039f,.013f)*((.54f+.45f*stripe)*(.35f+.63f*sat(n[1])));
                color+=sunTint*(.39f*sq(sat(dot(n,sun))));
                opacity=alpha*.89f;
            }else{
                float sheen=gauss(dot(norm(sun-ray),s->axis)*9);
                color=blend(skyTint,sunTint,.53f)*(.35f+.92f*sheen);
                opacity=alpha*.62f;
            }
        }
    }
    return blend(env,color,strength*opacity);
}
