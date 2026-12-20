// SILK / point of audition
// All sources are synthesized from impulses, noise and oscillators at 48 kHz.
// The web and the wings share their clocks with the animation.
#include "base.h"
#include "story.h"
#include "flight.h"

enum { RATE=48000, LENGTH=30*RATE };
enum { GROVE, DAWN, HOOKS, SILK, DRIPS, FLIGHT, VOICE, TRACK_COUNT };
static const char* names[]={"grove","dawn","hooks","silk","drips","flight","voice"};
typedef struct {float l,r;} Frame;
typedef struct {Frame samples[LENGTH];} Bus;
static Bus tracks[TRACK_COUNT],master,returns;
static U seed=5880733;
static inline float randomIn(float a,float b){return ran(&seed,a,b);}
static inline float white(U* state){
    float a=sym(state),b=sym(state),c=sym(state);
    return a+b+c;
}
static inline float sine(float cycle){return sinf(TAU*cycle);}
static inline float advance(float* phase,float hz){
    *phase+=hz*(1.f/RATE);
    if(*phase>=1)*phase-=1;
    return *phase;
}
static inline int sample(float t){return (int)lrintf(t*RATE);}
static inline void add(int bus,int i,float l,float r){
    if((U)i>=LENGTH)return;
    Frame* p=tracks[bus].samples+i;p->l+=l;p->r+=r;
}
static inline void panTo(int bus,int i,float value,float pan){
    pan=clamp(pan,-1,1);
    float left=value*sqrtf(.5f-.5f*pan);
    float right=value*sqrtf(.5f+.5f*pan);
    add(bus,i,left,right);
}
// Fractional arrival time and constant-power panning for point sounds.
typedef struct {float l,r,fl,fr;int dl,dr;} Source;
static inline Source locate(float pan,float width){
    pan=clamp(pan,-.99f,.99f);
    float left=maxf(0,pan)*width*RATE*.00051f,right=maxf(0,-pan)*width*RATE*.00051f;
    return (Source){sqrtf(.5f-.5f*pan),sqrtf(.5f+.5f*pan),fract(left),fract(right),(int)left,(int)right};
}
static inline void place(int bus,int i,float x,Source s){
    float l=x*s.l,r=x*s.r;
    add(bus,i+s.dl,l*(1-s.fl),0);add(bus,i+s.dl+1,l*s.fl,0);
    add(bus,i+s.dr,0,r*(1-s.fr));add(bus,i+s.dr+1,0,r*s.fr);
}
// A trapezoidal state variable filter. The band output is normalized to
// roughly unit variance for unit-variance white noise at the input.
typedef struct {float a,b,c,k,scale,z1,z2;} Filter;
static Filter filter(float f,float quality){
    float g=tanf(PI*f/RATE),k=1/quality;
    float a=1/(1+g*(g+k)),b=g*a,c=g*b;
    return (Filter){a,b,c,k,k*sqrtf(RATE*quality/(PI*f)),0,0};
}
static inline float filterStep(Filter* f,float x,float* band){
    float v3=x-f->z2;
    float v1=f->a*f->z1+f->b*v3;
    float v2=f->z2+f->b*f->z1+f->c*v3;
    f->z1=2*v1-f->z1;f->z2=2*v2-f->z2;
    *band=v1;return v2;
}
static inline float colorNoise(Filter* f,float x){
    float b;filterStep(f,x,&b);return b*f->scale;
}
static inline float lowPass(Filter* f,float x){float b;return filterStep(f,x,&b);}
static inline float highPass(Filter* f,float x){
    float b;float l=filterStep(f,x,&b);return x-l-b*f->k;
}
static inline float env(float t,float rise,float decay){
    return t<0?0:smooth(0,rise,t)*expf(-t/decay);
}
static inline float burst(float t,float peak,float exponent){
    float x=t/peak;return t<=0?0:powf(x,exponent)*expf(exponent*(1-x));
}
// A little grit at a contact, the sound of a leaf turning, or passing air.
// Each grain has a fresh source and a resonant frequency of its own.
static void rustle(int bus,float time,float power,float pan,float hz,float q,float rise,float decay){
    Source pos=locate(pan,.72f);
    Filter filter1=filter(hz,q),filter2=filter(minf(14000,hz*2.9f),.96f);
    U s=hash(seed+=7329);
    int start=sample(time),n=sample(rise+8*decay);
    LOOP(i,n){
        float t=i*(1.f/RATE);
        float x=white(&s);
        float y=colorNoise(&filter1,x)+.21f*colorNoise(&filter2,x);
        place(bus,start+i,power*env(t,rise,decay)*y,pos);
    }
}
static void atmosphere(){
    // Three partially correlated layers. The foliage is quiet for a moment
    // when the spider notices the approaching bird.
    LOOP(layer,3){
        float p=layer==0?-.76f:layer==1?.81f:.034f;
        Source position=locate(p,1);
        U state=hash(741306+layer*7313);
        Filter low=filter(119+19*layer,.87f);
        Filter valley=filter(327+35*layer,.88f);
        Filter shrubs=filter(913+121*layer,.73f);
        Filter leaves=filter(2760+321*layer,.72f);
        Filter air=filter(6820+321*layer,.81f);
        Filter dark=filter(7810,.66f);
        LOOP(i,LENGTH){
            float t=(float)i/RATE;
            float d=noise1(17.1f*layer+.43f*t);
            float sway=.47f+.74f*noise1(.361f*t+19.1f);
            float rustling=.26f+1.19f*sq(noise1(2.29f*t+31*layer))+.19f*noise1(5.56f*t);
            float weight=.37f+.92f*d;
            float n=white(&state);
            float ground=.0087f*colorNoise(&low,n)+.0052f*colorNoise(&valley,n);
            float bough=.00338f*colorNoise(&shrubs,n);
            float top=.00173f*colorNoise(&leaves,n)+.00079f*colorNoise(&air,n);
            float wind=(ground*sway+bough*weight+top*(.55f+.61f*rustling));
            float lull=gate(11.44f,12.8f,13.85f,15.6f,t);
            float openness=1-.34f*lull-.16f*smooth(14.6f,15.9f,t)
                -.18f*gate(6.37f,7.05f,7.88f,8.64f,t);
            openness*=.78f+.29f*noise1(.68f*t+4);
            place(GROVE,i,lowPass(&dark,wind)*(openness*(.64f+.68f*d)),position);
        }
    }
    // Gusts in separate patches of the canopy. The small grains on the
    // edge of a gust are deliberately asynchronous across the channels.
    LOOP(i,34){
        float t=randomIn(-.3f,29.57f),p=randomIn(-.94f,.94f),h=randomIn(560,2300);
        float power=randomIn(.0008f,.0035f);
        rustle(GROVE,t,power,p,h,1.47f,.147f,.381f);
        LOOP(j,15){
            float start=t+randomIn(.037f,.643f);
            float pan=p+randomIn(-.2f,.2f);
            float frq=randomIn(1290,5300);
            float decay=randomIn(.011f,.063f);
            rustle(GROVE,start,power*.95f,pan,frq,1.31f,.008f,decay);
        }
    }
    // Tiny irregular resonances in distant water.
    LOOP(i,624){
        float start=randomIn(0,29.96f);
        int n=sample(start);
        float f0=randomIn(510,2380),phase=0;
        float amplitude=randomIn(.00041f,.0021f),length=randomIn(.005f,.022f);
        Source p=locate(randomIn(-.93f,-.27f),.85f);
        LOOP(j,sample(length*7)){
            float t=(float)j/RATE;
            float hz=f0*(1+.24f*smooth(0,2.34f*length,t));
            float x=sine(advance(&phase,hz));
            place(GROVE,n+j,amplitude*env(t,.0036f,length)*x,p);
        }
    }
}
// Nonlinear pitch sweep with noise at the syrinx, small vibrato and a
// fast, weaker second voice. No recorded birds or instruments.
static void syllable(int bus,float start,float duration,float pan,float level,
                     float f0,float f1,float f2,float flutter,float rasp){
    int n=sample(duration),origin=sample(start);
    Source p=locate(pan,.94f);
    U state=hash(seed+=19071);
    float offset=randomIn(0,30),phase=0,other=0;
    Filter breath=filter(.97f*f1,4.7f);
    LOOP(i,n){
        float t=(float)i/RATE,u=(float)i/n;
        float f=mix(f0,f1,ramp(0,.48f,u));
        f=mix(f,f2,smooth(.33f,1,u));
        float modulation=.75f*sine(t*flutter+offset)+.32f*sine(t*flutter*1.83f);
        f*=1+.021f*modulation+rasp*.019f*(noise1(433*t+offset)-.5f);
        float phi=advance(&phase,f);
        float texture=advance(&other,f*(1.51f+.025f*sinf(12*u+offset)));
        float pressure=smooth(0,.115f,u)*smooth(1,.646f,u);
        float envelope=pressure*(.76f+.25f*modulation)*(1+.19f*(noise1(63*t+offset)-.5f));
        float x=sine(phi+.021f*rasp*sine(texture));
        x+=.114f*sine(2*phi+.16f)+.042f*sine(3*phi-.21f);
        x+=rasp*(.101f*sine(texture)+.053f*colorNoise(&breath,white(&state)));
        float thin=1-.67f*sq(sat(f/7300));
        place(bus,origin+i,x*level*thin*envelope,p);
    }
}
static void forestVoices(){
    // Call and answer at different distances. Vary the phrasing, breath
    // spacing and last pitch of each sequence.
    const float phrases[][5]={
        {-.16f,.72f,.013f,.92f,1.02f},{.66f,-.66f,.026f,1.04f,1.f},
        {2.85f,.58f,.015f,1.28f,.83f},{4.91f,-.39f,.021f,.94f,1.12f},
        {5.82f,.84f,.011f,1.22f,.86f},{8.57f,.51f,.019f,.84f,1.2f},
        {10.08f,-.75f,.023f,1.06f,.94f},{11.71f,.44f,.0116f,1.31f,.81f},
        {16.89f,-.77f,.009f,1.17f,1.07f},{18.91f,.73f,.015f,.94f,1.12f},
        {22.18f,-.58f,.010f,1.34f,.87f},{23.85f,.79f,.013f,.89f,1.05f},
        {28.94f,-.84f,.018f,1.11f,.98f}
    };
    LOOP(j,ARRAY_LEN(phrases)){
        float t=phrases[j][0],p=phrases[j][1],a=phrases[j][2],f=phrases[j][3],d=phrases[j][4];
        if(j%3==1){
            syllable(DAWN,t,.143f*d,p,a*.74f,2740*f,3380*f,2610*f,19,.45f);
            syllable(DAWN,t+.138f*d,.17f*d,p,a,2890*f,2550*f,2130*f,16,.65f);
            syllable(DAWN,t+.377f*d,.099f*d,p,a*.78f,2720*f,3580*f,3260*f,23,.62f);
            syllable(DAWN,t+.471f*d,.122f*d,p,a*.69f,3410*f,2880*f,2440*f,27,.91f);
        }else if(j%3==2){
            LOOP(k,5){
                float start=t+k*(.097f-.0021f*k)*d;
                float level=a*(.47f+.59f*sinf(k*.87f));
                syllable(DAWN,start,.079f*d,p,level,(3110-44*k)*f,2630*f,(2040+53*k)*f,28,.7f);
            }
        }else{
            syllable(DAWN,t,.182f*d,p,a*.83f,1980*f,2350*f,2780*f,13,.47f);
            syllable(DAWN,t+.239f*d,.115f*d,p,a,3250*f,2790*f,2130*f,18,.61f);
            syllable(DAWN,t+.365f*d,.099f*d,p,a*.74f,2920*f,3220*f,2690*f,22,.57f);
        }
    }
    LOOP(j,52){
        float start=randomIn(.03f,29.75f),p=randomIn(-.97f,.97f);
        float hz=randomIn(3650,6070),amp=randomIn(.00051f,.00235f);
        int n=3+hash(j*5372U)%8;
        float period=randomIn(.024f,.043f);
        Source position=locate(p,1);
        LOOP(k,n){
            float phase=0;
            int o=sample(start+period*k);
            int count=sample(period*.83f);
            float f0=hz*randomIn(.989f,1.015f);
            LOOP(i,count){
                float u=(float)i/count;
                float phase1=advance(&phase,f0*(1+.025f*u));
                place(DAWN,o+i,amp*sq(sinf(PI*u))*sine(phase1),position);
            }
        }
    }
}
// A loop of fractional length simulates a struck strand. Successive
// traversals lose high frequencies and the pitch relaxes with tension.
static void strand(int bus,float time,float pan,float hz,float decay,float gain,U id){
    float line[2048]={0};
    const int mask=2047;
    U localSeed=hash(id);
    float rate=RATE/hz,reflect=expf(-1.f/(hz*decay));
    float jolt=ran(&localSeed,.018f,.089f),wobble=ran(&localSeed,3.4f,7.4f);
    float pickup=rate*ran(&localSeed,.109f,.381f);
    float smear=ran(&localSeed,.46f,.78f);
    float last=0,pole=0;
    int start=sample(time);
    Filter tap=filter(minf(hz*3.18f,3960),1.31f);
    Filter cut=filter(hz*.87f,.76f);
    Source point=locate(pan,.71f);
    LOOP(i,sample(decay*6.63f)){
        float t=(float)i/RATE;
        float slope=rate*(1-jolt*expf(-27.4f*t)+.009f*sine(t*wobble))-.61f;
        int whole=(int)slope;
        float d=mix(line[(i-whole)&mask],line[(i-whole-1)&mask],slope-whole);
        float r=mix(d,last,.47f);
        last=d;
        pole+=smear*(r-pole);
        float u=sat(i/rate);
        float attack=i<rate?colorNoise(&tap,white(&localSeed))*sq(sinf(PI*u)):0;
        float value=attack+reflect*pole;
        line[i&mask]=value;
        float peak=line[(i-(int)pickup)&mask];
        float radiation=highPass(&cut,value-.78f*peak);
        place(bus,start+i,gain*radiation,point);
    }
}
// A tarsus excites several very short modes with different damping.
// The high partials are lost first. The foot lifts with a dry, quieter scrape.
static void foot(float time,float side,float power,float z,int rear){
    float base=randomIn(119,169)+.39f*(z+35)+37*rear;
    float p=side*(rear?.735f:.344f);
    Source source=locate(p,.62f);
    int origin=sample(time);
    float length=randomIn(.84f,1.18f);
    float scale=power*randomIn(.57f,1.19f);
    float tone=randomIn(.61f,1.19f);
    float phase=0,click=0;
    Filter spring=filter(379+2*base,3.93f);
    U state=hash(seed+=8961);
    LOOP(j,sample(.53f)){
        float t=(float)j/RATE;
        float x=advance(&phase,base*(.85f+.78f*expf(-72*t)));
        float y=advance(&click,(12*base)*(1+.26f*expf(-195*t)));
        float n=colorNoise(&spring,white(&state));
        float thud=.0097f*env(t,.0041f,.036f*length)*sine(x);
        float lap=.0061f*env(t,.0021f,.031f*length)*sine(x*2);
        float friction=.0146f*env(t,.0058f,.026f*length)*n;
        float point=.0089f*env(t,.00074f,.0053f*length)*sine(y);
        float pull=.0048f*env(t,.011f,.051f*length)*sine(base*2.18f*t+.19f);
        place(HOOKS,origin+j,scale*(thud+lap+tone*(friction+point)+pull),source);
    }
    rustle(HOOKS,time-.024f,scale*.0118f,p,2550,.99f,.014f,.015f);
    strand(HOOKS,time-.002f,p,base*2.12f,.039f*length,.0068f*scale,seed+53);
    strand(HOOKS,time+.014f,p*.759f,base*3.34f,.021f*length,.0043f*scale,seed+66);
    // A brush just before arrival and a settling scrape after it.
    rustle(HOOKS,time-.12f*length,scale*.0082f,p,.94f*base*9.f,1.39f,.046f,.045f);
    rustle(HOOKS,time+.027f*length,scale*.0076f,p,4420,1.3f,.013f,.039f);
    int count=2+(int)(rnd(&seed)*4);
    LOOP(i,count){
        float dt=randomIn(-.014f,.049f),frequency=randomIn(2500,6680);
        float level=scale*randomIn(.007f,.031f);
        float decay=randomIn(.0019f,.0056f);
        rustle(HOOKS,time+dt,level,p,frequency,1.28f,.00063f,decay);
    }
}
static void steps(){
    contactTimes();
    LOOP(i,contactCount){
        Contact a=contacts[i];
        float weight=a.pair?.531f:1.f;
        if(a.time>=0){
            foot(a.time,a.side,weight,a.z,a.pair);
            fprintf(stderr,"touch %6.3f  %s %s\n",a.time,a.side<0?"left":"right",a.pair?"side":"front");
        }
        if(a.lift>=0){
            float p=a.side*(a.pair?.83f:.42f);
            float f=randomIn(1390,2570);
            rustle(HOOKS,a.lift-.037f,.0097f*weight,p,f,1.86f,.032f,.043f);
            rustle(HOOKS,a.lift+.016f,.013f*weight,p,627,.91f,.0056f,.027f);
            rustle(HOOKS,a.lift+.031f,.0056f*weight,p,3620,1.83f,.009f,.027f);
        }
    }
    for(int side=-1;side<=1;side+=2)LOOP(pair,2){
        float end=restAt(side,pair)+.63f;
        foot(end,side,pair?.48f:.98f,-2,pair);
    }
    const float taps[][3]={{12.804f,-1,.75f},{14.211f,1,.68f},{16.254f,1,.96f},{21.181f,-1,.93f}};
    LOOP(i,ARRAY_LEN(taps)){
        const float* v1=taps[i];
        rustle(HOOKS,v1[0]-.61f,.011f,v1[1]*.61f,1320,1.62f,.021f,.059f);
        foot(v1[0],v1[1],v1[2],1,0);
    }
}
// The little chirrup at the centre of a liquid transient rises in pitch
// as the cavity collapses. A quieter, much lower mode conveys its mass.
static void plip(float time,float size,float p,float power){
    Source src=locate(p,.85f);
    float f0=1620.f/(.41f+size);
    float life=.0152f*(.31f+size);
    float osc=0,body=0,fizz=0;
    int origin=sample(time);
    float shift=randomIn(.74f,1.16f);
    Filter ring=filter(f0*1.12f,2.86f);
    U state=hash(seed+=7523);
    LOOP(j,sample(12*life)){
        float t=(float)j/RATE;
        float f=f0*(.69f+1.054f*(1-expf(-t/(life*1.06f))));
        float phase=advance(&osc,f*shift);
        float slow=advance(&body,f0*(.186f+.053f*smooth(0,2.1f*life,t)));
        float high=advance(&fizz,f*(1.66f+.29f*expf(-120*t)));
        float bubble=env(t,life*.163f,life);
        float thump=env(t,.00267f,life*2.23f);
        float tail=env(t,.0032f,.73f*life);
        float noiseBurst=colorNoise(&ring,white(&state));
        float y=bubble*(.64f*sine(phase)+.081f*sine(phase*2));
        y+=.23f*thump*sine(slow)+tail*(.139f*sine(high)+.359f*noiseBurst);
        place(DRIPS,origin+j,power*y,src);
    }
    rustle(DRIPS,time-.003f,power*.392f,p,f0*1.6f,1.65f,.0022f,life*.59f);
}
static void waterSounds(){
    plip(1.234f,.254f,.68f,.014f);
    plip(3.646f,.361f,-.52f,.019f);
    plip(5.814f,.128f,-.74f,.013f);
    rustle(DRIPS,6.914f,.017f,.49f,1964,1.23f,.26f,.196f);
    plip(7.218f,1.18f,.449f,.194f);
    rustle(DRIPS,7.215f,.027f,.434f,3994,1.6f,.0039f,.021f);
    rustle(DRIPS,7.220f,.021f,.411f,414,2.2f,.0059f,.031f);
    rustle(DRIPS,7.226f,.023f,.329f,1820,1.31f,.013f,.041f);
    plip(7.256f,.48f,.476f,.072f);
    plip(7.304f,.261f,.61f,.033f);
    // The same distribution and launch speeds as the 14 splash particles.
    U key=7218992;
    LOOP(i,14){
        float theta=ran(&key,0,TAU),vel=ran(&key,2,8);
        float h=ran(&key,5.5f,13.8f);
        float r=ran(&key,.014f,.074f);
        float life=h/23.f;
        float px=.276f+.084f*vel*life*cosf(theta);
        plip(7.22f+life,.073f+r*3.f,px,r*.392f);
    }
    plip(10.02f,.26f,-.71f,.018f);
    plip(12.249f,.15f,.395f,.016f);
    const float showers[]={15.37f,20.44f,25.05f};
    LOOP(m,ARRAY_LEN(showers)){
        LOOP(i,31){
            float u=randomIn(0,1);
            float start=showers[m]+u*(m?.78f:1.f);
            float pan=randomIn(-.84f,.84f);
            float size=randomIn(.11f,.34f);
            float power=randomIn(.004f,.014f);
            rustle(DRIPS,start,power*.67f,pan,2671,2.72f,.0027f,.009f);
            plip(start+.49f+size*.91f,size,pan,power);
        }
    }
    plip(24.941f,.798f,.11f,.151f);
    // The strand recoils as the large bead comes free.
    strand(DRIPS,24.944f,.135f,394,.14f,.019f,73344);
    strand(DRIPS,24.967f,.135f,1260,.11f,.009f,93344);
    rustle(DRIPS,25.07f,.021f,-.17f,1829,1.86f,.171f,.212f);
    plip(25.614f,.74f,-.699f,.125f);
    plip(25.678f,.208f,-.827f,.069f);
    plip(28.352f,.339f,.81f,.015f);
}
typedef struct {float time,x,z,speed,rate,decay,volume,f0;} Event;
static const Event waves[]={
    {4.52f,-16,-23,41,4.3f,2.05f,.31f,92},
    {7.22f,8.86f,-6.84f,26,3.04f,1.51f,1.0f,64},
    {9.28f,19,9,37,4.2f,1.52f,.66f,79},
    {11.35f,-12,13,45,5.1f,1.6f,.43f,94},
    {14.75f,19,14,62,3.9f,1.36f,1.08f,49},
    {20.12f,14,18,66,3.5f,1.6f,.91f,53},
    {24.85f,-11,11,58,3.48f,1.59f,1.14f,50}
};
static inline float waveDelay(const Event* e,float t){
    return sqrtf(sq(e->x)+sq(cameraZ(t)-e->z))/e->speed;
}
static void vibration(const Event* e){
    float at=e->time;
    LOOP(i,12)at=e->time+waveDelay(e,at);
    fprintf(stderr,"wave   %6.3f  arrives %6.3f\n",e->time,at);
    int start=sample(e->time);
    float pan=e->x/sqrtf(sq(e->x)+sq(e->z-cameraZ(e->time)));
    float travel=at-e->time;
    U key=(U)sample(at);
    float touch=e->time>13?.19f:.52f;
    strand(SILK,e->time,pan*.79f,e->f0*3.61f,.108f,.026f*touch*e->volume,key);
    strand(SILK,e->time+.019f,pan*.73f,e->f0*5.52f,.112f,.016f*touch*e->volume,key+9);
    strand(SILK,at-.014f,pan*.36f,e->f0*2.31f,.11f,.017f*e->volume,key+57);
    strand(SILK,at+.078f,-pan*.42f,e->f0*3.54f,.086f,.008f*e->volume,key+139);
    float line=0,wire=0,deep=0,mid=0,shiver=0,second=0;
    Filter fizz=filter(738,.81f),bass=filter(e->f0*2.38f,2.14f);
    U state=hash(seed+=3147);
    LOOP(i,sample(3.3f)){
        float t=(float)i/RATE;
        float u=t-travel;
        float progress=sat(t/travel);
        // The leading edge is heard at the source. Higher modes arrive
        // just before the pulse flexes the support below the camera.
        float strike=advance(&line,e->f0*(4.14f+.7f*expf(-t*17)));
        float top=advance(&wire,e->f0*(8.11f-1.05f*progress+.27f*expf(-t*29)));
        float a=env(t,.006f,.097f)*(.014f*sine(strike)+.0096f*sine(top));
        a+=.018f*env(t,.003f,.111f)*colorNoise(&fizz,white(&state));
        panTo(SILK,start+i,a*e->volume*(.38f+touch),.79f*pan);
        float gain=smooth(0,travel+.075f,t)*expf(-e->decay*maxf(0,u));
        float bending=.41f+.59f*sq(cosf(TAU*e->rate*u-.61f));
        float rush=.49f+.51f*gauss((u-.038f)*4.7f);
        float atEar=gain*(.5f*bending+.50f)*rush;
        float pitch=1.28f-.48f*smooth(-travel,.33f,u)+.067f*sinf(TAU*e->rate*u);
        float core=advance(&deep,e->f0*pitch);
        float m=advance(&mid,e->f0*(pitch*2.032f-.028f));
        float hi=advance(&shiver,e->f0*(pitch*3.296f+.07f));
        float vibrating=.069f*sine(core)+.053f*sine(m)+.025f*sine(hi);
        vibrating+=.033f*colorNoise(&bass,white(&state));
        float onset=smooth(-.022f,.012f,u);
        float sub=advance(&second,.66f*e->f0+expf(-maxf(0,u)*18.f)*44.f);
        float z=.14f*sine(sub)*onset*expf(-maxf(0,u)*6.47f);
        float placeInAir=.89f*pan*(1-1.31f*smooth(0,1.08f*travel,t));
        panTo(SILK,start+i,e->volume*atEar*vibrating,placeInAir);
        panTo(SILK,start+i,z*e->volume,.15f*placeInAir);
    }
    rustle(SILK,at-.032f,.021f*e->volume,.15f*pan,314,.81f,.048f,.093f);
}
// Low, elastic residue of the air pressure on the web. The two ears read
// opposite sides of a diameter centred below the eyes.
static void wake(){
    int first=sample(13.94f);
    LOOP(ch,2){
        float side=ch?1:-1;
        float phase=0,lag=0,tension=0,old=0,goal=0;
        U state=hash(seed+=7387U);
        Filter wood=filter(111+8*side,2.8f);
        for(int i=first;i<LENGTH;i++){
            float t=(float)i/RATE;
            if((i-first)%24==0){
                float z=cameraZ(t);
                float d=tremor(.93f*side,z,t+.006f)-tremor(.93f*side,z,t-.006f);
                old=goal;
                goal=clamp(fabsf(d)*5.66f,0,1.35f);
            }
            float slope=mix(old,goal,((i-first)%24)/24.f);
            lag+=.00079f*(slope-lag);
            tension+=.0013f*(lag-tension);
            float x=advance(&phase,56.67f+10.4f*tension+side*.71f+1.88f*sinf(8.1f*t));
            float throb=sinf(TAU*x)+.486f*sine(x*2);
            float fuzz=colorNoise(&wood,white(&state));
            float pressure=(.025f*throb+.018f*fuzz)*lag;
            panTo(SILK,i,pressure,side*.43f);
        }
    }
}
typedef struct {
    Filter body,air,flight,tip,fringe;
    U state;
} FeatherNoise;
static FeatherNoise wingNoise(float side){
    return (FeatherNoise){filter(77+side*6,1.49f),filter(176+side*9,1.18f),
        filter(491-side*47,1.21f),filter(1163+side*74,1.34f),filter(2980+side*216,.93f),
        hash(seed+=78391)};
}
static void airborne(){
    int first=sample(13.033f);
    FeatherNoise f[2]={wingNoise(-1),wingNoise(1)};
    U common=918825;
    Filter bass=filter(51,1.45f),mid=filter(119,1.22f),thrush=filter(271,2.36f);
    Filter bristle=filter(1521,1.54f);
    float carrier=0,warble=0,edgePhase=0,airfoil=0;
    for(int i=first;i<LENGTH;i++){
        float t=(float)i/RATE;
        Bird bird=flight(t);
        V delta=bird.head-v(0,2.3f,cameraZ(t));
        float distance=len(delta);
        float pan=clamp(delta[0]*1.19f/distance,-.83f,.83f);
        float apparent=powf(65/distance,1.08f);
        float proximity=smooth(.14f,1.16f,apparent);
        float drive=attack(t-.04f);
        float arriving=gate(13.13f,14.87f,15.29f,16.31f,t);
        float flutter=bird.phase;
        float rate=(beatAt(t+.002f)-beatAt(t-.002f))/(.004f*TAU);
        float braking=gate(13.31f,14.8f,15.12f,16.22f,t);
        float focus=1-.372f*gate(22.26f,23.72f,24.77f,25.42f,t)
                    -.221f*gate(16.49f,17.31f,19.15f,20.22f,t)
                    -.208f*gate(26.78f,27.55f,28.36f,29.44f,t);
        float volume=smooth(13.09f,14.43f,t)*(.066f+.91f*apparent)*(.537f+.591f*drive+.317f*arriving);
        float dither=noise1(t*7.69f+48.2f)-.5f;
        volume*=focus*(.97f+.149f*dither);
        // Slow-motion beats modulate both the air noise and the much
        // faster hum of the small feathers. The hum bends through braking.
        float down=powf(.5f+.5f*sinf(flutter-.174f),2.26f);
        float up=powf(.5f-.5f*sinf(flutter-.318f),3.04f);
        float stroke=.12f+.77f*down+.32f*up;
        float w=.73f*sinf(2*flutter+.23f)+.37f*cosf(flutter-.72f);
        float flutterHz=38.31f+1.58f*rate+9.61f*arriving+3.27f*drive;
        float speed=flutterHz*(1+.025f*w+.049f*dither+.013f*sinf(13.46f*t));
        float phi=advance(&carrier,speed);
        float phase=advance(&warble,speed*1.973f+1.43f*sinf(t*4.13f));
        float q=.021f*sinf(flutter+.08f)+.041f*dither;
        float tone=.068f*sine(phi+q)+.063f*sine(2*phi+.147f-1.28f*q);
        tone+=.030f*sine(3*phi-.22f+q)+.013f*sine(4*phi+.29f-q);
        tone+=.021f*sine(phase)+.0076f*sine(6*phi+.327f+3*q);
        float edge=advance(&edgePhase,speed*(6.7f+.11f*sinf(6.1f*t)+.071f*cosf(flutter)));
        float eddy=(sine(edge+.21f*sine(phi))+.28f*sine(edge*2+.071f*sine(phase)));
        tone+=.009f*eddy*(.6f+.21f*dither+.31f*stroke);
        float n=white(&common);
        float pressure=.041f*colorNoise(&bass,n)+.024f*colorNoise(&mid,n);
        float rasp=.011f*colorNoise(&thrush,n)*(.61f+.39f*sine(phase));
        // Distant wings have a thinner, brighter buzz that bends down as
        // the bird brakes. The low, turbulent wash takes over at close range.
        float nearField=advance(&airfoil,speed*3.018f+1.87f*sinf(t*5.71f));
        float whirr=.104f*sine(nearField)+.037f*sine(2*nearField+.121f*sine(phase))
                    +.017f*sine(3*nearField+.064f*sine(phase));
        float shimmer=whirr*(.144f+.284f*braking+.134f*(1-proximity));
        float voice=tone*(.86f+.378f*stroke)+pressure*(.39f+.68f*stroke)+rasp+shimmer;
        panTo(FLIGHT,i,volume*voice,pan*.85f);
        float passing=gauss((t-15.34f)*2.64f)+.51f*gauss((t-20.43f)*3.1f)
                       +.73f*gauss((t-25.27f)*3.61f);
        float airRush=colorNoise(&bristle,n)*.018f*passing;
        panTo(FLIGHT,i,airRush,pan);
        LOOP(j,2){
            float side=j?1.f:-1.f;
            FeatherNoise* wing=f+j;
            float airPhase=flutter-.29f+side*.19f;
            float left=powf(.5f+.5f*sinf(airPhase),3.81f);
            float right=powf(.5f-.5f*sinf(airPhase-.48f),4.31f);
            float push=(left+.384f*right)*(.9f+.34f*dither);
            float flick=powf(.5f+.5f*cosf(2*airPhase+.53f),5.01f);
            float air=white(&wing->state);
            float gust=.029f*colorNoise(&wing->body,air)+.018f*colorNoise(&wing->air,air);
            float vane=.0141f*colorNoise(&wing->flight,air)+.0074f*colorNoise(&wing->tip,air);
            float mist=.00378f*colorNoise(&wing->fringe,air);
            float flap=gust*(.28f+push);
            flap+=vane*(.041f+push+.27f*flick)*(.46f+.69f*proximity);
            flap+=mist*(.14f+.62f*push+.51f*flick)*proximity;
            float eyelet=.93f+.21f*side*proximity-.063f*side*cosf(airPhase);
            panTo(FLIGHT,i,volume*flap*eyelet,pan+side*(.22f+.366f*proximity));
        }
    }
    // Three stronger sweeps, synchronized with the large wave packets.
    const float swoops[][4]={{14.63f,15.388f,.79f,.045f},{19.978f,20.517f,-.27f,.031f},{24.68f,25.298f,.34f,.053f}};
    LOOP(j,ARRAY_LEN(swoops)){
        const float* a=swoops[j];
        float duration=a[1]-a[0];
        float p=a[2],amp=a[3];
        rustle(FLIGHT,a[0],amp,p,274,1.2f,duration,.83f);
        rustle(FLIGHT,a[1]-.16f,amp*.52f,-p*.37f,698,1.1f,.19f,.19f);
        rustle(FLIGHT,a[1]-.074f,amp*.68f,.03f,58,1.82f,.116f,.351f);
    }
    // The beak only opens twice. Leave space either side of each call.
    syllable(VOICE,17.363f,.107f,-.221f,.092f,2371,3421,2130,39,1.51f);
    syllable(VOICE,17.484f,.129f,-.226f,.086f,2941,2330,1719,51,1.21f);
    syllable(VOICE,27.692f,.153f,-.291f,.089f,2117,3271,1890,43,1.53f);
    syllable(VOICE,27.847f,.064f,-.31f,.047f,2221,2411,1714,36,1.46f);
}
// Diffuse returns from the grove. The first taps are deliberately sparse.
// Eight delay lines exchange energy through an orthogonal reflection.
static void forestReverb(){
    enum { LINES=8, CAPACITY=4096 };
    static float delay[LINES][CAPACITY];
    const int sizes[LINES]={1579,1801,2137,2351,2579,2999,3299,3803};
    float decay[LINES],state[LINES]={0};
    int cursor[LINES]={0};
    LOOP(j,LINES)decay[j]=powf(.001f,sizes[j]/(RATE*.874f));
    Filter bassCut[2]={filter(196,.714f),filter(196,.714f)};
    Filter trebleCut[2]={filter(5300,.69f),filter(5300,.69f)};
    LOOP(i,LENGTH){
        Frame in=returns.samples[i];
        float left=lowPass(&trebleCut[0],highPass(&bassCut[0],in.l));
        float right=lowPass(&trebleCut[1],highPass(&bassCut[1],in.r));
        returns.samples[i]=(Frame){left,right};
        float avg=0,l=0,r=0;
        LOOP(j,LINES){
            float x=delay[j][cursor[j]];
            state[j]+=(.36f+.025f*j)*(x-state[j]);
            avg+=state[j]*.25f;
            if(j&1)l+=x*(j&2?1:-1);else r+=x*(j&4?1:-1);
        }
        LOOP(j,LINES){
            float send=(j&2?right:left)+(j&4?-.23f:.23f)*(j&2?left:right);
            float fb=decay[j]*(avg-state[j]);
            delay[j][cursor[j]]=fb+send*((j%3)?.47f:-.47f);
            if(++cursor[j]>=sizes[j])cursor[j]=0;
        }
        if(i>714){l+=.59f*returns.samples[i-714].r;r+=.31f*returns.samples[i-623].l;}
        if(i>1276){r+=.41f*returns.samples[i-1276].l;l-=.29f*returns.samples[i-1119].r;}
        if(i>1968){r-=.24f*returns.samples[i-1968].l;l+=.36f*returns.samples[i-1633].r;}
        master.samples[i].l+=.44f*l;master.samples[i].r+=.44f*r;
    }
}
static float db(float x){return 20*log10f(maxf(1.e-9f,x));}
static void meter(Bus* track,const char* label){
    float peak=0;double energy[2]={0,0};
    LOOP(i,LENGTH){
        Frame f=track->samples[i];
        peak=maxf(peak,maxf(fabsf(f.l),fabsf(f.r)));
        energy[i>=LENGTH/2]+=.5*(sq(f.l)+sq(f.r));
    }
    fprintf(stderr,"%-8s  RMS %6.2f / %6.2f dBFS     peak %6.2f dBFS\n",label,
            db(sqrt(energy[0]*2/LENGTH)),db(sqrt(energy[1]*2/LENGTH)),db(peak));
}
static void masterBus(){
    const float levels[TRACK_COUNT]={.97f,1.28f,1.38f,1.17f,1.23f,.92f,.74f};
    const float sends[TRACK_COUNT]={.148f,.619f,.142f,.239f,.41f,.193f,.354f};
    LOOP(k,TRACK_COUNT){
        meter(&tracks[k],names[k]);
        LOOP(i,LENGTH){
            Frame f=tracks[k].samples[i];
            float l=levels[k]*f.l,r=levels[k]*f.r;
            master.samples[i].l+=l;master.samples[i].r+=r;
            returns.samples[i].l+=l*sends[k];returns.samples[i].r+=r*sends[k];
        }
    }
    forestReverb();
    Filter sub[2]={filter(27,.69f),filter(27,.69f)};
    Filter sheen[2]={filter(15300,.641f),filter(15300,.641f)};
    float volume=2.59f;
    LOOP(i,LENGTH){
        float t=(float)i/RATE;
        float fade=gate(0,.293f,29.585f,30.f,t);
        Frame f=master.samples[i];
        float l=lowPass(&sheen[0],highPass(&sub[0],f.l));
        float r=lowPass(&sheen[1],highPass(&sub[1],f.r));
        master.samples[i]=(Frame){volume*l*fade,volume*r*fade};
    }
    // Offline stereo-linked peak control. Ease into a peak over 5 ms,
    // then release over 74 ms. Silence remains exactly at the endpoints.
    static float limit[LENGTH];
    float reduction=0;
    for(int i=LENGTH-1;i>=0;i--){
        Frame f=master.samples[i];
        float peak=maxf(fabsf(f.l),fabsf(f.r));
        float needed=1-.805f/maxf(peak,.805f);
        reduction=maxf(needed,reduction*.99584f);
        limit[i]=reduction;
    }
    reduction=0;
    int limited=0;
    LOOP(i,LENGTH){
        reduction=maxf(limit[i],reduction*.999719f);
        float k=1-reduction;
        master.samples[i].l*=k;master.samples[i].r*=k;
        if(k<.997f)limited++;
    }
    fprintf(stderr,"reduction on %.2f percent of track\n",100.f*limited/LENGTH);
    meter(&master,"master");
}
static void le(FILE* out,U word,int count){LOOP(i,count)putc((word>>(8*i))&255,out);}
static void writeBus(const char* file,const Bus* audio){
    FILE* f=fopen(file,"wb");
    if(!f)die("cannot open %s\n",file);
    fwrite("RIFF",1,4,f);le(f,LENGTH*6+36,4);
    fwrite("WAVEfmt ",1,8,f);le(f,16,4);
    le(f,1,2);le(f,2,2);le(f,RATE,4);le(f,RATE*6,4);le(f,6,2);le(f,24,2);
    fwrite("data",1,4,f);le(f,LENGTH*6,4);
    U state=19741301;
    LOOP(i,LENGTH){
        Frame v1=audio->samples[i];
        LOOP(ch,2){
            float y=clamp(ch?v1.r:v1.l,-.99999f,.99999f);
            float dither=.5f*bell(&state);
            int q=lrintf(8388607*y+dither);
            le(f,(U)q,3);
        }
    }
    if(ferror(f)||fclose(f))die("output error in %s\n",file);
}
int main(int argc,char**argv){
    if(argc<2||argc>3||(argc==3&&strcmp(argv[2],"--stems")))die("Usage: ./sound FILE.wav [--stems]\n");
    atmosphere();forestVoices();steps();waterSounds();
    LOOP(i,ARRAY_LEN(waves))vibration(&waves[i]);
    wake();airborne();masterBus();
    writeBus(argv[1],&master);
    if(argc==3)LOOP(i,TRACK_COUNT){
        char file[64];snprintf(file,sizeof(file),"work/solo-%s.wav",names[i]);writeBus(file,&tracks[i]);
    }
    return 0;
}
