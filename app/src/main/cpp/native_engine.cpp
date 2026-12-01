#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <cmath>
#include <algorithm>
#include <vector>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "MoonDestiny", __VA_ARGS__)

static GLuint program=0, vao=0, vbo=0;
static GLint uMvp=-1, uModel=-1, uColor=-1, uLight=-1;
static int width=1,height=1;
static float playerX=0, playerZ=0, camYaw=0, camPitch=0.22f, anim=0;
static float enemyX=2.8f, enemyZ=-5.0f, enemyHp=1.0f;
static float chakra=1.0f, attackFlash=0, missionTime=0;
static bool moving=false, attacking=false, charging=false;
static float stickX=0, stickY=0, lastX=0,lastY=0;
static int activePointer=0;

static const char* VS=R"(
#version 300 es
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
uniform mat4 uMVP; uniform mat4 uModel;
out vec3 vNormal; out vec3 vWorld;
void main(){ vec4 w=uModel*vec4(aPos,1.0); vWorld=w.xyz; vNormal=mat3(uModel)*aNormal; gl_Position=uMVP*vec4(aPos,1.0); })";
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
 float fog=smoothstep(12.0,36.0,length(vWorld.xz));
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
static void draw(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b){
 float model[16],mvp[16],view[16],proj[16],vp[16];ident(model);
 model[0]=sx;model[5]=sy;model[10]=sz;model[12]=x;model[13]=y;model[14]=z;
 float cx=playerX+sinf(camYaw)*7.4f,cz=playerZ+cosf(camYaw)*7.4f;
 lookAt(view,cx,4.0f+camPitch*3.0f,cz,playerX,0.65f,playerZ-1.0f);
 perspective(proj,0.92f,(float)width/(float)height,0.1f,100.0f);
 mul(vp,proj,view);mul(mvp,vp,model);
 glUniformMatrix4fv(uMvp,1,GL_FALSE,mvp);glUniformMatrix4fv(uModel,1,GL_FALSE,model);
 glUniform4f(uColor,r,g,b,1);glDrawArrays(GL_TRIANGLES,0,36);
}
static void character(float x,float z,bool hero){
 float bob=hero?sinf(anim*7)*0.035f:0;
 float coatR=hero?0.12f:0.35f,coatG=hero?0.28f:0.12f,coatB=hero?0.62f:0.16f;
 draw(x,0.15f+bob,z,.72f,1.0f,.43f,coatR,coatG,coatB);
 draw(x,0.95f+bob,z,.52f,.52f,.5f,.78f,.58f,.43f);
 draw(x-.21f,-.48f,z,.22f,.72f,.24f,.12f,.13f,.18f);
 draw(x+.21f,-.48f,z,.22f,.72f,.24f,.12f,.13f,.18f);
 draw(x,1.28f+bob,z,.72f,.16f,.68f,.16f,.13f,.10f);
 if(hero && attackFlash>0) draw(x+.65f,.35f+bob,z-.2f,.6f,.6f,.6f,.18f,.62f,1.0f);
}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_init(JNIEnv*,jclass){
 GLuint a=shader(GL_VERTEX_SHADER,VS),b=shader(GL_FRAGMENT_SHADER,FS);program=glCreateProgram();glAttachShader(program,a);glAttachShader(program,b);glLinkProgram(program);glDeleteShader(a);glDeleteShader(b);
 uMvp=glGetUniformLocation(program,"uMVP");uModel=glGetUniformLocation(program,"uModel");uColor=glGetUniformLocation(program,"uColor");uLight=glGetUniformLocation(program,"uLight");
 cube();glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_resize(JNIEnv*,jclass,jint w,jint h){width=w;height=std::max(1,(int)h);glViewport(0,0,width,height);}
static void tree(float x,float z,float scale){
 draw(x,0.65f,z,.34f,1.3f*scale,.34f,.28f,.17f,.10f);
 draw(x,1.65f*scale,z,.95f*scale,1.55f*scale,.95f*scale,.12f,.34f,.20f);
 draw(x-.28f*scale,2.05f*scale,z+.08f,.62f*scale,.72f*scale,.62f*scale,.18f,.43f,.24f);
}
static void villageHouse(float x,float z,float w,float h,float d,float roofR,float roofG,float roofB){
 draw(x,h*.5f,z,w,h,d,.78f,.68f,.52f);
 draw(x,h+.22f,z,w*1.12f,.38f,d*1.12f,roofR,roofG,roofB);
 draw(x,h*.42f,z+d*.505f,w*.24f,h*.48f,.06f,.24f,.30f,.38f);
 draw(x-w*.28f,h*.72f,z+d*.505f,w*.18f,.22f,.06f,.24f,.30f,.38f);
}
static void streetLamp(float x,float z){
 draw(x,1.45f,z,.12f,2.9f,.12f,.18f,.18f,.20f);
 draw(x,2.95f,z,.55f,.28f,.55f,.92f,.72f,.34f);
}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_render(JNIEnv*,jclass){
 anim+=.016f;missionTime+=.016f;if(attackFlash>0)attackFlash-=.035f;
 if(charging && chakra>0)chakra=std::max(0.0f,chakra-.0025f);else chakra=std::min(1.0f,chakra+.0009f);
 if(enemyHp<=0){enemyX=playerX+3.0f;enemyZ=playerZ-5.0f;enemyHp=1.0f;}
 float dx=playerX-enemyX,dz=playerZ-enemyZ,dist=sqrtf(dx*dx+dz*dz);
 if(dist>1.7f && dist<12.0f){enemyX+=(dx/(dist+0.001f))*.008f;enemyZ+=(dz/(dist+0.001f))*.008f;}

 glClearColor(.40f,.66f,.88f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glUseProgram(program);glBindVertexArray(vao);glUniform3f(uLight,-.48f,.88f,.34f);

 // Large traversable terrain with a central stone road and village plaza.
 draw(0,-.72f,-8,100,.32f,100,.25f,.39f,.25f);
 draw(0,-.50f,-8,9,.08f,82,.54f,.49f,.40f);
 draw(0,-.46f,-8,42,.07f,8,.58f,.52f,.43f);
 draw(0,-.43f,-8,22,.06f,22,.61f,.55f,.45f);

 // Main village blocks, storefronts and side streets.
 for(int i=0;i<5;i++){
   float z=-19.0f+i*7.0f;
   villageHouse(-15.0f,z,5.2f,3.8f,4.2f,.55f,.22f,.17f);
   villageHouse(15.0f,z-2.0f,5.4f,4.4f,4.5f,.25f,.34f,.48f);
 }
 villageHouse(-7.5f,-25,6.5f,5.0f,5.0f,.60f,.27f,.17f);
 villageHouse(8.0f,-29,7.0f,5.4f,5.2f,.58f,.28f,.16f);
 villageHouse(-17.0f,8,5.5f,3.6f,4.5f,.35f,.25f,.18f);
 villageHouse(17.0f,10,5.5f,3.8f,4.5f,.24f,.32f,.48f);

 // Village gate and watch towers at the north road.
 draw(-5.5f,2.0f,-36,1.0f,4.0f,1.0f,.42f,.28f,.18f);
 draw(5.5f,2.0f,-36,1.0f,4.0f,1.0f,.42f,.28f,.18f);
 draw(0,4.1f,-36,12.0f,.9f,1.2f,.62f,.25f,.17f);
 draw(0,5.0f,-36,8.5f,.35f,1.3f,.22f,.18f,.15f);

 // Hokage mountain silhouette and carved stone faces represented by layered relief.
 draw(0,5.0f,-53,48,13.0f,5.0f,.34f,.39f,.48f);
 draw(-15,9.1f,-50,7.0f,4.0f,1.1f,.55f,.57f,.61f);
 draw(-5,10.0f,-51,7.0f,4.6f,1.1f,.58f,.59f,.63f);
 draw(5,10.2f,-51,7.0f,4.7f,1.1f,.56f,.58f,.62f);
 draw(15,9.0f,-50,7.0f,4.0f,1.1f,.54f,.56f,.60f);

 // Tree-lined outskirts and forest approach.
 for(int i=0;i<13;i++){
   float z=-47.0f+i*5.7f;
   tree(-25.0f,z,1.0f+(i%3)*.12f);
   tree(25.0f,z-2.0f,1.0f+(i%2)*.16f);
 }
 for(int i=0;i<18;i++){
   float x=-39.0f+(i%9)*9.5f;
   float z=-63.0f-(i/9)*8.0f;
   tree(x,z,1.25f);
 }

 // Training field to the east: posts, targets and a small pond.
 draw(34,-.48f,-7,17,.07f,17,.34f,.43f,.25f);
 for(int i=0;i<5;i++){
   float x=29.0f+i*2.5f;
   draw(x,1.0f,-8,.22f,2.0f,.22f,.42f,.25f,.14f);
   draw(x,2.1f,-8,.85f,.18f,.85f,.72f,.61f,.42f);
 }
 draw(35,-.35f,-22,10,.12f,7,.16f,.42f,.58f);

 // Warm street lamps and village details.
 for(int i=0;i<7;i++){streetLamp(-5.7f,-30.0f+i*8.0f);streetLamp(5.7f,-30.0f+i*8.0f);}
 for(int i=0;i<8;i++){
   float x=-3.5f+(i%4)*2.3f;
   float z=-14.0f-(i/4)*5.0f;
   draw(x,.08f,z,.8f,.16f,.8f,.63f,.31f,.13f);
 }

 // Player, roaming hostile and simple roaming villagers.
 character(playerX,playerZ,true);
 character(enemyX,enemyZ,false);
 for(int i=0;i<4;i++){
   float nx=-10.0f+i*6.7f;
   float nz=-12.0f-(i%2)*5.0f;
   character(nx,nz,false);
 }
}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_touch(JNIEnv*,jclass,jfloat x,jfloat y,jint action){
 // Screen regions: left lower = movement stick; right = swipe camera; right lower buttons.
 if(action==0){
   lastX=x;lastY=y;
   if(x<.45f && y>.48f){moving=true;stickX=x;stickY=y;}
   else if(x>.68f && y>.70f){ // tap combat zone
     float d=sqrtf((playerX-enemyX)*(playerX-enemyX)+(playerZ-enemyZ)*(playerZ-enemyZ));
     if(d<3.5f && chakra>.06f){enemyHp-=.34f;attackFlash=.7f;chakra=std::max(0.0f,chakra-.06f);attacking=true;}
   } else if(x>.45f && y<.55f){lastX=x;lastY=y;}
 } else if(action==2){
   if(moving && x<.55f && y>.4f){
     float dx=x-stickX,dy=y-stickY;playerX+=dx*3.8f;playerZ+=dy*3.8f;
     playerX=std::clamp(playerX,-43.0f,43.0f);playerZ=std::clamp(playerZ,-68.0f,28.0f);
     stickX=x;stickY=y;
   } else if(x>.45f && y<.65f){camYaw+=(x-lastX)*2.2f;camPitch=std::clamp(camPitch+(y-lastY)*.8f,-.2f,.55f);lastX=x;lastY=y;}
 } else if(action==1 || action==3){moving=false;attacking=false;}
}
