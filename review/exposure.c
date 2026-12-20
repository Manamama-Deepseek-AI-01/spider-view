// How far can an in-focus point of silk move during a 4K exposure?
#define main original_main
#include "../src/film.c"
#undef main
typedef struct { V p;float radius; } Sample;
static Sample startPoints[SPOKES*(RINGS+1)];
static float positions[SPOKES*(RINGS+1)];
static int compare(const void* x,const void* y){
    float a=*(const float*)x,b=*(const float*)y;
    return a<b?-1:a>b?1:0;
}
int main(){
    W=3840;H=2160;filmScale=2.f;
    printf("frame,t,count,maxBlur,median,p95,p99,maxEffective\n");
    for(int i=0;i<1800;i++){
        float t=(i+.5f)/60;
        int count=0;float m=0;
        for(int b=0;b<=1;b++){
            T=t+(b-.5f)*.305f/60;
            story(T);
            for(int j=0;j<SPOKES;j++)for(int k=0;k<=RINGS;k++){
                V a=webKnot(j,k);
                V p=project(&cam,webPoint(a[0],a[2],T));
                int index=j*(RINGS+1)+k;
                float blur=cocWeb(p[2]);
                if(!b){startPoints[index]=(Sample){p,blur};continue;}
                Sample q=startPoints[index];
                if(p[2]<1||q.p[2]<1||p[0]<0||p[0]>W||p[1]<0||p[1]>H)continue;
                float length=sqrtf(sq(p[0]-q.p[0])+sq(p[1]-q.p[1]));
                m=maxf(m,length);
                float size=cam.focal*(j?.008f:.015f)/p[2];
                float width=sqrtf(.79f+sq(size*1.58f)+sq(blur+q.radius)*.35f);
                positions[count++]=length/width;
            }
        }
        if(!count)return 1;
        qsort(positions,count,sizeof(float),compare);
        printf("%d,%.5f,%d,%.4f,%.4f,%.4f,%.4f,%.4f\n",i,t,count,m,positions[count/2],positions[95*count/100],positions[99*count/100],positions[count-1]);
    }
}
