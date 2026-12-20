// Linear-light lens and sensor model.
static V* blurScratch;
static size_t scratchCount;
static void boxBlur(V* dst,V* src,int w,int h,int radius){
    if(radius<=0){memcpy(dst,src,(size_t)w*h*sizeof(V));return;}
    size_t count=(size_t)w*h;
    if(scratchCount<count){scratchCount=count;blurScratch=extend(blurScratch,sizeof(V)*count);}
    V* tmp=blurScratch;float s=1.f/(radius*2+1);
    #pragma omp parallel for
    for(int y=0;y<h;y++){
        V* p=src+w*y;V* q=tmp+w*y;V a=p[0]*((float)radius+1);
        for(int i=1;i<=radius;i++)a+=p[mini(i,w-1)];
        for(int x=0;x<w;x++){q[x]=a*s;a+=p[mini(w-1,x+radius+1)]-p[maxi(0,x-radius)];}
    }
    // Process a strip of neighbouring columns together so a filter reads
    // full cache lines, including on the second, vertical pass.
    enum { strip = 128 };
    #pragma omp parallel for
    for(int x=0;x<w;x+=strip){
        int span=mini(w-x,strip);
        V sums[strip];
        for(int k=0;k<span;k++)sums[k]=tmp[x+k]*((float)radius+1);
        for(int i=1;i<=radius;i++){
            V* p=tmp+x+mini(i,h-1)*w;
            for(int k=0;k<span;k++)sums[k]+=p[k];
        }
        for(int y=0;y<h;y++){
            V *next=tmp+x+mini(h-1,y+radius+1)*w;
            V *prev=tmp+x+maxi(0,y-radius)*w;
            V *out=dst+x+y*w;
            for(int k=0;k<span;k++){out[k]=sums[k]*s;sums[k]+=next[k]-prev[k];}
        }
    }
}
// Integrate the horizontal chords of the entrance pupil. Prefix sums
// give the inner spans, the edge pixels retain their fractional coverage.
static inline float diskArea(float r,float x){
    x=clamp(x,-r,r);
    return x*sqrtf(maxf(0,sq(r)-sq(x)))+sq(r)*asinf(x/r);
}
static void discBlur(V* dst,V* src,int w,int h,float r){
    int radius=(int)ceilf(r-.5f);
    if(radius<=0){memcpy(dst,src,(size_t)w*h*sizeof(V));return;}
    V* tmp=mem((w+1)*h,sizeof(V));
    #pragma omp parallel for
    for(int y=0;y<h;y++){
        V a=ZERO;V* p=tmp+(w+1)*y;
        for(int x=0;x<w;x++){a+=src[y*w+x];p[x+1]=a;}
    }
    #pragma omp parallel for schedule(dynamic,4)
    for(int y=0;y<h;y++){
        V* out=dst+y*w;memset(out,0,sizeof(V)*w);float wt=0;
        for(int dy=-radius;dy<=radius;dy++){
            int yy=maxi(0,mini(y+dy,h-1));
            V* p=tmp+yy*(w+1);
            V* in=src+yy*w;
            float height=minf(r,dy+.5f)-maxf(-r,dy-.5f);
            if(height<.0001f)continue;
            float length=(diskArea(r,dy+.5f)-diskArea(r,dy-.5f))/height;
            if(length<=0)continue;
            wt+=length*height;
            if(length<=1){
                for(int x=0;x<w;x++)out[x]+=in[x]*(height*length);
                continue;
            }
            int n=(int)(length*.5f+.5f);
            float fraction=length*.5f+.5f-n;
            for(int x=0;x<w;x++){
                int a=maxi(0,x-n+1),b=mini(w,x+n);
                V lights=p[b]-p[a];
                lights+=(in[maxi(0,x-n)]+in[mini(w-1,x+n)])*fraction;
                if(x<n-1)lights+=in[0]*(float)(n-1-x);
                if(x+n>w)lights+=in[w-1]*(float)(x+n-w);
                out[x]+=lights*height;
            }
        }
        float inv=1/wt;for(int x=0;x<w;x++)out[x]*=inv;
    }
    free(tmp);
}
// Scatter a field of premultiplied samples to circular apertures.
// The difference buffer avoids traversing the disk interior for every pixel.
typedef struct {int w,h;V *sharp,*diff;} Defocus;
static Defocus bokeh(int w,int h){
    return (Defocus){w,h,mem(w*h,sizeof(V)),mem((w+2)*h,sizeof(V))};
}
static void resolve(Defocus* d,V* dst,int mode){
    int w=d->w,h=d->h;
    #pragma omp parallel for
    for(int y=0;y<h;y++){
        V sum=ZERO;V* p=d->diff+y*(w+2);
        for(int x=0;x<w;x++){
            int i=y*w+x;sum+=p[x];V s=sum+d->sharp[i];
            if(s[3]>1.00001f)s*=1/s[3];
            if(mode==0)dst[i]=s;
            if(mode==1)dst[i]=over(s,dst[i]);
            if(mode==2)dst[i]+=s;
        }
    }
    free(d->diff);free(d->sharp);*d=(Defocus){0};
}
static V* soften(V* img,int w,int h,int k,float r){
    int ww=w/k,hh=h/k;
    V* out=mem(ww*hh,sizeof(V));V* buffer=mem(ww*hh,sizeof(V));
    float m=1.f/(k*k);
    #pragma omp parallel for
    for(int y=0;y<hh;y++)for(int x=0;x<ww;x++){
        V a=ZERO;
        for(int j=0;j<k;j++)for(int i=0;i<k;i++){
            V p=img[(y*k+j)*w+x*k+i];
            float L=vmax(p);a+=p*(sat((L-.55f)*.8f)/(1+L*.024f));
        }
        out[y*ww+x]=a*m;
    }
    boxBlur(buffer,out,ww,hh,maxi(1,r/k));boxBlur(out,buffer,ww,hh,maxi(1,r/k));
    free(buffer);return out;
}
static inline float shoulder(float a){
    a=maxf(0,a);
    return (a*(2.1f*a+.19f))/(a*(2.08f*a+.93f)+.195f);
}
static inline V grade(V a){
    a=clamped(a,0,2000);
    V b=a*v(1.017f,1.00f,.965f);
    float m=vmax(b);
    V film=v(shoulder(b[0]),shoulder(b[1]),shoulder(b[2]));
    if(m>.00001f)film=blend(film,b*(shoulder(m)/m),.17f*smooth(7,.5f,m)+.035f);
    return desat(film,1.045f)+v(.0016f,.0032f,.0047f);
}
static float exposure=1;
static void develop(V* plate,const char* path,int frame){
    int n=W*H;
    // Small diffraction footprint before sensor sampling. This damps moiré
    // on the white breast and on the fine bands of the support thread.
    if(quality>=2){
        V* temp=mem(n,sizeof(V));
        float a=.134f*smooth(.38f,1.92f,filmScale);
        #pragma omp parallel for
        for(int i=0;i<n;i++){
            int x=i%W;
            temp[i]=plate[i]*(1-2*a)+(plate[i-(x>0)]+plate[i+(x+1<W)])*a;
        }
        #pragma omp parallel for
        for(int i=0;i<n;i++){
            plate[i]=temp[i]*(1-2*a)+(temp[i-(i>=W?W:0)]+temp[i+(i+W<n?W:0)])*a;
        }
        free(temp);
    }
    V* tight=soften(plate,W,H,2,filmScale*4.5f);
    V* bloom=soften(plate,W,H,4,filmScale*18.f);
    V* glow=soften(plate,W,H,8,filmScale*65.f);
    int outputDepth=depth==8?8:16;
    int stride=1+W*3*(outputDepth/8);
    unsigned char* img=mem(stride*H,1);
    #pragma omp parallel for
    for(int i=0;i<n;i++){
        int y=i/W,x=i-y*W;
        float u=(x+.5f-W*.5f)/(W*.5f),v1=(y+.5f-H*.5f)/(W*.5f),r2=u*u+v1*v1;
        float a1=.48f*filmScale*r2;
        V p=plate[i];
        p[0]=bilinear(plate,W,H,x+u*a1,y+v1*a1)[0];
        p[2]=bilinear(plate,W,H,x-u*a1,y-v1*a1)[2];
        V g=bilinear(tight,W/2,H/2,x*.5f-.25f,y*.5f-.25f)*.069f;
        g+=bilinear(bloom,W/4,H/4,x*.25f-.375f,y*.25f-.375f)*.071f;
        g+=bilinear(glow,W/8,H/8,x*.125f-.4375f,y*.125f-.4375f)*.098f;
        p+=g*v(1.05f,.92f,.75f);
        float vignette=1.f/(1+.24f*r2+.28f*r2*r2);
        V c=grade(p*(exposure*vignette));
        U seed=(U)i+(U)frame*357335U;
        float grain=bell(&seed)*(.0038f+minf(.004f,lum(c)*.006f));
        unsigned char* d=img+y*stride+1+x*3*(outputDepth/8);
        for(int k=0;k<3;k++){
            float f=sat(powf(maxf(0,c[k]),.45455f)+grain+sym(&seed)*.0016f);
            if(depth==8)*d++=(int)(255*f+.5f);
            else{
                int q=(int)(((1<<depth)-1)*f+.5f);
                if(depth<16)q=(q<<(16-depth))|(q>>(2*depth-16));
                *d++=q>>8;*d++=q;
            }
        }
    }
    free(tight);free(bloom);free(glow);
    if(!strcmp(path,"-")){
        for(int y=0;y<H;y++)if(fwrite(img+y*stride+1,1,stride-1,stdout)!=(size_t)stride-1)die("pipe closed\n");
    }else png(path,img,W,H,outputDepth);
    free(img);
}
