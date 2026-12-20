// Integrate the wings over a shutter interval. The body depth remains the
// holdout, so the nearer wing can cross it while the far wing passes behind.
static int motionSamples=0;
static Surface samples[12];
static V *tailLayer,*frontLayer,*wingTemp;
static float *nearest;
static void releaseWings(void){
    LOOP(i,12)release(&samples[i]);
    free(nearest);free(tailLayer);free(frontLayer);free(wingTemp);
}
static void wingBlur(Surface* body,V* portrait,float span){
    int n=motionSamples;
    if(!n)return;
    int batch=mini(12,mini(n,omp_get_max_threads()));
    // Buffers persist across the exposure. A depth of zero denotes an
    // untouched pixel, so unoccupied colour memory needs no clearing.
    if(!tailLayer){
        tailLayer=mem(W*H,sizeof(V));frontLayer=mem(W*H,sizeof(V));wingTemp=mem(W*H,sizeof(V));
        nearest=mem(W*H,sizeof(float));
        for(int i=0;i<batch;i++)samples[i]=screen(1);
    }else{
        memset(tailLayer,0,W*H*sizeof(V));memset(frontLayer,0,W*H*sizeof(V));
    }
    for(int i=0;i<batch;i++)samples[i].eye=cam;
    float inv=1.f/n;
    int ss=body->ss,w=body->w;
    #pragma omp parallel for
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        float a=body->z[(y*ss+ss/2)*w+x*ss+ss/2];
        nearest[y*W+x]=a>0?a:birdFocus+5.f;
    }
    for(int first=0;first<n;first+=batch){
        int num=mini(n-first,batch);
        #pragma omp parallel for num_threads(batch) schedule(static,1)
        for(int j=0;j<num;j++){
            Surface* s=&samples[j];
            memset(s->z,0,W*H*sizeof(float));
            float f=((first+j+.5f)*inv-.5f);
            float phase=beatAt(frameT+(subframeOffset+f/temporal)*span);
            int detail=quality>=3?2:(quality>1||motionSamples<7)?1:0;
            wing(s,phase,-1,detail);
            wing(s,phase,1,detail);
        }
        #pragma omp parallel for schedule(static,4)
        for(int y=0;y<H;y++){
            for(int j=0;j<num;j++){
                Surface* s=&samples[j];
                for(int x=0;x<W;x++){
                    int k=y*W+x;
                    float z=s->z[k];
                    if(!z)continue;
                    V color=s->color[k];
                    V* dest=z<nearest[k]?frontLayer:tailLayer;
                    dest[k]+=color*inv;
                }
            }
        }
    }
    float blurRadius=filmScale*(.98f+2.7f*(1-focusBird));
    V* tmp=wingTemp;
    int r=maxi(1,(int)roundf(blurRadius));
    boxBlur(tmp,tailLayer,W,H,r);boxBlur(tailLayer,tmp,W,H,r);
    boxBlur(tmp,frontLayer,W,H,r);boxBlur(frontLayer,tmp,W,H,r);
    #pragma omp parallel for
    for(int i=0;i<W*H;i++){
        V front=frontLayer[i],back=tailLayer[i],color=portrait[i];
        portrait[i]=front+color*(1-front[3])+back*(1-color[3]);
    }
    tick("shutter");
}
