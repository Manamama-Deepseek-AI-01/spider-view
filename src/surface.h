// Projection, depth testing and optics shared by all foreground geometry.
typedef struct {
    int w,h,ss;
    Camera eye;
    V* color;
    float* z;
} Surface;
static Surface screen(int ss){
    size_t n=(size_t)W*H*ss*ss;
    Surface s={W*ss,H*ss,ss,supersample(cam,ss),mem(n,sizeof(V)),mem(n,sizeof(float))};
    return s;
}
static void release(Surface* s){free(s->color);free(s->z);*s=(Surface){0};}
static inline int nearer(Surface* s,int i,float z){return s->z[i]==0||s->z[i]>z;}
static inline void paint(Surface* s,int i,float z,V c,float a){
    if(a<.0001f)return;
    a=sat(a);
    V src=opaque(c)*a;
    if(nearer(s,i,z)){
        s->color[i]=s->z[i]>0?over(src,s->color[i]):src;
        s->z[i]=z;
    }else if(s->color[i][3]<.9999f)s->color[i]=over(s->color[i],src);
}
static inline void point(Surface* s,int x,int y,float z,V c){
    int i=y*s->w+x;if(nearer(s,i,z)){s->color[i]=opaque(c);s->z[i]=z;}
}
// Analytic coverage for tapered subpixel lines. Both points in supersampled pixels.
static void line2(Surface* s,V p,V q,float r0,float r1,V c0,V c1,float alpha){
    float x0=p[0],x1=q[0],y0=p[1],y1=q[1],dx=x1-x0,dy=y1-y0;
    int swap=fabsf(dx)<fabsf(dy);
    if(swap){SWAP(float,x0,y0);SWAP(float,x1,y1);SWAP(float,dx,dy);}
    int w=swap?s->h:s->w,h=swap?s->w:s->h;
    float r=maxf(.05f,maxf(r0,r1)),l=sqrtf(sq(dx)+sq(dy)+1e-12f),il2=1/(l*l);
    if(minf(x0,x1)>w+r+1||maxf(x0,x1)<-1-r||minf(y0,y1)>h+r+1||maxf(y0,y1)<-1-r)return;
    int xStart=maxi(0,(int)floorf(minf(x0,x1)-r-.75f)),xEnd=mini(w-1,(int)ceilf(maxf(x0,x1)+r));
    float slope=dy/(dx+1e-13f),wide=(r+.6f)*sqrtf(1+slope*slope);
    for(int x=xStart;x<=xEnd;x++){
        float ax=x+.5f-x0,cy=y0+ax*slope;
        int ya=maxi(0,(int)floorf(cy-wide)),yb=mini(h-1,(int)ceilf(cy+wide-.5f));
        for(int y=ya;y<=yb;y++){
            float ay=y+.5f-y0,t=sat((ax*dx+ay*dy)*il2);
            float radius=mix(r0,r1,t);
            float d2=sq(ax-dx*t)+sq(ay-dy*t);if(d2>sq(radius+.5f))continue;
            float coverage=minf(2*radius,radius+.5f-sqrtf(d2));
            int i=swap?x*s->w+y:y*s->w+x;
            float z=(p[2]*q[2])/mix(q[2],p[2],t);
            paint(s,i,z,blend(c0,c1,t),alpha*sat(coverage));
        }
    }
}
static inline void hair(Surface* s,V a,V b,float r,float rb,V ca,V cb,float alpha){
    const Camera* c=&s->eye;
    float da=dot(a-c->p,c->f),db=dot(b-c->p,c->f);
    if(da<.09f&&db<.09f)return;
    if(da<.09f)a=blend(a,b,(.09f-da)/(db-da));
    if(db<.09f)b=blend(b,a,(.09f-db)/(maxf(da,.09f)-db));
    V p=project(c,a),q=project(c,b);
    line2(s,p,q,c->focal*r/p[2],c->focal*rb/q[2],ca,cb,alpha);
}
// Opaque triangle with perspective-correct per-vertex lighting.
static inline void tri2(Surface* s,V a,V b,V c,V ca,V cb,V cc){
    if(a[2]<=.05f||b[2]<=.05f||c[2]<=.05f)return;
    float x0=a[0],y0=a[1],x1=b[0],y1=b[1],x2=c[0],y2=c[1];
    int xl=maxi(0,(int)ceilf(minf(x0,minf(x1,x2))-.5f));
    int xr=mini(s->w-1,(int)floorf(maxf(x0,maxf(x1,x2))-.5f));
    int yl=maxi(0,(int)ceilf(minf(y0,minf(y1,y2))-.5f));
    int yr=mini(s->h-1,(int)floorf(maxf(y0,maxf(y1,y2))-.5f));
    if(xl>xr||yl>yr)return;
    float ax=x1-x0,ay=y1-y0,bx=x2-x0,by=y2-y0,det=ax*by-ay*bx;
    if(fabsf(det)<1e-9f)return;
    float m=1/det,u0=by*m,u1=-bx*m,v0=-ay*m,v1=ax*m;
    float za=1/a[2],zb=1/b[2],zc=1/c[2];
    V A=ca*za,B=cb*zb,C=cc*zc;
    for(int j=yl;j<=yr;j++){
        float yu=(j+.5f-y0)*u1,yv=(j+.5f-y0)*v1;
        for(int i=xl;i<=xr;i++){
            float dx=i+.5f-x0,u=dx*u0+yu,w=dx*v0+yv,t=1-w-u;
            if(u<-.000002f||w<-.000002f||t<-.000002f)continue;
            int index=j*s->w+i;float z=1/(t*za+u*zb+w*zc);
            if(nearer(s,index,z)){
                s->z[index]=z;s->color[index]=opaque((A*t+B*u+C*w)*z);
            }
        }
    }
}
static inline void quad2(Surface* s,V a,V b,V c,V d,V ca,V cb,V cc,V cd){
    tri2(s,a,b,c,ca,cb,cc);tri2(s,a,c,d,ca,cc,cd);
}
static inline void quad(Surface* s,V a,V b,V c,V d,V ca,V cb,V cc,V cd){
    quad2(s,project(&s->eye,a),project(&s->eye,b),project(&s->eye,c),project(&s->eye,d),ca,cb,cc,cd);
}
static float cocWeb(float z){
    float d=fabsf(1/maxf(.35f,z)-1/cam.focus)*cam.focal*cam.aperture;
    return minf(54*filmScale,maxf(0,d-.34f*filmScale));
}
static float cocZero(float z){return 0;}
static inline void focusBand(Surface* s,Defocus* d,float (*blur)(float),int top,int bottom,int pad){
    const int ss=s->ss;
    const float w=1.f/(ss*ss);
    int first=maxi(0,top-pad),end=mini(H,bottom+pad);
    for(int y=first;y<end;y++)for(int x=0;x<W;x++){
        V light=ZERO;
        float z=0;
        int k=y*W+x;
        if(ss==1){
            light=s->color[k];
            if(light[3]<1e-6f)continue;
            z=s->z[k];
        }else{
            for(int j=0;j<ss;j++){
                int base=(y*ss+j)*s->w+x*ss;
                for(int i=0;i<ss;i++){
                    int ii=base+i;
                    V color=s->color[ii];
                    if(color[3]<=0)continue;
                    light+=color;z+=s->z[ii]*color[3];
                }
            }
            if(light[3]<1e-6f)continue;
            z/=light[3];
            light*=w;
        }
        float r=blur(z);
        bool inside=y>=top&&y<bottom;
        if(r<.76f){
            if(inside)d->sharp[k]+=light;
        }else{
            float f=smooth(.76f,1.65f,r);
            if(inside&&f<1)d->sharp[k]+=light*(1-f);
            blurPoint(d,x,y,maxf(1.18f,r),light*f,top,bottom);
        }
    }
}
static void flatten(Surface* s,V* dst,float (*blur)(float),int mode){
    Defocus d=bokeh(W,H);
    // Each band owns its output rows. The overlap consists only of reads,
    // preserving the same accumulation order for any OpenMP thread count.
    int bands=mini(omp_get_max_threads(),maxi(1,H/296));
    int pad=mode==1?(int)ceilf(54*filmScale+2):MAX_COC;
    #pragma omp parallel for schedule(static,1) num_threads(bands)
    for(int b=0;b<bands;b++)focusBand(s,&d,blur,b*H/bands,(b+1)*H/bands,pad);
    resolve(&d,dst,mode);
}
