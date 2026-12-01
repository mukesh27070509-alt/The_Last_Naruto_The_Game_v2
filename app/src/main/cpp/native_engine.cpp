#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <cmath>
#include <vector>
#include <string>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "MoonDestiny", __VA_ARGS__)

static GLuint program=0, vao=0, vbo=0;
static GLint uMvp=-1, uModel=-1, uColor=-1, uLight=-1;
static int width=1, height=1;
static float playerX=0.0f, playerZ=0.0f, yaw=0.0f, pulse=0.0f;
static bool dragging=false;
static float lastX=0, lastY=0;

struct V { float x,y,z,nx,ny,nz; };
static const char* VS = R"(
#version 300 es
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
uniform mat4 uMVP;
uniform mat4 uModel;
out vec3 vNormal;
out vec3 vWorld;
void main(){
 vec4 w=uModel*vec4(aPos,1.0);
 vWorld=w.xyz;
 vNormal=mat3(uModel)*aNormal;
 gl_Position=uMVP*vec4(aPos,1.0);
})";
static const char* FS = R"(
#version 300 es
precision highp float;
in vec3 vNormal;
in vec3 vWorld;
uniform vec4 uColor;
uniform vec3 uLight;
out vec4 frag;
void main(){
 vec3 N=normalize(vNormal);
 vec3 L=normalize(uLight);
 float diff=max(dot(N,L),0.0);
 vec3 V=normalize(vec3(0.0,4.0,7.0)-vWorld);
 vec3 H=normalize(L+V);
 float spec=pow(max(dot(N,H),0.0),32.0)*0.22;
 float hemi=0.28+0.24*max(N.y,0.0);
 vec3 col=uColor.rgb*(hemi+diff*0.72)+vec3(spec);
 float fog=smoothstep(13.0,32.0,length(vWorld.xz));
 col=mix(col,vec3(0.18,0.25,0.39),fog*0.65);
 frag=vec4(col,uColor.a);
})";

