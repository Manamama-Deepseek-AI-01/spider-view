// Body frame and planned flight path. The head pivots on the cervical tract.
// Coordinates in the contour table are longitudinal station, half-width,
// dorsoventral half-depth and offset of the breast.
typedef struct {
    V head,F,S,D,B,hF,hS,hU;
    float yaw,nod,tilt,roll,turn,bank,hover,lean,phase,opening;
} Bird;
static Bird brd;
static inline float beatAt(float t){
    // Optical slow motion. Integrating the changes keeps wing angle continuous.
    float times[]={13.0f,14.75f,15.27f,16.55f,17.74f,19.58f,20.33f,21.6f,22.52f,23.8f,24.96f,25.5f,27.38f,28.6f,30.5f};
    float rates[]={18.75f,17.23f,8.45f,4.92f,3.97f,4.31f,7.94f,5.03f,3.22f,4.37f,10.65f,6.08f,3.44f,4.03f,5.09f};
    float sum=.376f;
    for(int k=1;k<ARRAY_LEN(times);k++){
        float len=times[k]-times[k-1];
        float u=sat((t-times[k-1])/len);
        sum+=len*(rates[k-1]*u+(rates[k]-rates[k-1])*(cub(u)-.5f*fourth(u)));
    }
    return sum*TAU;
}
static inline float twitch(float t,float a,float b,float dt){return ramp(a,a+dt,t)*ramp(b+dt,b,t);}
static Bird flight(float t){
    float approach=smooth(13.54f,15.66f,t);
    float first=1-smooth(13.49f,14.51f,t);
    float rush=1-ramp(14.33f,15.84f,t);
    float recoil=gate(15.71f,16.76f,17.6f,19.31f,t);
    float ease=gate(17.15f,18.95f,19.49f,20.71f,t);
    float scan=gate(19.36f,20.57f,21.16f,22.07f,t);
    float hover=gate(20.23f,21.57f,23.1f,24.78f,t);
    float dart=gate(23.69f,24.81f,25.01f,25.64f,t);
    float close=gate(24.87f,25.7f,26.93f,28.62f,t);
    float final=smooth(27.54f,29.16f,t);
    float phase=beatAt(t);
    float x=-.6f+152*first+136*rush+173*sq(first)-3.7f*gate(15.17f,15.86f,15.98f,16.73f,t)
               +6.4f*recoil+5.8f*ease-6.45f*scan-7*hover+8.7f*dart-.43f*close+3.3f*final;
    float y=23.18f+73*first+28*rush+5.7f*gate(14.72f,15.29f,15.46f,15.91f,t)
                +2.62f*recoil+3.2f*ease-1.55f*scan-.68f*hover+4.41f*dart-3.52f*close+2.55f*final;
    float z=55.f+165*first+157*rush+11.f*recoil+13.8f*ease-5.3f*scan+.7f*hover+14.6f*dart-11.71f*close+4.25f*final;
    x+=1.11f*sinf(1.96f*t)+.61f*sinf(3.53f*t+.73f)+.061f*cosf(phase);
    y+=.72f*sinf(2.92f*t)+.48f*sinf(5.28f*t+.31f)+.113f*sinf(phase+.07f);
    z+=1.63f*sinf(t*2.03f+.61f)+.55f*sinf(t*4.31f)+.11f*cosf(phase);
    float yaw=45+13*recoil+7*ease-20*scan-6*hover+6*dart-13*close+5*final+4.1f*sinf(1.47f*t);
    float lean=44.2f-24*rush+13*gate(15.21f,15.75f,15.95f,16.49f,t)
        +3.9f*sinf(2.09f*t+.47f)-5.1f*scan+5.7f*hover-8.4f*close+.69f*sinf(phase);
    float bank=-18*(1-approach)+8.2f*recoil+4*cosf(t*1.8f)+6.7f*scan-6.7f*dart-3.9f*close;
    float turn=12+6.4f*sinf(.84f*t)+7*rush+8.8f*recoil+8*hover+7*close
              -24*twitch(t,16.64f,17.29f,.23f)-12*twitch(t,18.33f,18.92f,.16f)
              +8.8f*twitch(t,19.34f,20.06f,.32f)-22*twitch(t,20.38f,21.48f,.24f)
              +17*twitch(t,22.43f,23.43f,.23f)-12*twitch(t,24.29f,24.82f,.28f)
              -20*twitch(t,25.47f,26.18f,.27f)+18*twitch(t,26.62f,27.73f,.25f)
              -7*twitch(t,28.35f,28.98f,.17f);
    float nod=-10+5.62f*sinf(1.43f*t)+1.16f*sinf(4.8f*t+.86f)
              +8*gate(15.23f,15.77f,16.27f,16.91f,t)-9*scan-8*close
              -6.2f*twitch(t,17.72f,18.55f,.33f)-11.5f*twitch(t,22.01f,22.47f,.19f)
              +6.8f*twitch(t,27.05f,27.82f,.27f);
    float tilt=3.1f*sinf(t*2.39f)+6*scan-8.5f*twitch(t,22.55f,23.26f,.29f)+7*close;
    float opening=gate(17.32f,17.41f,17.53f,17.68f,t)+.58f*gate(27.62f,27.74f,27.82f,28.f,t);
    yaw*=RAD;lean*=RAD;bank*=RAD;turn*=RAD;nod*=RAD;tilt*=RAD;
    V F=v(-sinf(yaw),0,-cosf(yaw)),S=v(cosf(yaw),0,-sinf(yaw));
    V D=-F*cosf(lean)-Y*sinf(lean),B=F*sinf(lean)-Y*cosf(lean);
    S=rot(S,D,bank);B=rot(B,D,bank);
    V hF=v(-sinf(yaw+turn)*cosf(nod),sinf(nod),-cosf(yaw+turn)*cosf(nod));
    V hS=rot(v(cosf(yaw+turn),0,-sinf(yaw+turn)),hF,tilt),hU=norm(cross(hS,hF));
    return (Bird){.head=v(x,y,z),.F=F,.S=S,.D=D,.B=B,.hF=hF,.hS=hS,.hU=hU,.yaw=yaw,.nod=nod,
            .tilt=tilt,.turn=turn,.bank=bank,.hover=approach,.lean=lean,.phase=phase,.opening=opening};
}
static inline V headPos(float ax,float height,float side){
    return brd.head+brd.hF*ax+brd.hU*height+brd.hS*side;
}
static inline V bodyPos(float along,float belly,float side){
    return brd.head+brd.D*along+brd.B*belly+brd.S*side;
}
static inline V articulate(V p,float u){
    if(u>12.1f)return brd.head+p;
    V restForward=(-brd.D+brd.B)*.70710678f;
    V restUp=(-brd.D-brd.B)*.70710678f;
    V q=brd.hF*dot(p,restForward)+brd.hU*dot(p,restUp)+brd.hS*dot(p,brd.S);
    float w=smooth(12.f,-1.7f,u);
    V d=blend(p,q,w);
    return brd.head+d*(1+1.37f*w*(1-w)*(1-cosf(brd.turn)));
}
static inline V contour(float u){
    static const V data[]={
        {-7.62f,.04f,.05f,.06f},{-7.4f,1.66f,1.78f,.12f},{-6.9f,2.91f,3.1f,.19f},
        {-6.f,4.33f,4.63f,.28f},{-4.75f,5.44f,5.92f,.28f},{-3.f,6.43f,6.93f,.21f},
        {-1.f,6.98f,7.49f,.18f},{1.f,7.09f,7.55f,.09f},{3.f,6.92f,7.46f,-.01f},
        {5.f,6.77f,7.32f,.04f},{7.5f,6.94f,7.52f,.27f},{10.f,7.42f,8.01f,.8f},
        {13.3f,8.15f,8.73f,1.08f},{16.5f,8.53f,9.13f,1.17f},{19.6f,8.28f,8.91f,1.04f},
        {22.6f,7.47f,8.12f,.73f},{26.2f,6.18f,6.65f,.28f},{30.f,4.63f,4.75f,-.23f},
        {33.5f,3.41f,3.27f,-.69f},{36.74f,1.97f,1.75f,-1.1f},{38.5f,.03f,.04f,-1.54f}
    };
    int high=ARRAY_LEN(data)-1,low=0;
    while(high-low>1){int m=(high+low)/2;if(data[m][0]>u)high=m;else low=m;}
    V b=data[low],c=data[high],a=data[maxi(0,low-1)],d=data[mini(ARRAY_LEN(data)-1,high+1)];
    float s=sat((u-b[0])/(c[0]-b[0]));
    float h=c[0]-b[0];
    V t0=(c-a)*(h/(c[0]-a[0])),t1=(d-b)*(h/(d[0]-b[0]));
    return b+(t0+((3.f*(c-b)-2.f*t0-t1)+(2.f*(b-c)+t0+t1)*s)*s)*s;
}
static inline V bodySurf(float u,float phi){
    V section=contour(u);
    float a=cosf(phi),b=sinf(phi),k=section[3]+section[2]*a;
    float fullness=.12f*gauss((u-15.2f)/5.91f)*sq(a);
    // Expansion of the throat follows the two little calls. The much
    // smaller motion behind it is the contraction of the flight muscles.
    fullness+=.414f*brd.opening*gauss((u-7.74f)/3.5f)*sq(sat(a+.1f));
    fullness+=gauss((u-15.79f)/5.44f)*(.062f*cosf(brd.phase-.92f)+.071f*sinf(T*6.5f))*sq(a);
    float f=-.7f*u+.715f*k,h=-.715f*u-.70f*k;
    float crown=smooth(1.5f,6.2f,h)*smooth(12,1,u);
    float taper=gauss((h-.47f)/2.61f)*smooth(3.55f,7.4f,f);
    float breast=gate(1,8.2f,16.1f,26,u);
    V restF=(-brd.D+brd.B)*.70710678f;
    V restU=(-brd.D-brd.B)*.70710678f;
    V localP=brd.D*(u-2.28f*smooth(2,17,u))+brd.B*(k+fullness+breast*(.74f+.95f*a))
          +brd.S*((section[1]+.76f*breast)*b)+restF*(taper*1.52f)-restU*(crown*.86f);
    localP-=brd.B*(3.27f*smooth(22,38,u));
    return articulate(localP,u);
}
static inline V bodyNormal(float u,float phi){
    V da=bodySurf(u+.022f,phi)-bodySurf(u-.022f,phi);
    V db=bodySurf(u,phi+.0034f)-bodySurf(u,phi-.0034f);
    return norm(cross(db,da));
}
static float cocBird(float z){
    float b=focusBird;
    float a=.652f*cam.focal*fabsf(1/maxf(2,z)-1/birdFocus);
    float c=.084f*cam.focal*fabsf(1/maxf(2,z)-1/cam.focus);
    return maxf(0,mix(c,a,b)-.55f*filmScale);
}
