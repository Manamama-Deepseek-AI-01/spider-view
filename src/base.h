// All distances in the set are in millimetres. The camera faces +Z, +Y is up.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <omp.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>

typedef float V __attribute__((vector_size(16)));
typedef uint32_t U;
#define v(x,y,z) ((V){(x),(y),(z),0})
#define c4(x,y,z,w) ((V){(x),(y),(z),(w)})
#define gray(x) v(x,x,x)
#define ZERO ((V){0,0,0,0})
#define X v(1,0,0)
#define Y v(0,1,0)
#define Z v(0,0,1)
#define PI 3.14159265358979323846f
#define TAU 6.2831853071795864769f
#define RAD .01745329251994329577f
#define LOOP(i,n) for(int i=0;i<(n);++i)
#define ARRAY_LEN(a) ((int)(sizeof(a)/sizeof((a)[0])))
#define lerp(a,b,t) ((a)+((b)-(a))*(t))
#define SWAP(type,a,b) do{type tmp_swap_=(a);(a)=(b);(b)=tmp_swap_;}while(0)
static inline float minf(float a,float b){return a<b?a:b;}
static inline float maxf(float a,float b){return a>b?a:b;}
static inline int mini(int a,int b){return a<b?a:b;}
static inline int maxi(int a,int b){return a>b?a:b;}
static inline float clamp(float a,float l,float h){return maxf(l,minf(h,a));}
static inline float sat(float t){return clamp(t,0,1);}
static inline float sq(float t){return t*t;}
static inline float cub(float t){return t*t*t;}
static inline float fourth(float t){return sq(sq(t));}
static inline float fract(float a){return a-floorf(a);}
static inline float mix(float a,float b,float t){return lerp(a,b,t);}
static inline float herm(float t){return t*t*(3-2*t);}
static inline float smooth(float a,float b,float t){return herm(sat((t-a)/(b-a)));}
static inline float ramp(float a,float b,float t){float u=sat((t-a)/(b-a));return cub(u)*(u*(u*6-15)+10);}
static inline float gate(float a,float b,float c,float d,float t){return smooth(a,b,t)*smooth(d,c,t);}
static inline float gauss(float t){return expf(-t*t);}
static inline V opaque(V a){a[3]=1;return a;}
static inline V rgb(V a){a[3]=0;return a;}
static inline V blend(V a,V b,float t){return lerp(a,b,t);}
static inline V over(V a,V b){return a+b*(1.f-a[3]);}
static inline float dot(V a,V b){V d=a*b;return d[0]+d[1]+d[2];}
static inline float len2(V a){return dot(a,a);}
static inline float len(V a){return sqrtf(len2(a));}
static inline float dist(V a,V b){return len(a-b);}
static inline V norm(V a){return a*(1.f/sqrtf(len2(a)+1e-25f));}
static inline V cross(V a,V b){return v(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]);}
static inline V perp(V a){return norm(cross(a,fabsf(a[1])<.9f?Y:X));}
static inline V refl(V d,V n){return d-n*(2*dot(d,n));}
static inline V rot(V a,V n,float ang){float s=sinf(ang),c=cosf(ang);return a*c+cross(n,a)*s+n*(dot(a,n)*(1-c));}
static inline V spin(V a,float theta){float s=sinf(theta),c=cosf(theta);return v(a[0]*c+a[2]*s,a[1],a[2]*c-a[0]*s);}
static inline float lum(V a){return .2126f*a[0]+.7152f*a[1]+.0722f*a[2];}
static inline float vmax(V a){return maxf(a[0],maxf(a[1],a[2]));}
static inline V desat(V a,float s){return blend(gray(lum(a)),a,s);}
static inline V clamped(V a,float lo,float hi){return v(clamp(a[0],lo,hi),clamp(a[1],lo,hi),clamp(a[2],lo,hi));}
static inline V bez(V a,V b,V c,float t){return a*sq(1-t)+b*(2*t*(1-t))+c*sq(t);}
static inline V bez4(V a,V b,V c,V d,float t){return a*cub(1-t)+b*(3*t*sq(1-t))+c*(3*sq(t)*(1-t))+d*cub(t);}
static inline V spline(V a,V b,V c,V d,float t){return b+((c-a)+((2.f*a-5.f*b+4.f*c-d)+(-a+3.f*b-3.f*c+d)*t)*t)*(.5f*t);}
static inline U hash(U i){i^=i>>16;i*=0x7feb352dU;i^=i>>15;i*=0x846ca68bU;return i^(i>>16);}
static inline float rand01(U i){return (hash(i)>>8)*5.960464478e-8f;}
static inline float rnd(U* state){*state+=0x9e3779b9U;return rand01(*state);}
static inline float ran(U* state,float a,float b){return mix(a,b,rnd(state));}
static inline float sym(U* state){return rnd(state)*2-1;}
static inline float bell(U* state){float a=rnd(state),b=rnd(state);return (a+b-1)*2;}
static inline float noise1(float a){U x=(int)floorf(a);return mix(rand01(x),rand01(x+1),herm(fract(a)));}
static inline float noise2(float a,float b){
    U x=(int)floorf(a),y=(int)floorf(b),i=x+y*912391U;float s=herm(fract(a)),t=herm(fract(b));
    return mix(mix(rand01(i),rand01(i+1),s),mix(rand01(i+912391),rand01(i+912392),s),t);
}
static inline float fbm(float a,float b){return noise2(a,b)*.53f+noise2(a*2.11f+47,b*2.11f)*.27f+noise2(a*4.03f,b*4.03f+27)*.14f+noise2(a*8.1f,b*8.1f)*.06f;}
static void die(const char* s,...){va_list args;va_start(args,s);vfprintf(stderr,s,args);va_end(args);exit(1);}
static void* mem(size_t n,size_t size){void* p=calloc(n,size);if(!p)die("Cannot allocate %zu bytes\n",n*size);return p;}
static void* extend(void* p,size_t n){p=realloc(p,n);if(!p)die("Cannot grow to %zu bytes\n",n);return p;}
static double clocknow(){return omp_get_wtime();}
static double starttime,stamp;
static int verbose=0;
static void tick(const char* s){if(verbose){double now=clocknow();fprintf(stderr,"%s %.3fs  [%.3f]\n",s,now-stamp,now-starttime);stamp=now;}}

