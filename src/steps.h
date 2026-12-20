// Distances define the gait. Its inverse gives exact contact times for
// the silk solver and for the vibration track.
static inline float easeDistance(float t,float duration,float start,float stop,float length){
    float speed=length/(duration-.5f*(start+stop));
    if(t<=0)return 0;
    if(t>=duration)return length;
    if(t<start){float u=t/start;return speed*start*(cub(u)-.5f*fourth(u));}
    if(t>duration-stop){float u=(duration-t)/stop;return length-speed*stop*(cub(u)-.5f*fourth(u));}
    return speed*(t-.5f*start);
}
static inline float walkDistance(float t){
    // Both forefeet are planted when the first large pulse reaches us.
    return easeDistance(t,7.58f,.72f,.64f,31.94f)
         + easeDistance(t-8.26f,3.28f,.57f,.79f,12.54f);
}
static inline float gaitPhase(float side,int pair){
    return pair?(side>0?.58f:.08f):(side>0?.10f:.60f);
}
static inline float restAt(float side,int pair){
    return (side>0?10.01f:10.63f)+(pair?.31f:0.f);
}
static inline float stepZ(float footDistance,int pair){
    return -51.5f+footDistance+(pair?6.84f:8.82f);
}
static float footTime(float d){
    if(d<0)return d/4.6f-.36f;
    if(d>44.48f)return 11.54f+(d-44.48f)/4.6f;
    float lo=0,hi=11.54f;
    LOOP(i,24){
        float t=.5f*(lo+hi);
        if(walkDistance(t)<d)lo=t;else hi=t;
    }
    return .5f*(lo+hi);
}
typedef struct {
    float time,lift,x,z,side;
    int pair;
} Contact;
static Contact contacts[60];
static int contactCount;
static void contactTimes(){
    if(contactCount)return;
    for(int k=-1;k<=1;k+=2)for(int pair=0;pair<=1;pair++){
        float phase=gaitPhase(k,pair);
        for(int j=0;j<12;j++){
            float d=(j-phase)*4.6f;
            float t=footTime(d),z=stepZ(d,pair);
            if(t>restAt(k,pair)+.49f)break;
            float x=pair?k*(1.95f+.97f*smooth(-23,-33,z)):0;
            float lift=minf(footTime(d+4.6f*.595f),restAt(k,pair)+.19f);
            if(lift>t)contacts[contactCount++]=(Contact){t,lift,x,z,k,pair};
        }
    }
}
typedef struct {float x,z,sag,ripple,front;} Pressure;
static Pressure loads[16];
static int loadCount;
static void prepareLoads(float t){
    loadCount=0;
    if(t>11.8f)return;
    contactTimes();
    LOOP(i,contactCount){
        Contact a=contacts[i];
        float age=t-a.time;
        if(age<0||t>a.lift+.39f)continue;
        float weight=a.pair?.078f:.124f;
        float press=smooth(a.lift+.014f,a.lift-.079f,t)*smooth(0,.043f,age);
        float sag=weight*press*(.81f+.33f*expf(-12*age)*sinf(47*age));
        float bounce=weight*.34f*expf(-4.7f*age)*smooth(0,.037f,age)*smooth(.87f,.59f,age);
        if(loadCount<ARRAY_LEN(loads))loads[loadCount++]=(Pressure){a.x,a.z,sag,bounce,age*21.4f};
    }
}
static inline float footLoad(float x,float z){
    if(!loadCount||fabsf(x)>10.f)return 0;
    float result=0;
    LOOP(i,loadCount){
        Pressure p=loads[i];
        float dx=x-p.x,dz=z-p.z;
        float d=dx*dx+dz*dz;
        if(d>94)continue;
        result-=p.sag*expf(-.88f*d);
        if(p.ripple>.00001f){
            float distance=sqrtf(d);
            float front=p.front-distance;
            if(front>=0&&front<8.6f)
                result+=p.ripple*sinf(2.33f*front)*expf(-.056f*sq(front))*smooth(9.6f,6,distance);
        }
    }
    return result;
}
