// Non-rendering camera probes. Units are fractions of the frame dimensions.
#define main original_main
#include "../src/film.c"
#undef main
static V proj(V p){V q=project(&cam,p);return v(q[0]/W,q[1]/H,q[2]);}
static void out(V p){printf(",%.5f,%.5f,%.5f",p[0],p[1],p[2]);}
int main(){
    puts("t,hubx,huby,hubz,lx,ly,lz,rx,ry,rz,headx,heady,headz,tipx,tipy,tipz,crownx,crowny,crownz,bellyx,bellyy,bellyz,eyeX,eyeY,eyeZ,glance,sway");
    for(int i=0;i<1800;i++){
        T=(i+.5f)/60;story(T);brd=flight(T);
        printf("%.5f",T);
        out(proj(webPoint(0,0,T)));
        float lift;out(proj(tarsusTarget(-1,0,&lift)));out(proj(tarsusTarget(1,0,&lift)));
        out(proj(brd.head));
        out(proj(billPos(.997f,0,0)));
        V top=v(0,1e6,0),bottom=ZERO;
        for(float u=-7.56f;u<25;u+=.33f)for(float phi=0;phi<TAU;phi+=.18f){
            V p=proj(bodySurf(u,phi));
            if(p[1]<top[1])top=p;
            if(p[1]>bottom[1])bottom=p;
        }
        out(top);out(bottom);out(proj(headPos(1.84f,.48f,6.65f)));
        printf(",%.5f,%.5f\n",brd.turn+brd.yaw,shake);
    }
}
