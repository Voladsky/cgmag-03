#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <iostream>

#define WIDTH 800
#define HEIGHT 600

struct GameState{
    float cameraAngle = 0;
    float cameraDistance = 5;
    float cameraHeight = 0;

    float modelScale = 1;
    glm::vec3 modelPos = {0,0,-3};

    int scene = 1;
};

GameState g;

void framebuffer_size_callback(GLFWwindow*,int w,int h){
    glViewport(0,0,w,h);
}

void processInput(GLFWwindow* window){

    float s = .05f;
    float cs = .03f;
    float obj_s = .02f;

    if(glfwGetKey(window,GLFW_KEY_ESCAPE)==GLFW_PRESS)
        glfwSetWindowShouldClose(window,true);

    if(glfwGetKey(window,GLFW_KEY_1)==GLFW_PRESS) g.scene=1;
    if(glfwGetKey(window,GLFW_KEY_2)==GLFW_PRESS) g.scene=2;

    if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS) g.modelPos.y+=s;
    if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS) g.modelPos.y-=s;
    if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS) g.modelPos.x-=s;
    if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS) g.modelPos.x+=s;

    if(glfwGetKey(window,GLFW_KEY_Q)==GLFW_PRESS) g.modelPos.z-=s;
    if(glfwGetKey(window,GLFW_KEY_E)==GLFW_PRESS) g.modelPos.z+=s;

    if(glfwGetKey(window,GLFW_KEY_EQUAL)==GLFW_PRESS) g.modelScale+=obj_s;
    if(glfwGetKey(window,GLFW_KEY_MINUS)==GLFW_PRESS) g.modelScale-=obj_s;

    if(glfwGetKey(window,GLFW_KEY_LEFT)==GLFW_PRESS) g.cameraAngle-=cs;
    if(glfwGetKey(window,GLFW_KEY_RIGHT)==GLFW_PRESS) g.cameraAngle+=cs;

    if(glfwGetKey(window,GLFW_KEY_UP)==GLFW_PRESS) g.cameraDistance-=s;
    if(glfwGetKey(window,GLFW_KEY_DOWN)==GLFW_PRESS) g.cameraDistance+=s;

    if(glfwGetKey(window,GLFW_KEY_PAGE_UP)==GLFW_PRESS) g.cameraHeight+=s;
    if(glfwGetKey(window,GLFW_KEY_PAGE_DOWN)==GLFW_PRESS) g.cameraHeight-=s;
}

bool init(){
    if(!glfwInit()) return false;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    return true;
}

class Shader{
public:
    GLuint id;

    Shader(const char* vs,const char* fs){

        GLuint v=glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(v,1,&vs,NULL);
        glCompileShader(v);

        GLuint f=glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(f,1,&fs,NULL);
        glCompileShader(f);

        id=glCreateProgram();
        glAttachShader(id,v);
        glAttachShader(id,f);
        glLinkProgram(id);

        glDeleteShader(v);
        glDeleteShader(f);
    }

    void use(){glUseProgram(id);}

    void setMat4(const char* n,const glm::mat4& m){
        glUniformMatrix4fv(glGetUniformLocation(id,n),1,GL_FALSE,glm::value_ptr(m));
    }

    void setVec3Array(const char* n,int c,const float* v){
        glUniform3fv(glGetUniformLocation(id,n),c,v);
    }

    void setInt(const char* n,int v){
        glUniform1i(glGetUniformLocation(id,n),v);
    }
};

class Mesh{
public:
    GLuint VAO,VBO,EBO;
    int indexCount;

    Mesh(const std::vector<float>& verts,const std::vector<unsigned int>& inds){

        indexCount=inds.size();

        glGenVertexArrays(1,&VAO);
        glGenBuffers(1,&VBO);
        glGenBuffers(1,&EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER,VBO);
        glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(float),verts.data(),GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,inds.size()*sizeof(unsigned int),inds.data(),GL_STATIC_DRAW);

        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,3*sizeof(float),(void*)0);
        glEnableVertexAttribArray(0);

        glBindVertexArray(0);
    }

    void draw(){
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES,indexCount,GL_UNSIGNED_INT,0);
    }
};

const char* vsColor=R"(#version 330 core
layout(location=0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main(){
    gl_Position = projection*view*model*vec4(aPos,1.0);
}
)";

