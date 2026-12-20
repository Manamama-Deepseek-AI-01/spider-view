// Pixel-area integration of each horizontal chord of a disk. Tabulating
// the integral preserves total radiance as a highlight goes out of focus.
#define INDEX_STEPS 32
#define MAX_COC 220
typedef struct {
    float reach[MAX_COC+1];
    float factor;
    int last;
} Pupil;
static Pupil* pupils;
static void preparePupil(){
    int count=MAX_COC*INDEX_STEPS;
    pupils=mem(count+1,sizeof(Pupil));
    for(int k=1;k<=count;k++){
        Pupil* p=&pupils[k];
        float r=(float)k/INDEX_STEPS;
        p->last=mini(MAX_COC,(int)floorf(r+.5f));
        float sum=0;
        for(int y=0;y<=p->last;y++){
            float a=maxf(0,(diskArea(r,y+.5f)-diskArea(r,y-.5f))*.5f);
            p->reach[y]=a;sum+=a*(y?4:2);
        }
        p->factor=1/maxf(.00001f,sum);
    }
}
static inline void blurPoint(Defocus* lens,int x,int y,float r,V energy,int top,int bottom){
    int idx=mini(MAX_COC*INDEX_STEPS,(int)(r*INDEX_STEPS+.5f));
    const Pupil* p=pupils+idx;
    int w=lens->w;
    V e=energy*p->factor;
    int start=maxi(-p->last,top-y),end=mini(p->last,bottom-1-y);
    for(int j=start;j<=end;j++){
        float dx=p->reach[abs(j)];
        float a=maxf(0,x+.5f-dx),b=minf(w,x+.5f+dx);
        int l=(int)a,u=(int)b;
        V* d=lens->diff+(w+2)*(y+j);
        V fl=e*(a-l),fr=e*(b-u);
        d[l]+=e-fl;d[l+1]+=fl;d[u]-=e-fr;d[u+1]-=fr;
    }
}
