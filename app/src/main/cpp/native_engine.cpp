#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <cmath>
#include <algorithm>
#include <vector>
#include <cstring>
#include <array>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "MoonDestiny", __VA_ARGS__)

static GLuint program=0, vao=0, vbo=0, terrainVao=0, terrainVbo=0;
static GLsizei terrainVertexCount=0;
static GLint uMvp=-1, uModel=-1, uColor=-1, uLight=-1;
static int width=1,height=1;
static float playerX=0, playerZ=0, camYaw=0, camPitch=0.22f, anim=0;
static float chakra=1.0f, attackFlash=0, missionTime=0;
static float health=1.0f, dayClock=0.30f;
static float stamina=1.0f, dodgeTime=0.0f, invulnTime=0.0f;
static int scrolls=0;
static bool sprinting=false;
static bool moving=false;
static bool joystickActive=false;
static float stickX=0, stickY=0, lastX=0,lastY=0;
static int activeMission=0;
static int missionProgress=0;
static int defeated=0;
static bool missionComplete=false;
static bool burstFlash=false;
static bool worldIntro=false;

struct Enemy { float x,z,hp; int type; bool alive; };
static Enemy enemies[] = {
    { 2.8f,-5.0f,1.0f,0,true }, { -6.0f,-14.0f,1.0f,0,true },
    { 9.0f,-21.0f,1.25f,1,true }, { -12.0f,-30.0f,1.25f,1,true },
    { 24.0f,-18.0f,1.5f,2,true }, { 30.0f,-30.0f,1.5f,2,true }
};

static const char* VS=R"(
#version 300 es
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
uniform mat4 uMVP; uniform mat4 uModel;
out vec3 vNormal; out vec3 vWorld;
void main(){ vec4 w=uModel*vec4(aPos,1.0); vWorld=w.xyz; vNormal=mat3(uModel)*aNormal; gl_Position=uMVP*w; })";
static const char* FS=R"(
#version 300 es
precision highp float;
in vec3 vNormal; in vec3 vWorld;
uniform vec4 uColor; uniform vec3 uLight;
out vec4 frag;
void main(){
 vec3 N=normalize(vNormal),L=normalize(uLight);
 float diff=max(dot(N,L),0.0);
 vec3 V=normalize(vec3(0.0,5.0,8.0)-vWorld),H=normalize(L+V);
 float spec=pow(max(dot(N,H),0.0),42.0)*0.28;
 float hemi=0.25+0.30*max(N.y,0.0);
 vec3 col=uColor.rgb*(hemi+diff*0.72)+vec3(spec);
 float fog=smoothstep(18.0,58.0,length(vWorld.xz));
 col=mix(col,vec3(0.12,0.18,0.31),fog*0.72);
 frag=vec4(col,uColor.a);
})";

