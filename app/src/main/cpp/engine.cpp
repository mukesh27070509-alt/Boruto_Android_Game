#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <cmath>
#include <vector>
#include <algorithm>

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR,"TBVEngine",__VA_ARGS__)
static GLuint program=0, vao=0, vbo=0;
static GLint mvpLoc=-1, colorLoc=-1, lightLoc=-1;
static int screenW=1, screenH=1;
static float moveX=0, moveZ=0, timeSec=0;
static float playerX=-1.15f, playerZ=1.0f, playerY=0, playerVY=0;
static float enemyX=1.15f, enemyZ=-1.0f, enemyY=0;
static float playerHP=100, enemyHP=140, chakra=100;
static float attackTimer=0, enemyAttackTimer=0, dashTimer=0, hitFlash=0;
static int character=0, combo=0;
static bool playerAlive=true, enemyAlive=true;

struct M { float v[16]; };
static M ident(){M a{};a.v[0]=a.v[5]=a.v[10]=a.v[15]=1;return a;}
static M mul(const M&a,const M&b){M r{};for(int c=0;c<4;c++)for(int i=0;i<4;i++)for(int k=0;k<4;k++)r.v[c*4+i]+=a.v[k*4+i]*b.v[c*4+k];return r;}
static M tr(float x,float y,float z){M m=ident();m.v[12]=x;m.v[13]=y;m.v[14]=z;return m;}
static M sc(float x,float y,float z){M m=ident();m.v[0]=x;m.v[5]=y;m.v[10]=z;return m;}
static M ry(float a){M m=ident();float c=cosf(a),s=sinf(a);m.v[0]=c;m.v[2]=-s;m.v[8]=s;m.v[10]=c;return m;}
static M perspective(float aspect){M m{};float f=1.0f/tanf(.78f*.5f);m.v[0]=f/aspect;m.v[5]=f;m.v[10]=-1.002f;m.v[11]=-1;m.v[14]=-.2002f;return m;}
static M camera(){
    // fixed elevated arena camera
    M m=ident();
    m.v[0]=1; m.v[5]=.8944f; m.v[6]=-.4472f;
    m.v[9]=.3578f; m.v[10]=.7155f;
    m.v[13]=-1.79f; m.v[14]=-8.05f;
    return m;
}
static GLuint compileShader(GLenum type,const char*src){
    GLuint s=glCreateShader(type);glShaderSource(s,1,&src,nullptr);glCompileShader(s);
    GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){char log[1024];glGetShaderInfoLog(s,1024,nullptr,log);LOGE("shader compile: %s",log);}
    return s;
}
static void initGL(){
    const char*vs="#version 300 es\nlayout(location=0) in vec3 p;layout(location=1) in vec3 n;uniform mat4 mvp;out float shade;void main(){vec3 N=normalize(n);float d=max(dot(N,normalize(vec3(-.4,.8,.5))),0.0);shade=.48+step(.22,d)*.25+step(.65,d)*.27;gl_Position=mvp*vec4(p,1.0);}";
    const char*fs="#version 300 es\nprecision mediump float;in float shade;uniform vec4 color;out vec4 frag;void main(){frag=vec4(color.rgb*shade,color.a);}";
    GLuint vsid=compileShader(GL_VERTEX_SHADER,vs),fsid=compileShader(GL_FRAGMENT_SHADER,fs);
    program=glCreateProgram();glAttachShader(program,vsid);glAttachShader(program,fsid);glLinkProgram(program);
    glDeleteShader(vsid);glDeleteShader(fsid);
    GLint linked=0;glGetProgramiv(program,GL_LINK_STATUS,&linked);if(!linked)LOGE("program link failed");
    mvpLoc=glGetUniformLocation(program,"mvp");colorLoc=glGetUniformLocation(program,"color");
    // Unit cube with position + normal. 36 vertices.
    const float verts[]={
    -1,-1,-1,0,0,-1, 1,-1,-1,0,0,-1, 1,1,-1,0,0,-1, -1,-1,-1,0,0,-1, 1,1,-1,0,0,-1, -1,1,-1,0,0,-1,
    -1,-1,1,0,0,1, 1,1,1,0,0,1, 1,-1,1,0,0,1, -1,-1,1,0,0,1, -1,1,1,0,0,1, 1,1,1,0,0,1,
    -1,-1,-1,-1,0,0, -1,1,-1,-1,0,0, -1,1,1,-1,0,0, -1,-1,-1,-1,0,0, -1,1,1,-1,0,0, -1,-1,1,-1,0,0,
    1,-1,-1,1,0,0, 1,-1,1,1,0,0, 1,1,1,1,0,0, 1,-1,-1,1,0,0, 1,1,1,1,0,0, 1,1,-1,1,0,0,
    -1,-1,-1,0,-1,0, -1,-1,1,0,-1,0, 1,-1,1,0,-1,0, -1,-1,-1,0,-1,0, 1,-1,1,0,-1,0, 1,-1,-1,0,-1,0,
    -1,1,-1,0,1,0, 1,1,1,0,1,0, -1,1,1,0,1,0, -1,1,-1,0,1,0, 1,1,-1,0,1,0, 1,1,1,0,1,0};
    glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(verts),verts,GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);
    glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));
    glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glClearColor(.025f,.045f,.075f,1);
}
static void cube(const M&vp,float x,float y,float z,float sx,float sy,float sz,float r,float g,float b){
    M model=mul(tr(x,y,z),sc(sx,sy,sz)),m=mul(vp,model);
    glUniformMatrix4fv(mvpLoc,1,GL_FALSE,m.v);glUniform4f(colorLoc,r,g,b,1);glDrawArrays(GL_TRIANGLES,0,36);
}
static void fighter(const M&vp,float x,float y,float z,float yaw,float r,float g,float b,bool enemy){
    M root=mul(tr(x,y,z),ry(yaw));
    auto part=[&](float a,float h,float c,float sx,float sy,float sz,float cr,float cg,float cb){
        M local=mul(root,tr(a,h,c));M model=mul(local,sc(sx,sy,sz));M m=mul(vp,model);
        glUniformMatrix4fv(mvpLoc,1,GL_FALSE,m.v);glUniform4f(colorLoc,cr,cg,cb,1);glDrawArrays(GL_TRIANGLES,0,36);
    };
    part(0,.95f,0,.30f,.46f,.21f,r,g,b);
    part(0,1.58f,0,.22f,.22f,.22f,.91f,.68f,.52f);
    part(0,1.82f,-.015f,.29f,.11f,.26f,.055f,.075f,.13f);
    part(-.36f,1.0f,0,.12f,.36f,.13f,r*.78f,g*.78f,b*.78f);
    part(.36f,1.0f,0,.12f,.36f,.13f,r*.78f,g*.78f,b*.78f);
    part(-.15f,.31f,0,.13f,.30f,.14f,.10f,.13f,.19f);
    part(.15f,.31f,0,.13f,.30f,.14f,.10f,.13f,.19f);
    if(!enemy) {
        // Four original, selectable shinobi silhouettes built from low-poly primitives.
        if(character==0) { // Storm Runner: bright shoulder guards and a trailing scarf
            part(-.34f,1.27f,0,.19f,.16f,.24f,.18f,.82f,1.0f);
            part(.34f,1.27f,0,.19f,.16f,.24f,.18f,.82f,1.0f);
            part(.0f,1.02f,.29f,.09f,.10f,.38f,.12f,.66f,.95f);
        } else if(character==1) { // Crimson Guard: broad armor and crest
            part(0,1.28f,0,.39f,.18f,.26f,.48f,.08f,.13f);
            part(0,1.92f,-.02f,.08f,.18f,.08f,.95f,.28f,.18f);
            part(-.40f,.95f,0,.16f,.30f,.17f,.60f,.12f,.16f);
            part(.40f,.95f,0,.16f,.30f,.17f,.60f,.12f,.16f);
        } else if(character==2) { // Azure Sage: robe panels and a forehead mark
            part(0,.73f,.225f,.22f,.35f,.045f,.12f,.28f,.68f);
            part(0,1.60f,.225f,.045f,.055f,.035f,.92f,.88f,.50f);
            part(-.31f,.62f,.02f,.12f,.42f,.15f,.16f,.38f,.78f);
            part(.31f,.62f,.02f,.12f,.42f,.15f,.16f,.38f,.78f);
        } else { // Eclipse Vessel: dark mantle and glowing shoulder marks
            part(0,1.20f,-.12f,.34f,.38f,.10f,.10f,.08f,.22f);
            part(-.35f,1.28f,.02f,.10f,.09f,.08f,.65f,.28f,.95f);
            part(.35f,1.28f,.02f,.10f,.09f,.08f,.65f,.28f,.95f);
            part(0,1.85f,-.04f,.25f,.08f,.28f,.22f,.12f,.38f);
        }
        if(attackTimer>.35f) part(.52f,1.12f,-.02f,.32f,.09f,.09f,.18f,.75f,1.0f);
    }
    if(enemy && hitFlash>0) part(0,1.1f,.22f,.34f,.42f,.05f,1.0f,.8f,.18f);
}
static void renderScene(){
    glViewport(0,0,screenW,screenH);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    M vp=mul(perspective((float)screenW/(float)std::max(1,screenH)),camera());
    glUseProgram(program);glBindVertexArray(vao);
    cube(vp,0,-.18f,0,5.8f,.16f,5.8f,.10f,.17f,.20f);
    for(int i=0;i<12;i++){float a=i*6.2831853f/12.0f;cube(vp,cosf(a)*4.65f,.82f,sinf(a)*4.65f,.24f,.82f,.24f,.20f,.27f,.34f);}
    // Arena markings
    cube(vp,0,-.005f,0,2.5f,.015f,.035f,.30f,.43f,.49f);
    const float palette[4][3]={{.10f,.48f,.86f},{.72f,.12f,.18f},{.16f,.36f,.72f},{.30f,.16f,.48f}};
    float pr=palette[character][0],pg=palette[character][1],pb=palette[character][2];
    fighter(vp,playerX,playerY,playerZ,0,pr,pg,pb,false);
    if(enemyAlive) fighter(vp,enemyX,enemyY,enemyZ,3.14159f,.78f,.15f,.22f,true);
}
static void update(float dt){
    timeSec+=dt;chakra=std::min(100.0f,chakra+3.5f*dt);attackTimer=std::max(0.0f,attackTimer-dt);enemyAttackTimer=std::max(0.0f,enemyAttackTimer-dt);
    dashTimer=std::max(0.0f,dashTimer-dt);hitFlash=std::max(0.0f,hitFlash-dt);
    if(playerAlive){
        const float speed[4]={4.1f,3.45f,3.7f,3.9f};
        playerX+=moveX*speed[character]*dt;playerZ+=moveZ*speed[character]*dt;
        if(dashTimer>0){playerX+=moveX*5.0f*dt;playerZ+=moveZ*5.0f*dt;}
        playerVY-=18.0f*dt;playerY+=playerVY*dt;
        if(playerY<0){playerY=0;playerVY=0;}
        playerX=std::clamp(playerX,-4.1f,4.1f);playerZ=std::clamp(playerZ,-4.1f,4.1f);
    }
    if(enemyAlive){
        float dx=playerX-enemyX,dz=playerZ-enemyZ,dist=sqrtf(dx*dx+dz*dz);
        if(dist>1.35f && dist>.001f){enemyX+=(dx/dist)*1.55f*dt;enemyZ+=(dz/dist)*1.55f*dt;}
        else if(enemyAttackTimer<=0 && playerAlive){enemyAttackTimer=1.15f;playerHP=std::max(0.0f,playerHP-8.0f);hitFlash=.15f;if(playerHP<=0)playerAlive=false;}
        enemyX=std::clamp(enemyX,-4.2f,4.2f);enemyZ=std::clamp(enemyZ,-4.2f,4.2f);
    }
}
extern "C" JNIEXPORT void JNICALL Java_com_example_tbv_MainActivity_00024Renderer_nativeInit(JNIEnv*,jclass){initGL();}
extern "C" JNIEXPORT void JNICALL Java_com_example_tbv_MainActivity_00024Renderer_nativeResize(JNIEnv*,jclass,jint w,jint h){screenW=w;screenH=h;}
extern "C" JNIEXPORT void JNICALL Java_com_example_tbv_MainActivity_00024Renderer_nativeFrame(JNIEnv*,jclass){
    static double last=0; // elapsedRealtime is not available here; use bounded frame step.
    (void)last;float dt=1.0f/60.0f;update(dt);renderScene();
}
extern "C" JNIEXPORT void JNICALL Java_com_example_tbv_MainActivity_00024Renderer_nativeMove(JNIEnv*,jclass,jfloat x,jfloat z){moveX=std::clamp((float)x,-1.0f,1.0f);moveZ=std::clamp((float)z,-1.0f,1.0f);}
extern "C" JNIEXPORT void JNICALL Java_com_example_tbv_MainActivity_00024Renderer_nativeAction(JNIEnv*,jclass,jint action){
    if(action==1 && playerAlive && enemyAlive && attackTimer<=0){attackTimer=.55f;combo=(combo+1)%3;float dx=enemyX-playerX,dz=enemyZ-playerZ;if(sqrtf(dx*dx+dz*dz)<2.15f){const float hit[4]={13.0f,18.0f,14.0f,15.0f};enemyHP-=hit[character]*(combo==2?1.45f:1.0f);if(enemyHP<=0)enemyAlive=false;}}
    else if(action==2 && enemyAlive){const float cost[4]={22.0f,30.0f,18.0f,26.0f};const float power[4]={34.0f,43.0f,29.0f,38.0f};if(chakra>=cost[character]){chakra-=cost[character];float dx=enemyX-playerX,dz=enemyZ-playerZ;if(sqrtf(dx*dx+dz*dz)<(character==2?4.5f:3.8f)){enemyHP-=power[character];if(enemyHP<=0)enemyAlive=false;}}}
    else if(action==3){dashTimer=.22f;}
    else if(action==4 && playerY<=.001f){playerVY=7.0f;}
    else if(action==5){character=(character+1)%4;}
    else if(action==6){playerX=-1.15f;playerZ=1.0f;playerY=0;playerVY=0;enemyX=1.15f;enemyZ=-1.0f;playerHP=100;enemyHP=140;chakra=100;playerAlive=true;enemyAlive=true;attackTimer=0;enemyAttackTimer=0;combo=0;}
}
