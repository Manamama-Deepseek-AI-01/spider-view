// SILK / procedural macro cinematography
#include "base.h"
#include "optics.h"
#include "aperture.h"
#include "forest.h"
#include "story.h"
#include "surface.h"
#include "understory.h"
#include "nearfield.h"
#include "water.h"
#include "web.h"
#include "spider.h"
#include "flight.h"
#include "portrait.h"
#include "feathers.h"
#include "contact.h"
#include "flightfeathers.h"
#include "motion.h"
#include "anatomy.h"
#include "air.h"
#include "bird.h"
static void render(V* plate){
    story(T);cam.halfW+=jitterX;cam.halfH+=jitterY;
    forest(plate);tick("forest");
    garden(plate);tick("understory");
    motes(plate,0);
    hummingbird(plate);
    motes(plate,1);
    numLines=numNodes=numLegs=0;
    if(quality>=2)spider(NULL);
    Surface front=screen(SS);weave(&front);tick("web");
    spider(&front);tick("legs");
    flatten(&front,plate,cocWeb,1);release(&front);tick("focus");
    shafts(plate,skyVisibility(cam.p));
    free(birdPlate);birdPlate=NULL;
    release(&plants);
}
static void frameName(char* dst,size_t size,const char* name,int frame){
    const char* percent=strchr(name,'%');
    int count;
    if(percent){
        const char* digits=percent+1;
        while(*digits>='0'&&*digits<='9')digits++;
        if(*digits!='d'||digits-percent>3||strchr(digits+1,'%'))die("Expected one integer format in the frame path\n");
        count=snprintf(dst,size,name,frame);
    }else count=snprintf(dst,size,"%s",name);
    if(count<0||(size_t)count>=size)die("Output path too long\n");
}
int main(int argc,char** argv){
    int first=0,last=-1,step=1,nthreads=24,frames=0,cacheOnly=0;
    const char* path="work/shot.png";
    for(int i=1;i<argc;i++){
        #define ARG(a) !strcmp(argv[i],a)
        if(ARG("-v")){verbose=1;continue;}
        if(ARG("-cache")){cacheOnly=1;continue;}
        if(i+1>=argc)die("option needs a value\n");
        if(ARG("-w"))W=atoi(argv[++i]);
        else if(ARG("-s"))SS=atoi(argv[++i]);
        else if(ARG("-q"))quality=atoi(argv[++i]);
        else if(ARG("-t"))T=atof(argv[++i]);
        else if(ARG("-d"))depth=atoi(argv[++i]);
        else if(ARG("-j"))nthreads=atoi(argv[++i]);
        else if(ARG("-e"))exposure=atof(argv[++i]);
        else if(ARG("-fps"))FPS=atoi(argv[++i]);
        else if(ARG("-o"))path=argv[++i];
        else if(ARG("-shutter"))shutter=atof(argv[++i]);
        else if(ARG("-wing"))wingShutter=atof(argv[++i]);
        else if(ARG("-n"))temporal=atoi(argv[++i]);
        else if(ARG("-m"))motionSamples=atoi(argv[++i]);
        else if(ARG("-step"))step=atoi(argv[++i]);
        else if(ARG("-a")){first=atoi(argv[++i]);frames=1;}
        else if(ARG("-b"))last=atoi(argv[++i]);
        else die("unknown option %s\n",argv[i]);
    }
    if(temporal<1||temporal>256||motionSamples<0||motionSamples>1024||W%16||W<64||W>7680||SS<1||SS>6||nthreads<1||step<=0||FPS<=0||(depth!=8&&depth!=10&&depth!=12&&depth!=16))die("bad arguments\n");
    if(last>first&&strcmp(path,"-")&&!strchr(path,'%'))die("Please supply a numbered output path such as work/%%04d.png\n");
    H=W*9/16;filmScale=W/1920.f;
    if((size_t)W*H*SS*SS>2147483647UL)die("image too large for surface indices\n");
    if(nthreads>0)omp_set_num_threads(nthreads);
    starttime=stamp=clocknow();
    makeEnvironment();
    if(cacheOnly){free(canopy);free(grove);return 0;}
    preparePupil();
    V* plate=mem((size_t)W*H,sizeof(V));
    V* sum=temporal>1?mem((size_t)W*H,sizeof(V)):NULL;
    if(wingShutter<0)wingShutter=shutter;
    if(last<0)last=first;
    for(int f=first;f<=last;f+=step){
        if(frames)T=(f+.5f)/FPS;
        double a=stamp=clocknow();
        char filename[2048];
        if(frames)frameName(filename,sizeof(filename),path,f);
        else snprintf(filename,sizeof(filename),"%s",path);
        frameT=T;
        // Stratify time and the two sensor coordinates separately. Use the
        // same sequence every frame to suppress stationary shimmer.
        if(sum)memset(sum,0,(size_t)W*H*sizeof(V));
        float inv=1.f/temporal;
        for(int k=0;k<temporal;k++){
            subframeOffset=(k+.5f)*inv-.5f;
            T=frameT+subframeOffset*shutter/FPS;
            if(temporal>1){
                float index=k-.5f*(temporal-1);
                jitterX=fract(.754877666f*index+.5f)-.5f;
                jitterY=fract(.569840296f*index+.5f)-.5f;
            }
            render(plate);
            if(sum){
                #pragma omp parallel for
                for(int i=0;i<W*H;i++)sum[i]+=plate[i]*inv;
            }
        }
        T=frameT;
        develop(sum?sum:plate,filename,f);
        tick("lens, write");
        fprintf(stderr,"frame %d  t=%.4f  %.3fs  total %.3fs\n",f,T,clocknow()-a,clocknow()-starttime);
    }
    releaseWings();free(blurScratch);
    free(plate);free(sum);free(pupils);free(canopy);free(grove);return 0;
}
