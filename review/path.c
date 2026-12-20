// Follow the large dewdrop as it detaches, in viewport coordinates.
// Use the same launch, gravity and offsets as suspendedLens() in web.h.
#define main render_main
#include "../src/film.c"
#undef main

int main(void){
    W=3840;
    H=2160;
    filmScale=2.f;
    V a=lensKnot();
    puts("frame,t,x,y,z,radiusPixels,defocusPixels,birdX,birdY,birdDistance");
    for(int f=0;f<1800;f++){
        T=(f+.5f)/60;
        story(T);
        brd=flight(T);
        const float release=24.935f;
        float dt=maxf(0,T-release);
        if(dt>1.15f)break;
        V p=webPoint(a[0],a[2],minf(T,release))-Y*.102f;
        p+=v(-3.65f,11.34f,-8.08f)*dt-Y*(19.86f*sq(dt));
        if(dot(p-cam.p,cam.f)<=.1f)break;
        V q=project(&cam,p),r=project(&cam,brd.head);
        printf("%d,%.6f,%.6f,%.6f,%.4f,%.3f,%.3f,%.6f,%.6f,%.4f\n",f,T,
               q[0]/W,q[1]/H,q[2],.494f*cam.focal/q[2],cocWeb(q[2]),
               r[0]/W,r[1]/H,dist(cam.p,brd.head));
    }
    return 0;
}