const char* fsColor=R"(#version 330 core
out vec4 FragColor;

uniform vec3 faceColors[6];

void main(){
    int face = gl_PrimitiveID / 2;
    FragColor = vec4(faceColors[face],1.0);
}
)";

const char* vsProc=R"(#version 330 core
layout(location=0) in vec3 aPos;

out vec3 vPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main(){
    vec4 world = model * vec4(aPos,1.0);
    gl_Position = projection*view*world;
    vPos = aPos;
}
)";

const char* fsProc=R"(#version 330 core
in vec3 vPos;
out vec4 FragColor;

uniform int patternType;

void main(){

    vec3 c1 = vec3(0.9,0.2,0.2);
    vec3 c2 = vec3(0.2,0.8,0.2);

    float k = 4.0;

    if(patternType==0){
        int x=int(floor(vPos.x*k));
        int y=int(floor(vPos.y*k));
        if((x+y)%2==0) FragColor=vec4(c1,1);
        else FragColor=vec4(c2,1);
    }
    else if(patternType==1){
        int d=int(floor((vPos.x+vPos.y)*k));
        if(d%2==0) FragColor=vec4(c1,1);
        else FragColor=vec4(c2,1);
    }
    else{
        int h=int(floor(vPos.y*k));
        if(h%2==0) FragColor=vec4(c1,1);
        else FragColor=vec4(c2,1);
    }
}
)";

int main(){

    init();

    GLFWwindow* window = glfwCreateWindow(WIDTH,HEIGHT,"Scenes",NULL,NULL);
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window,framebuffer_size_callback);

    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    glEnable(GL_DEPTH_TEST);

    Shader colorShader(vsColor,fsColor);
    Shader procShader(vsProc,fsProc);

    std::vector<float> vertices={
    -0.5,-0.5, 0.5,
     0.5,-0.5, 0.5,
     0.5, 0.5, 0.5,
    -0.5, 0.5, 0.5,
    -0.5,-0.5,-0.5,
     0.5,-0.5,-0.5,
     0.5, 0.5,-0.5,
    -0.5, 0.5,-0.5
    };

    std::vector<unsigned int> indices={
    0,1,2,2,3,0,
    4,6,5,4,7,6,
    4,0,3,4,3,7,
    1,5,6,1,6,2,
    3,2,6,3,6,7,
    4,5,1,4,1,0
    };

    Mesh cube(vertices,indices);

    std::vector<float> colors={
    1,0,0,
    0,1,0,
    0,0,1,
    1,1,0,
    0,1,1,
    1,0,1
    };

    while(!glfwWindowShouldClose(window)){

        processInput(window);

        glClearColor(0.2,0.3,0.3,1);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

        glm::mat4 projection=glm::perspective(glm::radians(45.f),(float)WIDTH/HEIGHT,0.1f,100.f);

        glm::vec3 cam(
            sin(g.cameraAngle)*g.cameraDistance,
            g.cameraHeight,
            cos(g.cameraAngle)*g.cameraDistance
        );

        glm::mat4 view=glm::lookAt(cam,glm::vec3(0,0,0),glm::vec3(0,1,0));

        if(g.scene==1){

            colorShader.use();

            glm::mat4 model=glm::translate(glm::mat4(1),g.modelPos);
            model=glm::scale(model,glm::vec3(g.modelScale));
            model=glm::rotate(model,(float)glfwGetTime(),glm::vec3(0.5,1,0));

            colorShader.setMat4("model",model);
            colorShader.setMat4("view",view);
            colorShader.setMat4("projection",projection);
            colorShader.setVec3Array("faceColors",6,colors.data());

            cube.draw();
        }

        if(g.scene==2){

            procShader.use();
            procShader.setMat4("view",view);
            procShader.setMat4("projection",projection);

            for(int i=0;i<3;i++){

                glm::mat4 model=glm::mat4(1);

                model=glm::translate(model,glm::vec3((i-1)*2.5f,0,-3));
                model=glm::translate(model,g.modelPos);
                model=glm::scale(model,glm::vec3(g.modelScale));
                //model=glm::rotate(model,(float)glfwGetTime(),glm::vec3(0.5,1,0));

                procShader.setMat4("model",model);
                procShader.setInt("patternType",i);

                cube.draw();
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
}