static GLuint shader(GLenum t,const char*s){GLuint x=glCreateShader(t);glShaderSource(x,1,&s,nullptr);glCompileShader(x);GLint ok=0;glGetShaderiv(x,GL_COMPILE_STATUS,&ok);if(!ok){char b[1024];glGetShaderInfoLog(x,1024,nullptr,b);LOGI("shader %s",b);}return x;}
static void ident(float*m){for(int i=0;i<16;i++)m[i]=0;m[0]=m[5]=m[10]=m[15]=1;}
static void mul(float*o,const float*a,const float*b){for(int c=0;c<4;c++)for(int r=0;r<4;r++){o[c*4+r]=0;for(int k=0;k<4;k++)o[c*4+r]+=a[k*4+r]*b[c*4+k];}}
static void perspective(float*m,float fov,float asp,float n,float f){for(int i=0;i<16;i++)m[i]=0;float q=1/tanf(fov*.5f);m[0]=q/asp;m[5]=q;m[10]=(f+n)/(n-f);m[11]=-1;m[14]=(2*f*n)/(n-f);}
static void lookAt(float*m,float ex,float ey,float ez,float cx,float cy,float cz){
 float fx=cx-ex,fy=cy-ey,fz=cz-ez,fl=sqrtf(fx*fx+fy*fy+fz*fz);fx/=fl;fy/=fl;fz/=fl;
 float sx=-fz,sy=0,sz=fx,sl=sqrtf(sx*sx+sz*sz);sx/=sl;sz/=sl;
 float ux=sy*fz-sz*fy,uy=sz*fx-sx*fz,uz=sx*fy-sy*fx;
 ident(m);m[0]=sx;m[4]=sy;m[8]=sz;m[1]=ux;m[5]=uy;m[9]=uz;m[2]=-fx;m[6]=-fy;m[10]=-fz;
 m[12]=-(sx*ex+sy*ey+sz*ez);m[13]=-(ux*ex+uy*ey+uz*ez);m[14]=fx*ex+fy*ey+fz*ez;
}
static void cube(){
 const float p[][6]={
 {-0.5,-0.5,0.5,0,0,1},{0.5,-0.5,0.5,0,0,1},{0.5,0.5,0.5,0,0,1},{-0.5,-0.5,0.5,0,0,1},{0.5,0.5,0.5,0,0,1},{-0.5,0.5,0.5,0,0,1},
 {0.5,-0.5,-0.5,0,0,-1},{-0.5,-0.5,-0.5,0,0,-1},{-0.5,0.5,-0.5,0,0,-1},{0.5,-0.5,-0.5,0,0,-1},{-0.5,0.5,-0.5,0,0,-1},{0.5,0.5,-0.5,0,0,-1},
 {-0.5,-0.5,-0.5,-1,0,0},{-0.5,-0.5,0.5,-1,0,0},{-0.5,0.5,0.5,-1,0,0},{-0.5,-0.5,-0.5,-1,0,0},{-0.5,0.5,0.5,-1,0,0},{-0.5,0.5,-0.5,-1,0,0},
 {0.5,-0.5,0.5,1,0,0},{0.5,-0.5,-0.5,1,0,0},{0.5,0.5,-0.5,1,0,0},{0.5,-0.5,0.5,1,0,0},{0.5,0.5,-0.5,1,0,0},{0.5,0.5,0.5,1,0,0},
 {-0.5,0.5,0.5,0,1,0},{0.5,0.5,0.5,0,1,0},{0.5,0.5,-0.5,0,1,0},{-0.5,0.5,0.5,0,1,0},{0.5,0.5,-0.5,0,1,0},{-0.5,0.5,-0.5,0,1,0},
 {-0.5,-0.5,-0.5,0,-1,0},{0.5,-0.5,-0.5,0,-1,0},{0.5,-0.5,0.5,0,-1,0},{-0.5,-0.5,-0.5,0,-1,0},{0.5,-0.5,0.5,0,-1,0},{-0.5,-0.5,0.5,0,-1,0}};
 glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,sizeof(p),p,GL_STATIC_DRAW);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);
 glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));
}
static float terrainHeight(float x,float z){
    // Smooth, game-friendly terrain: broad hills + low-frequency detail.
    float broad = 0.62f*sinf(x*0.115f)*cosf(z*0.105f);
    float mid   = 0.16f*sinf((x+z)*0.23f) + 0.10f*cosf((x-z)*0.19f);
    float h = broad + mid;

    // Flatten the main village corridor and training area without creating a giant
    // floating slab over the terrain.
    float village = expf(-(x*x)/(2.0f*14.0f*14.0f) - ((z+18.0f)*(z+18.0f))/(2.0f*24.0f*24.0f));
    float road = expf(-(x*x)/(2.0f*4.2f*4.2f));
    float field = expf(-((x-34.0f)*(x-34.0f)+(z+10.0f)*(z+10.0f))/(2.0f*11.0f*11.0f));
    h *= (1.0f-0.88f*village);
    h *= (1.0f-0.80f*road-0.72f*field);
    return std::clamp(h,-0.55f,0.85f);
}
static bool canMoveTo(float nx,float nz){
    nx=std::clamp(nx,-43.0f,43.0f); nz=std::clamp(nz,-68.0f,28.0f);
    float current=terrainHeight(playerX,playerZ), next=terrainHeight(nx,nz);
    // Prevent the player from climbing an unrealistic procedural cliff in one frame.
    return fabsf(next-current) < 0.34f;
}
static float groundY(float x,float z){ return terrainHeight(x,z); }

