static void hummingbird(V* plate){
    birdPlate=NULL;
    if(T<13.38f)return;
    brd=flight(T);
    birdFocus=dot(headPos(1.8f,.42f,7.74f)-cam.p,cam.f)+.65f;
    Surface bird=screen(SS);
    tail(&bird);if(!motionSamples){wing(&bird,brd.phase,-1,quality);wing(&bird,brd.phase,1,quality);}tick("wings");
    smoothBody(&bird);tick("body");
    featherCoat(&bird);tick("feathers");
    loralFeathers(&bird);shoulderCoverts(&bird);
    if(quality)transmitted(&bird);
    beak(&bird);eyes(&bird);tuckedFeet(&bird);
    tick("portrait");
    if(quality)contactLight(&bird);
    tick("occlusion");
    birdPlate=mem(W*H,sizeof(V));
    flatten(&bird,birdPlate,cocBird,0);
    if(motionSamples)wingBlur(&bird,birdPlate,wingShutter/FPS);
    // Keep the sharp reflection field for water. Defocus the entire bird,
    // including moving wings, as the main lens pulls onto the airborne bead.
    V* subject=birdPlate;
    float radius=.108f*cam.focal*fabsf(1/cam.focus-1/birdFocus)*brace;
    if(radius>.82f){
        subject=mem(W*H,sizeof(V));
        discBlur(subject,birdPlate,W,H,radius);
        float f=smooth(.82f,2.19f,radius);
        if(f<1){
            #pragma omp parallel for
            for(int i=0;i<W*H;i++)subject[i]=blend(birdPlate[i],subject[i],f);
        }
    }
    #pragma omp parallel for
    for(int i=0;i<W*H;i++)plate[i]=over(subject[i],plate[i]);
    if(subject!=birdPlate)free(subject);
    release(&bird);tick("bird");
}