// Minimal PNG writer, 8-bit RGB or 16-bit RGB. zlib supplies only compression.
extern int compress2(unsigned char*,unsigned long*,const unsigned char*,unsigned long,int);
extern unsigned long compressBound(unsigned long);
extern unsigned long crc32(unsigned long,const unsigned char*,unsigned int);
static void put32(FILE* f,U x){putc(x>>24,f);putc(x>>16,f);putc(x>>8,f);putc(x,f);}
static void chunk(FILE* f,const char* tag,void* buf,size_t n){
    put32(f,n);fwrite(tag,1,4,f);unsigned long crc=crc32(0,(const unsigned char*)tag,4);
    if(n){fwrite(buf,1,n,f);crc=crc32(crc,buf,n);}put32(f,crc);
}
static void png(const char* path,unsigned char* raw,int w,int h,int depth){
    char tmp[2112];
    snprintf(tmp,sizeof(tmp),"%s.%ld.part",path,(long)getpid());
    FILE* f=fopen(tmp,"wb");if(!f)die("Cannot write %s (%s)\n",tmp,strerror(errno));
    const unsigned char sig[]={137,80,78,71,13,10,26,10};
    unsigned char hdr[]={w>>24,w>>16,w>>8,w,h>>24,h>>16,h>>8,h,depth,2,0,0,0};
    fwrite(sig,1,8,f);chunk(f,"IHDR",hdr,13);
    // Reversible horizontal PNG predictor. Work backwards so every
    // subtraction uses the original bytes of the preceding pixel.
    int bpp=3*(depth/8),stride=w*bpp+1;
    #pragma omp parallel for
    for(int y=0;y<h;y++){
        unsigned char *row=raw+y*stride;
        row[0]=1;
        for(int i=stride-1;i>bpp;i--)row[i]-=row[i-bpp];
    }
    unsigned long n=(w*3*(depth/8)+1)*h,z=compressBound(n);
    unsigned char* b=mem(z,1);if(compress2(b,&z,raw,n,2))die("compression failed\n");
    chunk(f,"IDAT",b,z);chunk(f,"IEND",NULL,0);free(b);
    int error=ferror(f);if(fclose(f)||error||rename(tmp,path))die("output error %s\n",path);
}

typedef struct {V p,r,u,f;float focal,halfW,halfH,focus,aperture;} Camera;
static int W=960,H=540,SS=2,quality=1,FPS=30,depth=8;
static float T,filmScale;
static Camera cam;
static V sun,sunTint,skyTint;
static float shutter=0,wingShutter=-1,frameT,subframeOffset;
static float jitterX,jitterY;
static int temporal=1;
static inline V polar(float yaw,float alt){
    return v(cosf(alt)*sinf(yaw),sinf(alt),cosf(alt)*cosf(yaw));
}
static inline V local(const Camera* c,V a){return v(dot(a,c->r),dot(a,c->u),dot(a,c->f));}
static inline V unlocal(const Camera* c,V a){return c->r*a[0]+c->u*a[1]+c->f*a[2];}
static inline V project(const Camera* c,V a){
    V p=local(c,a-c->p);float s=c->focal/p[2];
    return v(c->halfW+p[0]*s,c->halfH-p[1]*s,p[2]);
}
static inline V sight(const Camera* c,float x,float y){
    return norm(c->f+c->r*((x-c->halfW)/c->focal)-c->u*((y-c->halfH)/c->focal));
}
static inline Camera lens(V p,V dir,float roll,float hfov,float focus,float aperture){
    Camera c={.p=p,.f=norm(dir),.halfW=W*.5f,.halfH=H*.5f,.focus=focus,.aperture=aperture};
    c.focal=c.halfW/tanf(hfov*RAD*.5f);c.r=rot(norm(cross(Y,c.f)),c.f,roll*RAD);c.u=cross(c.f,c.r);
    return c;
}
static inline Camera supersample(Camera c,int k){
    c.halfW*=k;c.halfH*=k;c.focal*=k;return c;
}
static inline V bilinear(V* data,int w,int h,float x,float y){
    x=clamp(x,0,w-1.001f);y=clamp(y,0,h-1.001f);int i=(int)x,j=(int)y;V* a=data+j*w+i;
    return blend(blend(a[0],a[1],x-i),blend(a[w],a[w+1],x-i),y-j);
}
