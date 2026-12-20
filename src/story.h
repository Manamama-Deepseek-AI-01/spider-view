// Continuous take. Camera follows a radial support, then lifts at the hub.
// The trigonometric wave field is sampled by silk, dewdrops, tarsi and camera.
static inline float beatAt(float t);
#include "steps.h"
static inline float attack(float t){
    return .42f*smooth(13.68f,15.42f,t)+.42f*gate(14.82f,15.86f,17.1f,18.91f,t)
        +.46f*gate(19.46f,20.7f,22.0f,23.4f,t)+.58f*gate(24.25f,25.6f,26.49f,27.58f,t)
        +.18f*gate(27.88f,28.7f,29.5f,30.67f,t);
}
static inline float packet(float x,float z,float sx,float sz,float time,float vel,float freq,float damp,float width){
    float r=sqrtf(sq(x-sx)+sq(z-sz));
    float t=time-r/vel;
    if(t<=0||t>3.6f)return 0;
    return smooth(0,width,t)*sinf(t*TAU*freq)*expf(-damp*t)/(1+.011f*r);
}
static inline float tremor(float x,float z,float t){
    float a=.031f*sinf(.22f*x-.26f*z+2.67f*t)+.053f*sinf(.062f*x+.095f*z-1.37f*t);
    a+=.22f*packet(x,z,-16,-23,t-4.52f,41,4.3f,2.05f,.12f);
    a-=.97f*packet(x,z,8.86f,-6.84f,t-7.22f,26,3.04f,1.51f,.062f);
    a+=.87f*packet(x,z,19,9,t-9.28f,37,4.2f,1.52f,.07f);
    a+=.41f*packet(x,z,-12,13,t-11.35f,45,5.1f,1.6f,.14f);
    if(t>13){
        float u=t-15.3f;
        float q=attack(t-.005f*sqrtf(sq(x-8)+sq(z-8)));
        float theta=TAU*(1.96f*u-.251f*sinf(2.39f*u)-.059f*sinf(6.3f*u));
        float d=sqrtf(sq(x-12)+sq(z-18)+.1f);
        float b=.48f*sinf(theta+.314f*z-.12f*x)+.233f*sinf(1.43f*theta-.288f*d+.15f*x)
               +.072f*sinf(2.16f*theta+.494f*z+.327f*x)+.38f*sinf(4.6f*u+.089f*z+.11f*x);
        // A pressure wave from each stroke rides on the larger standing modes.
        if(t>14.31f)b+=.157f*cosf(beatAt(t-.012f*d)-.13f*x+.41f)*smooth(14.31f,15.61f,t);
        a+=q*b;
        a+=1.2f*packet(x,z,19,14,t-14.75f,62,3.9f,1.36f,.075f);
        a+=.72f*packet(x,z,14,18,t-20.12f,66,3.5f,1.6f,.12f);
        a+=1.27f*packet(x,z,-11,11,t-24.85f,58,3.48f,1.59f,.09f);
    }
    return a;
}
static inline V webPoint(float x,float z,float t){
    float r2=sq(x)+sq(z),r=sqrtf(r2);
    float swing=tremor(x,z,t)*smooth(76,48,r);
    float y=.044f*z+.046f*x+.00133f*r2+.00036f*x*z;
    y+=.16f*sinf(x*.101f+1)*sinf(z*.175f)+.12f*sinf(.085f*x-.14f*z);
    y+=.063f*noise2(x*.32f,z*.32f)+footLoad(x,z);
    y-=smooth(1,47,z)*(.116f*z+.00082f*r2);
    return v(x+.07f*swing,y+swing,z+.062f*swing);
}
static inline V guide(float z,float t){return webPoint(0,z,t);}
static inline float cameraZ(float t){
    return -51.5f+walkDistance(t)+.52f*smooth(11.82f,13.8f,t)-.42f*smooth(15.28f,16.12f,t)
        +.23f*smooth(19,21.4f,t)-.34f*smooth(24.86f,25.37f,t);
}
static float focusBird,brace,shake,birdFocus;
static void story(float t){
    prepareLoads(t);
    float d=walkDistance(t),z=cameraZ(t);
    float cycle=TAU*(d/4.6f+.24f);
    float walking=gate(-.17f,.66f,10.05f,11.59f,t)*(1-gate(6.95f,7.57f,8.24f,8.84f,t));
    float track=smooth(11.88f,15.85f,t);
    focusBird=ramp(14.15f,15.77f,t);
    // Crouch into the eye of the web before the final gust, then follow
    // the lifting bead out of the focal plane and back up to the bird.
    float crouch=gate(22.83f,23.86f,24.77f,25.44f,t);
    brace=gate(23.13f,23.96f,25.215f,25.506f,t);
    float w=attack(t);
    V base=guide(z,t);
    float hit=.5f*tremor(0,z,t-.037f)+.25f*tremor(0,z,t-.064f)+.25f*tremor(0,z,t-.011f);
    shake=hit;
    float dx=.072f*sinf(cycle)*walking+.055f*sinf(1.34f*t)+.085f*sinf(6.74f*t)*w;
    float lift=.05f*sinf(2*cycle+.41f)*walking+.036f*cosf(2.06f*t);
    float height=2.45f+.37f*gate(1.23f,3.68f,5.3f,7.85f,t)+1.09f*gate(7.64f,10.74f,11.35f,13.96f,t)-.53f*track;
    V p=base+v(dx,height+lift+.77f*(hit-tremor(0,z,t))-.19f*hit-.447f*crouch,.054f*cosf(cycle)*walking);
    float pitch=-.218f-.081f*gate(.45f,2.82f,4.12f,6.42f,t)+.086f*gate(4.88f,6.91f,7.61f,9.2f,t)
             -.22f*gate(7.72f,10.45f,11.43f,13.98f,t)+.382f*track+.024f*gate(16.62f,19,23,26,t);
    float yaw=.142f-.317f*smooth(.74f,3.71f,t)+.31f*smooth(4.07f,7.26f,t)
             +.236f*gate(6.68f,7.56f,8.34f,10.03f,t)-.281f*smooth(9.68f,11.43f,t)
             +.44f*smooth(11.56f,14.79f,t)-.236f*smooth(14.4f,16.32f,t)-.054f*gate(15.21f,15.67f,15.97f,16.49f,t)
             -.093f*gate(18.16f,20.58f,21.9f,24.54f,t)-.082f*gate(24.7f,26.18f,27.9f,30.98f,t);
    float roll=-2.4f*sinf(t*1.04f+.45f)+1.26f*cosf(.48f*t)+.41f*cosf(cycle)*walking;
    pitch+=.027f*gate(14.76f,15.55f,15.97f,16.47f,t)+.008f*track;
    pitch-=.121f*crouch;
    roll-=2.17f*crouch;
    pitch+=.004f*sinf(2*cycle)*walking+.005f*sinf(t*2.96f)+.013f*hit+.0031f*w*sinf(t*39);
    yaw+=.005f*cosf(cycle)*walking+.004f*sinf(t*1.73f)+.008f*hit;
    roll+=hit*.93f+w*.52f*sinf(9.7f*t);
    float fWeb=8.15f+2.23f*gate(.75f,3.05f,3.56f,5.44f,t)+6.62f*gate(6.24f,7.18f,7.57f,9.42f,t)
               -1.24f*gate(9.25f,10.42f,11.52f,12.66f,t)+4.7f*smooth(11.93f,14.59f,t);
    float focus=1/mix(1/fWeb,1/55.f,focusBird);
    float beadDepth=9.29f-8.11f*clamp(t-24.935f,0,.48f);
    focus=1/mix(1/focus,1/beadDepth,brace);
    float aperture=.094f-.051f*focusBird+.082f*brace;
    float fov=71+3.2f*smooth(5,10,t)-4.5f*smooth(12.06f,16.75f,t)+1.3f*sinf(t*.87f);
    cam=lens(p,polar(yaw,pitch),roll,fov+3.71f*crouch,focus,aperture);
}
