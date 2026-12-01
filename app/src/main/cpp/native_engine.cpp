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
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_render(JNIEnv*,jclass){
 anim+=.016f;missionTime+=.016f;if(attackFlash>0)attackFlash-=.035f;
 if(charging && chakra>0)chakra=std::max(0.0f,chakra-.0025f);else chakra=std::min(1.0f,chakra+.0009f);
 if(enemyHp<=0){enemyX=2.8f;enemyZ=-8.0f;enemyHp=1.0f;}
 // Lightweight enemy pressure: approaches slowly when in range.
 float dx=playerX-enemyX,dz=playerZ-enemyZ,dist=sqrtf(dx*dx+dz*dz);
 if(dist>1.7f && dist<12.0f){enemyX+=(dx/(dist+0.001f))*.008f;enemyZ+=(dz/(dist+0.001f))*.008f;}
 glClearColor(.035f,.065f,.13f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glUseProgram(program);glBindVertexArray(vao);glUniform3f(uLight,-.48f,.88f,.34f);
 draw(0,-.68f,-3,42,.25f,42,.13f,.19f,.28f);
 draw(0,-.52f,-4,3,.07f,35,.30f,.32f,.38f);
 // rocks, ruined pillars and moonlit architecture
 for(int i=0;i<9;i++){float x=(i-4)*2.7f;draw(x,.45f,-12-(i%3)*2,.75f,2.0f,.75f,.20f,.25f,.36f);}
 draw(-9,1.0f,-18,5,2.8f,2,.17f,.23f,.34f);draw(9,1.4f,-20,6,3.5f,2,.16f,.22f,.34f);
 // large moon disk represented as a bright distant blockout; final art uses skybox/sphere
 draw(0,8.0f,-28,5.5f,5.5f,.3f,.63f,.72f,.88f);
 character(playerX,playerZ,true);character(enemyX,enemyZ,false);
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
     playerX=std::clamp(playerX,-9.0f,9.0f);playerZ=std::clamp(playerZ,-10.0f,5.0f);
     stickX=x;stickY=y;
   } else if(x>.45f && y<.65f){camYaw+=(x-lastX)*2.2f;camPitch=std::clamp(camPitch+(y-lastY)*.8f,-.2f,.55f);lastX=x;lastY=y;}
 } else if(action==1 || action==3){moving=false;attacking=false;}
}
