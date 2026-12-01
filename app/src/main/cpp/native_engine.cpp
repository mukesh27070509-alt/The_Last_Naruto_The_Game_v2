#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <cmath>
#include <vector>
#include <algorithm>

static GLuint program=0, vao=0, vbo=0;
static GLint mvpLoc=-1, colorLoc=-1;
static int screenW=1, screenH=1;
static float px=0, pz=0, moveX=0, moveY=0;
static int attack=0;
static float t=0;

static const char* VS=R"(
#version 300 es
layout(location=0) in vec3 aPos;
uniform mat4 uMVP;
void main(){ gl_Position=uMVP*vec4(aPos,1.0); }
)";
static const char* FS=R"(
#version 300 es
precision mediump float;
uniform vec4 uColor;
out vec4 frag;
void main(){ frag=uColor; }
)";
static GLuint shader(GLenum type,const char* src){
 GLuint s=glCreateShader(type); glShaderSource(s,1,&src,nullptr); glCompileShader(s);
 GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
 if(!ok){ char log[1024]; glGetShaderInfoLog(s,1024,nullptr,log); __android_log_print(ANDROID_LOG_ERROR,"MoonDestiny","shader: %s",log); }
 return s;
}
static void matIdentity(float* m){ for(int i=0;i<16;i++)m[i]=0; m[0]=m[5]=m[10]=m[15]=1; }
static void multiply(const float*a,const float*b,float*out){
 for(int c=0;c<4;c++)for(int r=0;r<4;r++){out[c*4+r]=0;for(int k=0;k<4;k++)out[c*4+r]+=a[k*4+r]*b[c*4+k];}
}
static void perspective(float*m,float f,float asp,float n,float far){
 for(int i=0;i<16;i++)m[i]=0; float q=1/tanf(f/2); m[0]=q/asp;m[5]=q;m[10]=(far+n)/(n-far);m[11]=-1;m[14]=(2*far*n)/(n-far);
}
static void lookAt(float*m,float ex,float ey,float ez,float cx,float cy,float cz){
 float fx=cx-ex,fy=cy-ey,fz=cz-ez; float fl=sqrtf(fx*fx+fy*fy+fz*fz);fx/=fl;fy/=fl;fz/=fl;
 float sx=-fz,sy=0,sz=fx; float sl=sqrtf(sx*sx+sz*sz);sx/=sl;sz/=sl;
 float ux=sy*fz-sz*fy,uy=sz*fx-sx*fz,uz=sx*fy-sy*fx;
 matIdentity(m);m[0]=sx;m[4]=sy;m[8]=sz;m[1]=ux;m[5]=uy;m[9]=uz;m[2]=-fx;m[6]=-fy;m[10]=-fz;
 m[12]=-(sx*ex+sy*ey+sz*ez);m[13]=-(ux*ex+uy*ey+uz*ez);m[14]=(fx*ex+fy*ey+fz*ez);
}
static void drawBox(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b){
 static const float verts[]={
 -1,-1,-1,1,-1,-1,1,1,-1,-1,-1,-1,1,1,-1,-1,1,-1,
 -1,-1,1,1,1,1,1,-1,1,-1,-1,1,-1,1,1,1,1,1,
 -1,-1,-1,-1,1,-1,-1,1,1,-1,-1,-1,-1,1,1,-1,-1,1,
 1,-1,-1,1,-1,1,1,1,1,1,-1,-1,1,1,1,1,1,-1,
 -1,1,-1,1,1,-1,1,1,1,-1,1,-1,1,1,1,-1,1,1,
 -1,-1,-1,-1,-1,1,1,-1,1,-1,-1,-1,1,-1,1,1,-1,-1};
 float model[16];matIdentity(model);model[0]=sx;model[5]=sy;model[10]=sz;model[12]=x;model[13]=y;model[14]=z;
 float view[16],proj[16],vp[16],mvp[16]; lookAt(view,px,5.5f,pz+9,px,0,pz-1);perspective(proj,0.9f,(float)screenW/screenH,0.1f,150);
 multiply(proj,view,vp);multiply(vp,model,mvp);
 glUniformMatrix4fv(mvpLoc,1,GL_FALSE,mvp);glUniform4f(colorLoc,r,g,b,1);
 glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,sizeof(verts),verts,GL_STATIC_DRAW);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,3*sizeof(float),0);
 glDrawArrays(GL_TRIANGLES,0,36);
}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_init(JNIEnv*,jclass){
 GLuint v=shader(GL_VERTEX_SHADER,VS),f=shader(GL_FRAGMENT_SHADER,FS);program=glCreateProgram();glAttachShader(program,v);glAttachShader(program,f);glLinkProgram(program);
 mvpLoc=glGetUniformLocation(program,"uMVP");colorLoc=glGetUniformLocation(program,"uColor");
 glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glEnable(GL_DEPTH_TEST);glClearColor(0.36f,0.58f,0.76f,1);
}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_resize(JNIEnv*,jclass,jint w,jint h){screenW=std::max(1,(int)w);screenH=std::max(1,(int)h);glViewport(0,0,w,h);}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_input(JNIEnv*,jclass,jfloat x,jfloat y,jint a){moveX=x;moveY=y;attack=a;}
extern "C" JNIEXPORT void JNICALL Java_com_moondestiny_game_NativeBridge_render(JNIEnv*,jclass){
 t+=0.016f;px+=moveX*0.035f;pz+=moveY*0.035f;px=std::clamp(px,-15.0f,15.0f);pz=std::clamp(pz,-18.0f,18.0f);
 glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glUseProgram(program);
 drawBox(0,-0.25f,0,22,0.25f,25,0.25f,0.48f,0.24f); // village ground
 // main avenue and plaza
 drawBox(0,0.01f,0,2.2f,0.02f,24,0.48f,0.43f,0.36f);
 drawBox(0,0.02f,-2,8,0.025f,4,0.62f,0.57f,0.47f);
 // buildings: base + colored roof
 for(int i=0;i<5;i++){
   float z=-16+i*7.0f;
   drawBox(-7,1.0f,z,2.4f,1.0f,2.1f,0.82f,0.72f,0.56f);
   drawBox(-7,2.15f,z,2.8f,0.25f,2.5f,0.55f,0.18f,0.16f);
   drawBox(7,1.0f,z+2,2.4f,1.0f,2.1f,0.78f,0.67f,0.52f);
   drawBox(7,2.15f,z+2,2.8f,0.25f,2.5f,0.16f,0.32f,0.48f);
 }
 // Hokage tower landmark
 drawBox(0,2.0f,-19,3.0f,2.0f,2.5f,0.88f,0.78f,0.62f);
 drawBox(0,4.3f,-19,3.6f,0.35f,3.0f,0.65f,0.18f,0.15f);
 // training posts and pond
 drawBox(12,0.35f,12,4,0.08f,3,0.16f,0.40f,0.68f);
 for(int i=0;i<4;i++)drawBox(9+i*2,0.7f,8,0.12f,0.7f,0.12f,0.48f,0.28f,0.13f);
 // trees around village perimeter
 for(int i=0;i<12;i++){float z=-20+i*3.5f;drawBox(-18,1.1f,z,0.25f,1.1f,0.25f,0.28f,0.17f,0.10f);drawBox(-18,2.5f,z,1.1f,1.3f,1.1f,0.12f,0.38f,0.18f);drawBox(18,1.1f,z,0.25f,1.1f,0.25f,0.28f,0.17f,0.10f);drawBox(18,2.5f,z,1.1f,1.3f,1.1f,0.12f,0.38f,0.18f);}
 // player avatar placeholder, changes color when attack is held
 drawBox(px,0.65f,pz,0.38f,0.65f,0.32f,attack?1.0f:0.20f,attack?0.45f:0.32f,attack?0.12f:0.85f);
}