static void buildTerrain(){
    const int N=72; const float minX=-48.0f,maxX=48.0f,minZ=-76.0f,maxZ=34.0f;
    struct V{float x,y,z,nx,ny,nz;};
    std::vector<float> h(N*N);
    auto H=[&](int ix,int iz)->float{return h[iz*N+ix];};
    for(int iz=0;iz<N;iz++) for(int ix=0;ix<N;ix++){
        float x=minX+(maxX-minX)*ix/(N-1), z=minZ+(maxZ-minZ)*iz/(N-1);
        h[iz*N+ix]=terrainHeight(x,z);
    }
    std::vector<V> verts; verts.reserve((N-1)*(N-1)*6);
    auto pos=[&](int ix,int iz){float x=minX+(maxX-minX)*ix/(N-1),z=minZ+(maxZ-minZ)*iz/(N-1);return std::array<float,3>{x,H(ix,iz),z};};
    auto normalAt=[&](int ix,int iz){
        int lx=std::max(0,ix-1), rx=std::min(N-1,ix+1), dz0=std::max(0,iz-1), dz1=std::min(N-1,iz+1);
        float dx=(maxX-minX)/(N-1), dz=(maxZ-minZ)/(N-1);
        float sx=(H(rx,iz)-H(lx,iz))/((rx-lx)*dx);
        float sz=(H(ix,dz1)-H(ix,dz0))/((dz1-dz0)*dz);
        float nx=-sx,ny=1.0f,nz=-sz,l=sqrtf(nx*nx+ny*ny+nz*nz);
        return std::array<float,3>{nx/l,ny/l,nz/l};
    };
    for(int iz=0;iz<N-1;iz++) for(int ix=0;ix<N-1;ix++){
        auto a=pos(ix,iz),b=pos(ix+1,iz),c=pos(ix+1,iz+1),d=pos(ix,iz+1);
        auto na=normalAt(ix,iz),nb=normalAt(ix+1,iz),nc=normalAt(ix+1,iz+1),nd=normalAt(ix,iz+1);
        verts.push_back({a[0],a[1],a[2],na[0],na[1],na[2]});
        verts.push_back({b[0],b[1],b[2],nb[0],nb[1],nb[2]});
        verts.push_back({c[0],c[1],c[2],nc[0],nc[1],nc[2]});
        verts.push_back({a[0],a[1],a[2],na[0],na[1],na[2]});
        verts.push_back({c[0],c[1],c[2],nc[0],nc[1],nc[2]});
        verts.push_back({d[0],d[1],d[2],nd[0],nd[1],nd[2]});
    }
    terrainVertexCount=(GLsizei)verts.size();
    glGenVertexArrays(1,&terrainVao);glBindVertexArray(terrainVao);
    glGenBuffers(1,&terrainVbo);glBindBuffer(GL_ARRAY_BUFFER,terrainVbo);
    glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(V),verts.data(),GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(V),(void*)0);
    glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(V),(void*)(3*sizeof(float)));
}
static void drawTerrain(){
    float model[16],mvp[16],view[16],proj[16],vp[16];ident(model);
    float cx=playerX+sinf(camYaw)*7.4f,cz=playerZ+cosf(camYaw)*7.4f;
    lookAt(view,cx,groundY(playerX,playerZ)+4.0f+camPitch*3.0f,cz,playerX,groundY(playerX,playerZ)+0.9f,playerZ-1.0f);
    perspective(proj,0.92f,(float)width/(float)height,0.1f,120.0f);mul(vp,proj,view);mul(mvp,vp,model);
    glUniformMatrix4fv(uMvp,1,GL_FALSE,mvp);glUniformMatrix4fv(uModel,1,GL_FALSE,model);glUniform4f(uColor,.22f,.38f,.24f,1.0f);
    glBindVertexArray(terrainVao);glDrawArrays(GL_TRIANGLES,0,terrainVertexCount);glBindVertexArray(vao);
}
static void draw(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b){
 float model[16],mvp[16],view[16],proj[16],vp[16];ident(model);
 model[0]=sx;model[5]=sy;model[10]=sz;model[12]=x;model[13]=y;model[14]=z;
 float cx=playerX+sinf(camYaw)*7.4f,cz=playerZ+cosf(camYaw)*7.4f;
 lookAt(view,cx,groundY(playerX,playerZ)+4.0f+camPitch*3.0f,cz,playerX,groundY(playerX,playerZ)+0.9f,playerZ-1.0f);
 perspective(proj,0.92f,(float)width/(float)height,0.1f,100.0f);
 mul(vp,proj,view);mul(mvp,vp,model);
 glUniformMatrix4fv(uMvp,1,GL_FALSE,mvp);glUniformMatrix4fv(uModel,1,GL_FALSE,model);
 glUniform4f(uColor,r,g,b,1);glDrawArrays(GL_TRIANGLES,0,36);
}
static void character(float x,float z,bool hero,int type=0){
 float bob=hero?sinf(anim*7)*0.035f:0;
 float coatR=hero?0.12f:(type==2?0.42f:0.35f),coatG=hero?0.28f:(type==2?0.20f:0.12f),coatB=hero?0.62f:(type==1?0.16f:0.24f);
 float scale=hero?1.0f:(type==2?1.15f:0.9f);
 draw(x,groundY(x,z)+0.58f+bob,z,.72f*scale,1.0f*scale,.43f*scale,coatR,coatG,coatB);
 draw(x,groundY(x,z)+1.38f*scale+bob,z,.52f*scale,.52f*scale,.5f*scale,.78f,.58f,.43f);
 draw(x-.21f*scale,groundY(x,z)+0.24f*scale,z,.22f*scale,.48f*scale,.24f*scale,.12f,.13f,.18f);
 draw(x+.21f*scale,groundY(x,z)+0.24f*scale,z,.22f*scale,.48f*scale,.24f*scale,.12f,.13f,.18f);
 draw(x,groundY(x,z)+1.70f*scale+bob,z,.72f*scale,.16f*scale,.68f*scale,.16f,.13f,.10f);
 if(hero && attackFlash>0){draw(x+.65f,groundY(x,z)+.35f+bob,z-.2f,.6f,.6f,.6f,.18f,.62f,1.0f);}
}
static void tree(float x,float z,float scale){draw(x,groundY(x,z)+0.65f,z,.34f,1.3f*scale,.34f,.28f,.17f,.10f);draw(x,groundY(x,z)+1.65f*scale,z,.95f*scale,1.55f*scale,.95f*scale,.12f,.34f,.20f);draw(x-.28f*scale,groundY(x,z)+2.05f*scale,z+.08f,.62f*scale,.72f*scale,.62f*scale,.18f,.43f,.24f);}
static void villageHouse(float x,float z,float w,float h,float d,float rr,float rg,float rb){draw(x,h*.5f,z,w,h,d,.78f,.68f,.52f);draw(x,h+.22f,z,w*1.12f,.38f,d*1.12f,rr,rg,rb);draw(x,h*.42f,z+d*.505f,w*.24f,h*.48f,.06f,.24f,.30f,.38f);draw(x-w*.28f,h*.72f,z+d*.505f,w*.18f,.22f,.06f,.24f,.30f,.38f);}
static void streetLamp(float x,float z){draw(x,1.45f,z,.12f,2.9f,.12f,.18f,.18f,.20f);draw(x,2.95f,z,.55f,.28f,.55f,.92f,.72f,.34f);}

extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_init(JNIEnv*,jclass){
 GLuint a=shader(GL_VERTEX_SHADER,VS),b=shader(GL_FRAGMENT_SHADER,FS);program=glCreateProgram();glAttachShader(program,a);glAttachShader(program,b);glLinkProgram(program);glDeleteShader(a);glDeleteShader(b);
 uMvp=glGetUniformLocation(program,"uMVP");uModel=glGetUniformLocation(program,"uModel");uColor=glGetUniformLocation(program,"uColor");uLight=glGetUniformLocation(program,"uLight");
 cube();buildTerrain();glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_resize(JNIEnv*,jclass,jint w,jint h){width=w;height=std::max(1,(int)h);glViewport(0,0,width,height);}

extern "C" JNIEXPORT jfloatArray JNICALL Java_com_moondestiny_game_NativeBridge_getState(JNIEnv* env,jclass){
 jfloatArray a=env->NewFloatArray(10);float s[10]={playerX,playerZ,chakra,health,(float)activeMission,(float)missionProgress,(float)defeated,missionComplete?1.0f:0.0f,stamina,(float)scrolls};env->SetFloatArrayRegion(a,0,10,s);return a;
}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_loadState(JNIEnv*,jclass,jfloat x,jfloat z,jfloat c,jfloat hp,jint mission,jint progress,jint kills,jfloat sta,jint savedScrolls){
 playerX=std::clamp(x,-43.0f,43.0f);playerZ=std::clamp(z,-68.0f,28.0f);chakra=std::clamp(c,0.0f,1.0f);health=std::clamp(hp,0.0f,1.0f);activeMission=std::clamp(mission,0,3);missionProgress=std::max(0,(int)progress);defeated=std::max(0,(int)kills);stamina=std::clamp(sta,0.0f,1.0f);scrolls=std::clamp((int)savedScrolls,0,5);
}

extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_render(JNIEnv*,jclass){
 anim+=.016f;missionTime+=.016f;dayClock=fmodf(dayClock+.00035f,1.0f);if(attackFlash>0)attackFlash-=.035f;
 if(dodgeTime>0)dodgeTime-=.016f; if(invulnTime>0)invulnTime-=.016f;
 if(chakra<1.0f)chakra=std::min(1.0f,chakra+.0009f);
 if(!sprinting)stamina=std::min(1.0f,stamina+.0018f);
 // Enemy pursuit and simple damage.
 for(auto &e:enemies){if(!e.alive)continue;float dx=playerX-e.x,dz=playerZ-e.z,d=sqrtf(dx*dx+dz*dz);if(d>1.7f&&d<12.0f){e.x+=(dx/(d+.001f))*.0065f;e.z+=(dz/(d+.001f))*.0065f;}if(d<1.25f && invulnTime<=0.0f)health=std::max(0.0f,health-.0009f);}
 if(health<=0){playerX=0;playerZ=0;health=1.0f;chakra=1.0f;stamina=1.0f;}
 if(activeMission==0 && playerZ<-31){activeMission=1;missionProgress=0;}
 if(activeMission==1 && missionProgress>=3){activeMission=2;missionComplete=false;missionProgress=0;}
 if(activeMission==2 && playerX>27 && playerZ<-18){activeMission=3;missionComplete=false;missionProgress=0;}
 if(activeMission==3 && scrolls>=5)missionComplete=true;

 float sun=0.5f+0.5f*sinf(dayClock*6.2831853f);float skyR=.20f+.20f*sun,skyG=.30f+.30f*sun,skyB=.48f+.40f*sun;
 glClearColor(skyR,skyG,skyB,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glUseProgram(program);glBindVertexArray(vao);glUniform3f(uLight,-.48f,.70f+.25f*sun,.34f);
 drawTerrain();draw(0,terrainHeight(0,-8)+.035f,-8,7.2f,.06f,82,.48f,.40f,.30f);draw(0,terrainHeight(0,-8)+.045f,-8,38,.055f,7.5f,.52f,.44f,.34f);draw(0,terrainHeight(0,-8)+.05f,-8,20,.055f,20,.50f,.43f,.33f);
 for(int i=0;i<5;i++){float z=-19.0f+i*7.0f;villageHouse(-15.0f,z,5.2f,3.8f,4.2f,.55f,.22f,.17f);villageHouse(15.0f,z-2.0f,5.4f,4.4f,4.5f,.25f,.34f,.48f);} 
 villageHouse(-7.5f,-25,6.5f,5.0f,5.0f,.60f,.27f,.17f);villageHouse(8.0f,-29,7.0f,5.4f,5.2f,.58f,.28f,.16f);villageHouse(-17.0f,8,5.5f,3.6f,4.5f,.35f,.25f,.18f);villageHouse(17.0f,10,5.5f,3.8f,4.5f,.24f,.32f,.48f);
 draw(-5.5f,2.0f,-36,1.0f,4.0f,1.0f,.42f,.28f,.18f);draw(5.5f,2.0f,-36,1.0f,4.0f,1.0f,.42f,.28f,.18f);draw(0,4.1f,-36,12.0f,.9f,1.2f,.62f,.25f,.17f);draw(0,5.0f,-36,8.5f,.35f,1.3f,.22f,.18f,.15f);
 draw(0,5.0f,-53,48,13.0f,5.0f,.34f,.39f,.48f);draw(-15,9.1f,-50,7.0f,4.0f,1.1f,.55f,.57f,.61f);draw(-5,10.0f,-51,7.0f,4.6f,1.1f,.58f,.59f,.63f);draw(5,10.2f,-51,7.0f,4.7f,1.1f,.56f,.58f,.62f);draw(15,9.0f,-50,7.0f,4.0f,1.1f,.54f,.56f,.60f);
 for(int i=0;i<13;i++){float z=-47.0f+i*5.7f;tree(-25.0f,z,1.0f+(i%3)*.12f);tree(25.0f,z-2.0f,1.0f+(i%2)*.16f);}for(int i=0;i<18;i++){float x=-39.0f+(i%9)*9.5f;float z=-63.0f-(i/9)*8.0f;tree(x,z,1.25f);}
 draw(34,-.48f,-7,17,.07f,17,.34f,.43f,.25f);for(int i=0;i<5;i++){float x=29.0f+i*2.5f;draw(x,1.0f,-8,.22f,2.0f,.22f,.42f,.25f,.14f);draw(x,2.1f,-8,.85f,.18f,.85f,.72f,.61f,.42f);}draw(35,-.35f,-22,10,.12f,7,.16f,.42f,.58f);
 for(int i=0;i<7;i++){streetLamp(-5.7f,-30.0f+i*8.0f);streetLamp(5.7f,-30.0f+i*8.0f);}for(int i=0;i<8;i++){float x=-3.5f+(i%4)*2.3f;float z=-14.0f-(i/4)*5.0f;draw(x,.08f,z,.8f,.16f,.8f,.63f,.31f,.13f);}
 // Forest of Death / wilderness zone beyond the eastern field.
 draw(37,-.47f,-38,12,.08f,20,.18f,.34f,.20f);
 for(int i=0;i<20;i++){float x=30.0f+(i%5)*3.4f;float z=-31.0f-(i/5)*6.0f;tree(x,z,1.1f+(i%3)*.12f);}
 // Bridge and river crossing.
 draw(34,-.34f,-28,18,.12f,3.8f,.43f,.28f,.16f);
 draw(25,-.50f,-28,9,.08f,16,.15f,.32f,.46f);
 // Collectible chakra scrolls.
 for(int i=0;i<5;i++){float sx=31.0f+(i%3)*4.0f;float sz=-40.0f-(i/3)*7.0f; if(scrolls<=i) draw(sx,1.0f,sz,.28f,.55f,.18f,.95f,.76f,.20f);}
 // Simple NPC landmarks.
 character(-2.5f,2.5f,false,0); character(3.0f,4.0f,false,1);
 // Mission markers.
 if(activeMission==0)draw(0,2.4f,-34,.5f,.5f,.5f,1.0f,.75f,.18f);
 if(activeMission==1){for(int i=0;i<3;i++)if(i<missionProgress+1)draw(-2.5f+i*2.5f,1.8f,-18,.35f,.35f,.35f,.18f,.62f,1.0f);}
 if(activeMission==2)draw(30,2.2f,-22,.6f,.6f,.6f,.18f,.62f,1.0f);
 if(activeMission==3)for(int i=0;i<5;i++)if(scrolls<=i)draw(31.0f+(i%3)*4.0f,1.9f,-40.0f-(i/3)*7.0f,.32f,.32f,.32f,.95f,.76f,.20f);
 character(playerX,playerZ,true);
 for(auto &e:enemies)if(e.alive)character(e.x,e.z,false,e.type);
 for(int i=0;i<4;i++){float nx=-10.0f+i*6.7f;float nz=-12.0f-(i%2)*5.0f;character(nx,nz,false,0);}
}

extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_touch(JNIEnv*,jclass,jfloat x,jfloat y,jint action){
    if(action==4){lastX=x;lastY=y;return;}
    // v1.0 controls: dedicated left virtual joystick; right-side touch is camera.
    // Camera axes are inverted for the requested touch-control inversion.
    if(action==0){
        lastX=x;lastY=y;
        if(x<.38f && y>.55f){ joystickActive=true;moving=true;stickX=x;stickY=y; }
        else if(x<.24f && y<.30f && stamina>.12f){
            stamina-=.12f;invulnTime=.35f;dodgeTime=.35f;
            playerX=std::clamp(playerX+sinf(camYaw)*2.0f,-43.0f,43.0f);
            playerZ=std::clamp(playerZ+cosf(camYaw)*2.0f,-68.0f,28.0f);
        }
        else if(x>.72f&&y>.72f){
            float best=999;int bi=-1;
            for(int i=0;i<(int)(sizeof(enemies)/sizeof(enemies[0]));++i){if(!enemies[i].alive)continue;float dx=playerX-enemies[i].x,dz=playerZ-enemies[i].z,d=sqrtf(dx*dx+dz*dz);if(d<best){best=d;bi=i;}}
            if(bi>=0&&best<3.8f&&chakra>.06f){enemies[bi].hp-=.34f;attackFlash=.7f;chakra=std::max(0.0f,chakra-.06f);if(enemies[bi].hp<=0){enemies[bi].alive=false;defeated++;if(activeMission==1)missionProgress++;}}
        }
        else if(x>.72f&&y<.42f){
            if(chakra>.20f){chakra-=.20f;burstFlash=true;for(auto &e:enemies){if(!e.alive)continue;float dx=playerX-e.x,dz=playerZ-e.z,d=sqrtf(dx*dx+dz*dz);if(d<6.0f){e.hp-=.7f;if(e.hp<=0){e.alive=false;defeated++;if(activeMission==1)missionProgress++;}}}attackFlash=1.0f;}
        }
    } else if(action==2){
        if(joystickActive && x<.42f && y>.50f){
            // The Java overlay sends the joystick displacement from a fixed center.
            // Do not use the previous touch position as the new origin; that caused
            // movement to collapse to nearly zero after the first frame.
            float dx=-std::clamp((x-.16f)/.12f,-1.0f,1.0f);
            float dy=-std::clamp((y-.80f)/.12f,-1.0f,1.0f);
            float mag=sqrtf(dx*dx+dy*dy); if(mag>1.0f){dx/=mag;dy/=mag;mag=1.0f;}
            sprinting=mag>.72f&&stamina>.01f;
            float speed=sprinting?0.092f:0.060f;
            // Invert the vertical stick axis so up on the screen means forward.
            float forward=-dy;
            float right=dx;
            float nx=playerX + (sinf(camYaw)*forward + cosf(camYaw)*right)*speed;
            float nz=playerZ + (cosf(camYaw)*forward - sinf(camYaw)*right)*speed;
            if(canMoveTo(nx,nz)){playerX=nx;playerZ=nz;}
            if(sprinting)stamina=std::max(0.0f,stamina-.0045f); // walking never consumes stamina
            for(int i=0;i<5;i++){float sx=31.0f+(i%3)*4.0f;float sz=-40.0f-(i/3)*7.0f;float ddx=playerX-sx,ddz=playerZ-sz;if(scrolls<=i&&ddx*ddx+ddz*ddz<3.0f)scrolls++;}
        } else if(x>.42f){
            // Inverted touch camera: moving finger right rotates camera left and
            // moving finger up rotates camera down.
            camYaw-=(x-lastX)*2.2f;
            camPitch=std::clamp(camPitch-(y-lastY)*.8f,-.2f,.55f);
            lastX=x;lastY=y;
        }
    } else if(action==1||action==3){
        joystickActive=false;moving=false;sprinting=false;
    }
}