static GLuint compile(GLenum type,const char* src){
 GLuint s=glCreateShader(type); glShaderSource(s,1,&src,nullptr); glCompileShader(s);
 GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
 if(!ok){ char log[1024]; glGetShaderInfoLog(s,1024,nullptr,log); LOGI("shader: %s",log); }
 return s;
}
static void matIdentity(float* m){ for(int i=0;i<16;i++)m[i]=0; m[0]=m[5]=m[10]=m[15]=1; }
static void multiply(float* o,const float* a,const float* b){
 for(int c=0;c<4;c++)for(int r=0;r<4;r++){o[c*4+r]=0;for(int k=0;k<4;k++)o[c*4+r]+=a[k*4+r]*b[c*4+k];}
}
static void perspective(float* m,float fov,float aspect,float n,float f){
 for(int i=0;i<16;i++)m[i]=0; float q=1.0f/tanf(fov*0.5f);
 m[0]=q/aspect;m[5]=q;m[10]=(f+n)/(n-f);m[11]=-1;m[14]=(2*f*n)/(n-f);
}
static void lookAt(float* m,float ex,float ey,float ez,float cx,float cy,float cz){
 float fx=cx-ex,fy=cy-ey,fz=cz-ez; float fl=sqrtf(fx*fx+fy*fy+fz*fz);fx/=fl;fy/=fl;fz/=fl;
 float sx=-fz,sy=0,sz=fx; float sl=sqrtf(sx*sx+sz*sz);sx/=sl;sz/=sl;
 float ux=sy*fz-sz*fy,uy=sz*fx-sx*fz,uz=sx*fy-sy*fx;
 matIdentity(m);m[0]=sx;m[4]=sy;m[8]=sz;m[1]=ux;m[5]=uy;m[9]=uz;m[2]=-fx;m[6]=-fy;m[10]=-fz;
 m[12]=-(sx*ex+sy*ey+sz*ez);m[13]=-(ux*ex+uy*ey+uz*ez);m[14]=(fx*ex+fy*ey+fz*ez);
}
static void buildCube(){
 // 36 vertices, face normals; position + normal
 const float p[][6]={
 {-0.5,-0.5,0.5,0,0,1},{0.5,-0.5,0.5,0,0,1},{0.5,0.5,0.5,0,0,1},{-0.5,-0.5,0.5,0,0,1},{0.5,0.5,0.5,0,0,1},{-0.5,0.5,0.5,0,0,1},
 {0.5,-0.5,-0.5,0,0,-1},{-0.5,-0.5,-0.5,0,0,-1},{-0.5,0.5,-0.5,0,0,-1},{0.5,-0.5,-0.5,0,0,-1},{-0.5,0.5,-0.5,0,0,-1},{0.5,0.5,-0.5,0,0,-1},
 {-0.5,-0.5,-0.5,-1,0,0},{-0.5,-0.5,0.5,-1,0,0},{-0.5,0.5,0.5,-1,0,0},{-0.5,-0.5,-0.5,-1,0,0},{-0.5,0.5,0.5,-1,0,0},{-0.5,0.5,-0.5,-1,0,0},
 {0.5,-0.5,0.5,1,0,0},{0.5,-0.5,-0.5,1,0,0},{0.5,0.5,-0.5,1,0,0},{0.5,-0.5,0.5,1,0,0},{0.5,0.5,-0.5,1,0,0},{0.5,0.5,0.5,1,0,0},
 {-0.5,0.5,0.5,0,1,0},{0.5,0.5,0.5,0,1,0},{0.5,0.5,-0.5,0,1,0},{-0.5,0.5,0.5,0,1,0},{0.5,0.5,-0.5,0,1,0},{-0.5,0.5,-0.5,0,1,0},
 {-0.5,-0.5,-0.5,0,-1,0},{0.5,-0.5,-0.5,0,-1,0},{0.5,-0.5,0.5,0,-1,0},{-0.5,-0.5,-0.5,0,-1,0},{0.5,-0.5,0.5,0,-1,0},{-0.5,-0.5,0.5,0,-1,0}
 };
 glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
 glBufferData(GL_ARRAY_BUFFER,sizeof(p),p,GL_STATIC_DRAW);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);
 glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));
}
static void draw(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b){
 float model[16],mvp[16],view[16],proj[16],vp[16];matIdentity(model);
 model[0]=sx;model[5]=sy;model[10]=sz;model[12]=x;model[13]=y;model[14]=z;
 lookAt(view,playerX+0.0f,4.2f,playerZ+7.5f,playerX,0.7f,playerZ);
 perspective(proj,0.92f,(float)width/(float)height,0.1f,100.0f);
 multiply(vp,proj,view);multiply(mvp,vp,model);
 glUniformMatrix4fv(uMvp,1,GL_FALSE,mvp);glUniformMatrix4fv(uModel,1,GL_FALSE,model);
 glUniform4f(uColor,r,g,b,1);glDrawArrays(GL_TRIANGLES,0,36);
}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_init(JNIEnv*,jclass){
 GLuint vs=compile(GL_VERTEX_SHADER,VS),fs=compile(GL_FRAGMENT_SHADER,FS);program=glCreateProgram();
 glAttachShader(program,vs);glAttachShader(program,fs);glLinkProgram(program);glDeleteShader(vs);glDeleteShader(fs);
 uMvp=glGetUniformLocation(program,"uMVP");uModel=glGetUniformLocation(program,"uModel");
 uColor=glGetUniformLocation(program,"uColor");uLight=glGetUniformLocation(program,"uLight");
 buildCube();glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_resize(JNIEnv*,jclass,jint w,jint h){
 width=w;height=h>0?h:1;glViewport(0,0,width,height);
}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_render(JNIEnv*,jclass){
 pulse+=0.025f;glClearColor(0.055f,0.09f,0.17f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glUseProgram(program);glBindVertexArray(vao);glUniform3f(uLight,-0.45f,0.85f,0.35f);
 // Ground plane and moonlit stone path
 draw(0,-0.65f,0,34,0.25f,34,0.16f,0.22f,0.29f);
 draw(0,-0.49f,-1,3.0f,0.08f,24,0.28f,0.31f,0.36f);
 // Stylized placeholder hero: body, head, shoulders and legs
 draw(playerX,0.25f,playerZ,0.72f,1.15f,0.42f,0.12f,0.25f,0.55f);
 draw(playerX,1.12f,playerZ,0.58f,0.58f,0.55f,0.82f,0.58f,0.40f);
 draw(playerX-0.22f,-0.42f,playerZ,0.22f,0.75f,0.25f,0.10f,0.12f,0.18f);
 draw(playerX+0.22f,-0.42f,playerZ,0.22f,0.75f,0.25f,0.10f,0.12f,0.18f);
 // Moon shrine ruins and distant silhouettes
 for(int i=0;i<7;i++){float x=(i-3)*2.2f;draw(x,0.55f,-8.0f,0.9f,2.2f,0.8f,0.22f,0.27f,0.37f);}
 draw(-5,1.5f,-13,5,3,1,0.18f,0.24f,0.35f);
 draw(5,1.2f,-15,4,2.4f,1,0.20f,0.25f,0.36f);
}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_touch(JNIEnv*,jclass,jfloat x,jfloat y,jint action){
 if(action==0){dragging=true;lastX=x;lastY=y;}
 else if(action==1||action==3){dragging=false;}
 else if(action==2 && dragging){
   float dx=x-lastX,dy=y-lastY;
   if(lastX<0.48f){playerX+=dx*8.0f;playerZ+=dy*7.0f;}
   else {yaw+=dx;playerX+=dx*2.0f;}
   if(playerX>5)playerX=5;if(playerX< -5)playerX=-5;
   if(playerZ>4)playerZ=4;if(playerZ< -5)playerZ=-5;
   lastX=x;lastY=y;
 }
}
