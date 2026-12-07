#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <vector>
#include <algorithm>
#include <string>

// Include stb_image for texture loading
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Define basic vector and matrix structures
struct Vec3 { float x,y,z; };
struct Vec2 { float x,y; };

// Define a 4x4 matrix structure
struct Mat4 {
    float m[16];
    Mat4() { std::fill(m,m+16,0.0f); }
};

// Define basic vector and matrix operations
// Identity matrix
Mat4 identity(){
    Mat4 r;
    r.m[0]=r.m[5]=r.m[10]=r.m[15]=1.0f;
    return r;
}

// Matrix multiplication
Mat4 multiply(const Mat4& a,const Mat4& b){
    Mat4 r;
    for(int c=0;c<4;c++)for(int row=0;row<4;row++)
        r.m[c*4+row]=a.m[0*4+row]*b.m[c*4+0]+a.m[1*4+row]*b.m[c*4+1]+a.m[2*4+row]*b.m[c*4+2]+a.m[3*4+row]*b.m[c*4+3];
    return r;
}

// Translation matrix
Mat4 translation(float x,float y,float z){
    Mat4 r=identity();
    r.m[12]=x;r.m[13]=y;r.m[14]=z;
    return r;
}

// Scaling matrix
Vec3 normalize(Vec3 v){
    float l=sqrt(v.x*v.x+v.y*v.y+v.z*v.z);
    if(l==0)return {0,0,0};
    return {v.x/l,v.y/l,v.z/l};
}

// Cross product
Vec3 cross(Vec3 a,Vec3 b){
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}

// Subtract two vectors
Vec3 subtract(Vec3 a,Vec3 b){ return {a.x-b.x,a.y-b.y,a.z-b.z}; }

// Create a view matrix - camera looking from eye to center with up vector
Mat4 lookAt(Vec3 eye,Vec3 center,Vec3 up){
    // Compute the forward, right, and up vectors
    Vec3 f=normalize(subtract(center,eye));
    Vec3 s=normalize(cross(f,up));
    Vec3 u=cross(s,f);

    // Create the view matrix
    // World to camera space transformation
    Mat4 r=identity();
    r.m[0]=s.x;r.m[1]=u.x;r.m[2]=-f.x;
    r.m[4]=s.y;r.m[5]=u.y;r.m[6]=-f.y;
    r.m[8]=s.z;r.m[9]=u.z;r.m[10]=-f.z;
    r.m[12]=-(s.x*eye.x+s.y*eye.y+s.z*eye.z);
    r.m[13]=-(u.x*eye.x+u.y*eye.y+u.z*eye.z);
    r.m[14]=f.x*eye.x+f.y*eye.y+f.z*eye.z;
    return r;
}

// Create a perspective projection matrix - field of view in radians, aspect ratio, near and far visible planes
Mat4 perspective(float fov,float aspect,float near,float far){
    Mat4 r;
    float t=tan(fov/2.0f);
    r.m[0]=1.0f/(aspect*t);
    r.m[5]=1.0f/t;
    r.m[10]=-(far+near)/(far-near);
    r.m[11]=-1.0f;
    r.m[14]=-(2.0f*far*near)/(far-near);
    return r;
}

// Create an orthographic projection matrix - used for shadow mapping
Mat4 orthographic(float l,float r,float b,float t,float n,float f){
    Mat4 m=identity();
    m.m[0]=2.0f/(r-l);
    m.m[5]=2.0f/(t-b);
    m.m[10]=-2.0f/(f-n);
    m.m[12]=-(r+l)/(r-l);
    m.m[13]=-(t+b)/(t-b);
    m.m[14]=-(f+n)/(f-n);
    return m;
}

// Define a simple Mesh structure to hold Vertex Array Object (how vertices are organized), Vertex Buffer Object (actual vertex data), and vertex count
struct Mesh {
    GLuint VAO=0,VBO=0;
    int count=0;
};

// Add a triangle to the vertex buffer with normals calculated from the vertices
void addTriangle(std::vector<float>& v,Vec3 a,Vec3 b,Vec3 c){
    Vec3 n=normalize(cross(subtract(b,a),subtract(c,a)));
    Vec3 p[3]={a,b,c};
    for(auto q:p){ v.push_back(q.x);v.push_back(q.y);v.push_back(q.z);v.push_back(n.x);v.push_back(n.y);v.push_back(n.z); }
}

// Create a mesh from a list of vertices (each vertex has 3 positions values (location) and 3 normal components (direction))
Mesh createMesh(const std::vector<float>& vertices){
    Mesh mesh;
    mesh.count=vertices.size()/6;
    // Generate and bind the Vertex Array Object (VAO) and Vertex Buffer Object (VBO)
    glGenVertexArrays(1,&mesh.VAO);
    glGenBuffers(1,&mesh.VBO);
    glBindVertexArray(mesh.VAO);
    glBindBuffer(GL_ARRAY_BUFFER,mesh.VBO);
    // Upload the vertex data to the GPU
    glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(float),vertices.data(),GL_STATIC_DRAW);
    // Define the layout of the vertex data: position (3 floats) and normal (3 floats)
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
    return mesh;
}

// Create a textured mesh from a list of vertices (each vertex has 3 position values, 3 normal components, and 2 texture coordinates)
Mesh createTexturedMesh(const std::vector<float>& vertices){
    // Set up VAO and VBO, upload vertex data, and define layout of vertex attributes for position, normal, and texture coordinates
    Mesh mesh;
    mesh.count=vertices.size()/8;
    glGenVertexArrays(1,&mesh.VAO);
    glGenBuffers(1,&mesh.VBO);
    glBindVertexArray(mesh.VAO);
    glBindBuffer(GL_ARRAY_BUFFER,mesh.VBO);
    // Upload the vertex data to the GPU
    glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(float),vertices.data(),GL_STATIC_DRAW);
    // Define the layout of the vertex data: position (3 floats), normal (3 floats), and texture coordinates (2 floats)
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
    return mesh;
}

// Create a simple floor mesh with two textured triangles forming a square (40x40 units on the XZ plane at Y=0)
Mesh createFloor(){
    std::vector<float> v;
    auto addTexturedTriangle=[&](Vec3 a,Vec3 b,Vec3 c,Vec2 ta,Vec2 tb,Vec2 tc){
        Vec3 n={0,1,0};
        Vec3 p[3]={a,b,c};
        Vec2 t[3]={ta,tb,tc};
        for(int i=0;i<3;i++){
            v.push_back(p[i].x);v.push_back(p[i].y);v.push_back(p[i].z);
            v.push_back(n.x);v.push_back(n.y);v.push_back(n.z);
            v.push_back(t[i].x);v.push_back(t[i].y);
        }
    };

    addTexturedTriangle({-20,0,-20},{20,0,-20},{20,0,20},{0,0},{1,0},{1,1});
    addTexturedTriangle({-20,0,-20},{20,0,20},{-20,0,20},{0,0},{1,1},{0,1});
    return createTexturedMesh(v);
}

// Create a textured cylinder mesh (sundial base) with specified radius, height, and number of segments (sides)
Mesh createTexturedCylinder(float radius,float height,int segments){
    // Create a vertex buffer for the cylinder mesh
    std::vector<float> v;
    // Define the bottom and top Y coordinates of the cylinder
    float y0=0,y1=height;
    // Lambda function to add a textured triangle to the vertex buffer
    auto addTexturedTriangle=[&](Vec3 a,Vec3 b,Vec3 c,Vec3 na,Vec3 nb,Vec3 nc,Vec2 ta,Vec2 tb,Vec2 tc){
        // Store the positions, normals, and texture coordinates for the triangle vertices
        Vec3 p[3]={a,b,c};
        Vec3 n[3]={na,nb,nc};
        Vec2 t[3]={ta,tb,tc};
        // Add the vertex data for each vertex of the triangle to the buffer
        for(int i=0;i<3;i++){
            v.push_back(p[i].x);v.push_back(p[i].y);v.push_back(p[i].z);
            v.push_back(n[i].x);v.push_back(n[i].y);v.push_back(n[i].z);
            v.push_back(t[i].x);v.push_back(t[i].y);
        }
    };

    // Loop through each segment of the cylinder to create the side faces and top/bottom caps
    for(int i=0;i<segments;i++){
        // Calculate the angles for the current and next segment
        float a1=2*M_PI*i/segments;
        float a2=2*M_PI*(i+1)/segments;
        // Calculate the texture coordinates for the current and next segment
        const float sideTextureRepeats=12.0f;
        float u1=(float)i/segments*sideTextureRepeats;
        float u2=(float)(i+1)/segments*sideTextureRepeats;
        // Define the positions of the bottom and top vertices for the current segment
        Vec3 b1={radius*cos(a1),y0,radius*sin(a1)};
        Vec3 b2={radius*cos(a2),y0,radius*sin(a2)};
        Vec3 t1={radius*cos(a1),y1,radius*sin(a1)};
        Vec3 t2={radius*cos(a2),y1,radius*sin(a2)};
        // Define the normals for the side faces of the cylinder
        Vec3 n1={cos(a1),0,sin(a1)};
        Vec3 n2={cos(a2),0,sin(a2)};
        // Add the two triangles for the side face of the cylinder segment
        addTexturedTriangle(t1,t2,b2,n1,n2,n2,{u1,1.0f},{u2,1.0f},{u2,0.0f});
        addTexturedTriangle(t1,b2,b1,n1,n2,n1,{u1,1.0f},{u2,0.0f},{u1,0.0f});
        // Add the top and bottom caps of the cylinder
        addTexturedTriangle({0,y1,0},t2,t1,{0,1,0},{0,1,0},{0,1,0},{0.5f,0.5f},{0.5f+0.5f*cos(a2),0.5f+0.5f*sin(a2)},{0.5f+0.5f*cos(a1),0.5f+0.5f*sin(a1)});
        addTexturedTriangle({0,y0,0},b1,b2,{0,-1,0},{0,-1,0},{0,-1,0},{0.5f,0.5f},{0.5f+0.5f*cos(a1),0.5f+0.5f*sin(a1)},{0.5f+0.5f*cos(a2),0.5f+0.5f*sin(a2)});
    }

    return createTexturedMesh(v);
}

// Create a mesh for the hour marks on the sundial - Roman numerals and strokes
Mesh createHourMarks(){
    // Create a vertex buffer for the hour marks mesh
    std::vector<float> v;
    // Define constants for the radius of the hour marks, Y position, stroke width, glyph dimensions, and spacing
    const float radius=1.95f;
    const float y=0.73f;
    const float strokeWidth=0.08f;
    const float glyphHeight=0.38f;
    const float glyphWidth=0.20f;
    const float glyphSpacing=0.045f;

    // Lambda function to add a textured triangle to the vertex buffer
    auto addTexturedTriangle=[&](Vec3 a,Vec3 b,Vec3 c,Vec2 ta,Vec2 tb,Vec2 tc){
        Vec3 n={0,1,0};
        Vec3 p[3]={a,b,c};
        Vec2 t[3]={ta,tb,tc};
        for(int i=0;i<3;i++){
            v.push_back(p[i].x);v.push_back(p[i].y);v.push_back(p[i].z);
            v.push_back(n.x);v.push_back(n.y);v.push_back(n.z);
            v.push_back(t[i].x);v.push_back(t[i].y);
        }
    };

    // Lambda function to add a stroke (line) for the hour marks
    auto addStroke=[&](float angle,float centerRadius,float x1,float z1,float x2,float z2){
        // Calculate the tangent and radial directions based on the angle
        float tangentX=-sin(angle),tangentZ=cos(angle);
        float radialX=cos(angle),radialZ=sin(angle);
        // Calculate the positions of the two endpoints of the stroke in 3D space
        float ax=centerRadius*radialX+x1*tangentX+z1*radialX;
        float az=centerRadius*radialZ+x1*tangentZ+z1*radialZ;
        float bx=centerRadius*radialX+x2*tangentX+z2*radialX;
        float bz=centerRadius*radialZ+x2*tangentZ+z2*radialZ;
        // Calculate the offsets for the stroke width
        float dx=bx-ax,dz=bz-az;
        float length=sqrt(dx*dx+dz*dz);
        float offsetX=strokeWidth*dz/(2.0f*length);
        float offsetZ=-strokeWidth*dx/(2.0f*length);

        // Define the four corners of the stroke rectangle and add two triangles to form the rectangle
        Vec3 p1={ax+offsetX,y,az+offsetZ};
        Vec3 p2={ax-offsetX,y,az-offsetZ};
        Vec3 p3={bx-offsetX,y,bz-offsetZ};
        Vec3 p4={bx+offsetX,y,bz+offsetZ};
        addTexturedTriangle(p1,p2,p3,{0,0},{1,0},{1,1});
        addTexturedTriangle(p1,p3,p4,{0,0},{1,1},{0,1});
    };

    // Lambda function to add a Roman numeral at a specific angle
    auto addNumeral=[&](float angle,const char* numeral){
        // Calculate the length of the numeral string and the total width of the numeral based on glyph width and spacing
        int length=(int)std::string(numeral).size();
        float totalWidth=length*glyphWidth+(length-1)*glyphSpacing;
        // Calculate the starting cursor position to center the numeral
        float cursor=-totalWidth/2.0f;
        
        // Loop through each character in the numeral string and add the corresponding strokes for 'I', 'V', and 'X'
        for(const char* character=numeral;*character;character++){
            // Calculate the center position of the current glyph and the top and bottom positions for the stroke
            float center=cursor+glyphWidth/2.0f;
            float top=glyphHeight/2.0f,bottom=-glyphHeight/2.0f;

            // Add the appropriate strokes for each Roman numeral character
            if(*character=='I')
                addStroke(angle,radius,center,bottom,center,top);
            else if(*character=='V'){
                addStroke(angle,radius,center-glyphWidth/2.0f,bottom,center,top);
                addStroke(angle,radius,center,top,center+glyphWidth/2.0f,bottom);
            }else if(*character=='X'){
                addStroke(angle,radius,center-glyphWidth/2.0f,bottom,center+glyphWidth/2.0f,top);
                addStroke(angle,radius,center-glyphWidth/2.0f,top,center+glyphWidth/2.0f,bottom);
            }

            // Move the cursor to the next glyph position
            cursor+=glyphWidth+glyphSpacing;
        }
    };

    // Define the Roman numerals for the hour marks on the sundial
    const char* numerals[]={"XII","I","II","III","IV","V","VI","VII","VIII","IX","X","XI"};

    // Loop through each hour mark and add the corresponding Roman numeral at the appropriate angle
    for(int i=0;i<12;i++){
        float a=2*M_PI*i/12.0f;
        addNumeral(a,numerals[i]);
    }

    return createTexturedMesh(v);
}

// Create a gnomon mesh
Mesh createGnomon(){
    // Create a vertex buffer for the gnomon mesh
    std::vector<float> v;
    // Define the radius and height of the gnomon and the number of segments for the circular base
    float radius=0.10f,height=2.0f;
    int segments=24;

    // Loop through each segment of the gnomon to create the side faces and top/bottom caps
    for(int i=0;i<segments;i++){
        // Calculate the angles for the current and next segment
        float a1=2*M_PI*i/segments,a2=2*M_PI*(i+1)/segments;
        // Define the positions of the bottom and top vertices for the current segment
        Vec3 b1={radius*cos(a1),0.34f,radius*sin(a1)};
        Vec3 b2={radius*cos(a2),0.34f,radius*sin(a2)};
        Vec3 t1={radius*cos(a1),0.34f+height,radius*sin(a1)};
        Vec3 t2={radius*cos(a2),0.34f+height,radius*sin(a2)};

        // Add the two triangles for the side face of the gnomon segment
        addTriangle(v,b1,b2,t2);
        addTriangle(v,b1,t2,t1);
        // Add the top and bottom caps of the gnomon
        addTriangle(v,{0,0.34f+height,0},t2,t1);
        addTriangle(v,{0,0.34f,0},b1,b2);
    }

    return createMesh(v);
}

// Create a sphere mesh (sun) with specified radius, number of stacks (latitude divisions), and slices (longitude divisions)
Mesh createSphere(float radius,int stacks,int slices){
    // Create a vertex buffer for the sphere mesh
    std::vector<float> v;

    // Loop through each stack and slice to create the triangles for the sphere surface
    for(int i=0;i<stacks;i++){
        // Calculate the angles for the current and next stack
        float p1=M_PI*i/stacks;
        float p2=M_PI*(i+1)/stacks;

        // Loop through each slice to create the triangles for the current stack
        for(int j=0;j<slices;j++){
            // Calculate the angles for the current and next slice
            float a1=2*M_PI*j/slices;
            float a2=2*M_PI*(j+1)/slices;
            // Calculate the positions of the four vertices for the current slice and stack
            Vec3 p1a={radius*sin(p1)*cos(a1),radius*cos(p1),radius*sin(p1)*sin(a1)};
            Vec3 p1b={radius*sin(p1)*cos(a2),radius*cos(p1),radius*sin(p1)*sin(a2)};
            Vec3 p2a={radius*sin(p2)*cos(a1),radius*cos(p2),radius*sin(p2)*sin(a1)};
            Vec3 p2b={radius*sin(p2)*cos(a2),radius*cos(p2),radius*sin(p2)*sin(a2)};

            // Add the triangles for the current slice and stack, handling the top and bottom caps of the sphere
            if(i==0)addTriangle(v,p1a,p2b,p2a);
            else if(i==stacks-1)addTriangle(v,p1a,p1b,p2a);
            else{
                addTriangle(v,p1a,p1b,p2b);
                addTriangle(v,p1a,p2b,p2a);
            }
        }
    }

    return createMesh(v);
}

// Vertex shader source code for rendering objects with lighting and shadows
const char* vertexShaderSource=R"(
// Vertex Shader
#version 330 core
// Input vertex attributes
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aTexCoord;

// Uniform matrices for model, view, projection, and light space transformation
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpaceMatrix;

// Output variables to the fragment shader
out vec3 FragPos;
out vec3 Normal;
out vec4 FragPosLightSpace;
out vec2 TexCoord;

// Main function for the vertex shader
void main(){
    // Transform the vertex position to world space and pass it to the fragment shader
    vec4 worldPos=model*vec4(aPos,1.0);
    FragPos=worldPos.xyz;
    // Transform the normal vector to world space and pass it to the fragment shader
    Normal=mat3(model)*aNormal;
    // Transform the vertex position to light space for shadow mapping and pass it to the fragment shader
    FragPosLightSpace=lightSpaceMatrix*worldPos;
    // Pass the texture coordinates to the fragment shader
    TexCoord=aTexCoord;
    // Calculate the final position of the vertex in clip space
    gl_Position=projection*view*worldPos;
}
)";

// Fragment shader source code for rendering objects with lighting, shadows, and optional textures
// This shader calculates the final color of each fragment based on the object's color, lighting from a light source, shadows from a shadow map, and optional texture blending. It also includes special handling for rendering a sun object and gold material with specular highlights.
const char* fragmentShaderSource=R"(
// Fragment Shader
#version 330 core
// Output color of the fragment
out vec4 FragColor;

// Input variables from the vertex shader
in vec3 FragPos;
in vec3 Normal;
in vec4 FragPosLightSpace;
in vec2 TexCoord;

// Uniform variables for object color, light position, camera position, shadow map, and texture settings
uniform vec3 objectColor;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform sampler2D shadowMap;
// Additional uniform variables for sun, base texture, texture blending, and gold material
uniform bool isSun;
uniform sampler2D baseTexture;
uniform bool useBaseTexture;
uniform float textureBlend;
uniform bool isGold;

// Function to calculate the shadow factor based on the fragment's position in light space
float calculateShadow(vec4 fragPosLightSpace){
    // Perform perspective divide to get normalized device coordinates
    vec3 projCoords=fragPosLightSpace.xyz/fragPosLightSpace.w;
    projCoords=projCoords*0.5+0.5;

    // If the fragment is outside the light's view frustum, return no shadow
    if(projCoords.z>1.0)return 0.0;
    if(projCoords.x<0.0||projCoords.x>1.0||projCoords.y<0.0||projCoords.y>1.0)return 0.0;

    // Get the current depth of the fragment in light space
    float currentDepth=projCoords.z;
    // Calculate the bias to prevent shadow acne based on the angle between the normal and light direction
    vec3 normal=normalize(Normal);
    vec3 lightDirection=normalize(lightPos-FragPos);
    float bias=max(0.01*(1.0-dot(normal,lightDirection)),0.002);

    // Initialize the shadow factor
    float shadow=0.0;
    // Calculate the size of a texel in the shadow map
    vec2 texelSize=1.0/textureSize(shadowMap,0);

    // Perform percentage-closer filtering (PCF) to smooth the shadow edges by sampling the shadow map in a 3x3 grid around the fragment's position
    for(int x=-1;x<=1;x++)
        // Loop through the neighboring texels in the shadow map
        for(int y=-1;y<=1;y++){
            float closestDepth=texture(shadowMap,projCoords.xy+vec2(x,y)*texelSize).r;
            if(currentDepth-bias>closestDepth)shadow+=1.0;
        }

    return shadow/9.0;
}

// Main function for the fragment shader
// Calculate the final color of the fragment based on lighting, shadows, and optional textures
void main(){
    // If the fragment is part of the sun object, set its color to the object color and return early
    if(isSun){
        FragColor=vec4(objectColor,1.0);
        return;
    }

    // Initialize the surface color to the object's base color
    vec3 surfaceColor=objectColor;
    // For sundial base, calculate tiled UV coordinates and apply noise offset to create a more natural look
    if(useBaseTexture){
        // Tile the texture coordinates to repeat the texture across the surface
        vec2 tiledUV=TexCoord*5.0;
        vec2 cell=floor(tiledUV);
        vec2 local=fract(tiledUV);
        // Generate a pseudo-random noise value based on the cell coordinates to create a subtle offset for the texture sampling
        float cellNoise=fract(sin(dot(cell,vec2(127.1,311.7)))*43758.5453123);
        vec2 offset=vec2(cellNoise-0.5)*0.12;
        vec2 tileUV=local+offset;
        // Sample the base texture using the modified UV coordinates and get the RGB color
        vec3 texColor=texture(baseTexture,tileUV).rgb;
        
        // Calculate edge distance for the grout effect and apply a smoothstep function to create a soft transition between the tile and grout
        float edge=min(min(local.x,local.y),min(1.0-local.x,1.0-local.y));
        float grout=smoothstep(0.06,0.0,edge);
        texColor=mix(texColor,texColor*0.75+vec3(0.14),grout);

        // Blend the base texture color with the object's base color based on the specified texture blend factor
        surfaceColor=mix(objectColor,texColor,textureBlend);
    }

    // Calculate the normal vector, light direction, and diffuse lighting factor based on the angle between the normal and light direction
    vec3 normal=normalize(Normal);
    vec3 lightDirection=normalize(lightPos-FragPos);
    float diffuse=max(dot(normal,lightDirection),0.0);

    // Calculate the shadow factor for the fragment based on its position in light space
    float shadow=calculateShadow(FragPosLightSpace);

    // Calculate the ambient lighting based on whether the material is gold or not, and combine it with the diffuse lighting and shadow factor to get the final lighting color
    vec3 ambient=surfaceColor*(isGold ? 0.55 : 0.35);
    vec3 lighting=ambient+surfaceColor*diffuse*(1.0-shadow);

    // If the material is gold, calculate the specular highlights based on the view direction and light direction, and add it to the final lighting color
    if(isGold){
        // Calculate the view direction and halfway vector between the light direction and view direction
        vec3 viewDirection=normalize(viewPos-FragPos);
        vec3 halfwayDirection=normalize(lightDirection+viewDirection);
        // Calculate the view-facing factor and the broad and sharp specular highlights based on the angle between the normal and halfway direction
        float viewFacing=max(dot(normal,viewDirection),0.0);
        float broadSpecular=pow(max(dot(normal,halfwayDirection),0.0),32.0);
        float sharpSpecular=pow(max(dot(normal,halfwayDirection),0.0),128.0);
        // Calculate the gold reflection color based on the view-facing factor and specular highlights, and add it to the final lighting color with a shadow factor
        vec3 goldReflection=vec3(1.0,0.68,0.20)*(0.28*viewFacing+0.50*broadSpecular+0.75*sharpSpecular);
        lighting+=goldReflection*(0.65+0.35*(1.0-shadow));
    }
    // Set the final fragment color with an alpha value of 1.0 (fully opaque)
    FragColor=vec4(lighting,1.0);
}
)";

// Vertex shader source code for rendering the shadow map
const char* shadowVertexShaderSource=R"(
// Shadow Map Vertex Shader
#version 330 core
// Input vertex attribute for position
layout(location=0) in vec3 aPos;

// Uniform matrices for model transformation and light space transformation
uniform mat4 model;
uniform mat4 lightSpaceMatrix;

// Main function for the shadow map vertex shader
void main(){
    // Transform the vertex position to light space for shadow mapping and set the final position of the vertex in clip space
    gl_Position=lightSpaceMatrix*model*vec4(aPos,1.0);
}
)";

// Fragment shader source code for rendering the shadow map
const char* shadowFragmentShaderSource=R"(
// Shadow Map Fragment Shader
#version 330 core
// Empty fragment shader for shadow mapping, as only depth information is needed
void main(){}
)";

// Compile a shader of the given type from the provided source code, check for compilation errors, and return the shader ID.
GLuint compileShader(GLenum type,const char* source){
    // Create a new shader object of the specified type (vertex or fragment)
    GLuint shader=glCreateShader(type);
    // Set the source code for the shader and compile it
    glShaderSource(shader,1,&source,nullptr);
    glCompileShader(shader);

    // Check for compilation errors and print any error messages to the standard error output
    int success;
    glGetShaderiv(shader,GL_COMPILE_STATUS,&success);
    if(!success){
        char info[1024];
        glGetShaderInfoLog(shader,1024,nullptr,info);
        std::cerr<<info<<std::endl;
    }

    return shader;
}

// Create a shader program by compiling the vertex and fragment shaders, linking them together, and returning the program ID.
GLuint createProgram(const char* vs,const char* fs){
    // Compile the vertex and fragment shaders from the provided source code
    GLuint vertex=compileShader(GL_VERTEX_SHADER,vs);
    GLuint fragment=compileShader(GL_FRAGMENT_SHADER,fs);

    // Create a new shader program, attach the compiled shaders, and link the program
    GLuint program=glCreateProgram();
    glAttachShader(program,vertex);
    glAttachShader(program,fragment);
    glLinkProgram(program);

    // Check for linking errors and print any error messages to the standard error output
    int success;
    glGetProgramiv(program,GL_LINK_STATUS,&success);
    if(!success){
        char info[1024];
        glGetProgramInfoLog(program,1024,nullptr,info);
        std::cerr<<info<<std::endl;
    }
    // Delete the compiled shader objects after linking them into the program, as they are no longer needed
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    return program;
}

// Load a texture from the specified file path, generate an OpenGL texture object, and return the texture ID.
GLuint loadTexture(const char* path){
    // Load the image data from the specified file path using stb_image library
    int width,height,channels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data=stbi_load(path,&width,&height,&channels,4);
    if(!data){
        std::cerr<<"Failed to load texture: "<<path<<" ("<<stbi_failure_reason()<<")"<<std::endl;
        return 0;
    }

    // Generate a new OpenGL texture object and bind it to the GL_TEXTURE_2D target
    GLuint texture;
    glGenTextures(1,&texture);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_MIRRORED_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    // Free the image data after uploading it to the GPU
    stbi_image_free(data);
    return texture;
}

// Draw the shadow of a mesh using the specified model matrix, light space matrix, and shader program.
void drawShadow(Mesh& mesh,Mat4 model,Mat4 lightSpaceMatrix,GLuint shader){
    // Use the specified shader program for rendering the shadow
    glUseProgram(shader);

    // Set the uniform variables for the model matrix and light space matrix in the shader program
    glUniformMatrix4fv(glGetUniformLocation(shader,"model"),1,GL_FALSE,model.m);
    glUniformMatrix4fv(glGetUniformLocation(shader,"lightSpaceMatrix"),1,GL_FALSE,lightSpaceMatrix.m);

    // Bind the vertex array object (VAO) of the mesh and draw the mesh using GL_TRIANGLES mode
    glBindVertexArray(mesh.VAO);
    glDrawArrays(GL_TRIANGLES,0,mesh.count);
}

// Draw a mesh object
void drawObject(Mesh& mesh,Mat4 model,Mat4 view,Mat4 projection,Mat4 lightSpaceMatrix,GLuint shader,float r,float g,float b,Vec3 lightPos,Vec3 cameraPos,GLuint depthMap,bool isSun=false,bool useBaseTexture=false,GLuint baseTexture=0,float textureBlend=1.0f,bool isGold=false){
    // Use the specified shader program for rendering the object
    glUseProgram(shader);

    // Get the uniform locations for the model, view, projection, light space matrix, object color, light position, camera position, shadow map, sun flag, base texture, texture usage flag, texture blend factor, and gold material flag
    GLint modelLoc=glGetUniformLocation(shader,"model");
    GLint viewLoc=glGetUniformLocation(shader,"view");
    GLint projectionLoc=glGetUniformLocation(shader,"projection");
    GLint lightSpaceMatrixLoc=glGetUniformLocation(shader,"lightSpaceMatrix");
    GLint objectColorLoc=glGetUniformLocation(shader,"objectColor");
    GLint lightPosLoc=glGetUniformLocation(shader,"lightPos");
    GLint viewPosLoc=glGetUniformLocation(shader,"viewPos");
    GLint shadowMapLoc=glGetUniformLocation(shader,"shadowMap");
    GLint isSunLoc=glGetUniformLocation(shader,"isSun");
    GLint baseTextureLoc=glGetUniformLocation(shader,"baseTexture");
    GLint useBaseTextureLoc=glGetUniformLocation(shader,"useBaseTexture");
    GLint textureBlendLoc=glGetUniformLocation(shader,"textureBlend");
    GLint isGoldLoc=glGetUniformLocation(shader,"isGold");

    // Set the uniform values for all the required parameters in the shader program
    glUniformMatrix4fv(modelLoc,1,GL_FALSE,model.m);
    glUniformMatrix4fv(viewLoc,1,GL_FALSE,view.m);
    glUniformMatrix4fv(projectionLoc,1,GL_FALSE,projection.m);
    glUniformMatrix4fv(lightSpaceMatrixLoc,1,GL_FALSE,lightSpaceMatrix.m);

    glUniform3f(objectColorLoc,r,g,b);
    glUniform3f(lightPosLoc,lightPos.x,lightPos.y,lightPos.z);
    glUniform3f(viewPosLoc,cameraPos.x,cameraPos.y,cameraPos.z);
    glUniform1i(shadowMapLoc,0);
    glUniform1i(isSunLoc,isSun);
    glUniform1i(baseTextureLoc,1);
    glUniform1i(useBaseTextureLoc,useBaseTexture);
    glUniform1f(textureBlendLoc,textureBlend);
    glUniform1i(isGoldLoc,isGold);

    // Activate the texture units and bind the shadow map and base texture to the appropriate texture units
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,depthMap);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D,baseTexture);

    // Bind the vertex array object (VAO) of the mesh and draw the mesh using GL_TRIANGLES mode
    glBindVertexArray(mesh.VAO);
    glDrawArrays(GL_TRIANGLES,0,mesh.count);
}

// Global variables for camera position, orientation, mouse state, sun speed, and sun angle
Vec3 cameraPosition={0.0f,5.0f,25.0f};
float cameraYaw=-90.0f;
float cameraPitch=-12.0f;
bool mouseDown=false;
double lastMouseX=0,lastMouseY=0;
float sunSpeed=0.35f;
float sunAngle=0.0f;
bool sunSpeedUIDragging=false;

// Calculate the camera's front vector based on the current yaw (rotation around vertical) and pitch (tilt around lateral) angles, and return the normalized front vector.
Vec3 getCameraFront(){
    float yaw=cameraYaw*M_PI/180.0f;
    float pitch=cameraPitch*M_PI/180.0f;
    return normalize({cos(yaw)*cos(pitch),sin(pitch),sin(yaw)*cos(pitch)});
}

// Check if a point (px, py) is inside a rectangle defined by its top-left corner (rx, ry) and dimensions (rw, rh). Return true if the point is inside the rectangle, false otherwise.
bool pointInRect(float px,float py,float rx,float ry,float rw,float rh){
    return px>=rx&&px<=rx+rw&&py>=ry&&py<=ry+rh;
}

// Update the sun speed based on the mouse position when dragging the sun speed UI slider. The function calculates the new sun speed based on the mouse's horizontal position relative to the slider's track.
void updateSunSpeedFromMouse(GLFWwindow* window,double mouseX,double mouseY){
    // Get the current window size to calculate the position and dimensions of the sun speed UI slider
    int width,height;
    glfwGetWindowSize(window,&width,&height);

    // Define the position and dimensions of the sun speed UI panel and track based on the window size
    float panelX=width*0.80f;
    float panelY=height*0.06f;
    float panelW=width*0.12f;
    float panelH=height*0.12f;
    float trackX=panelX+panelW*0.12f;
    float trackY=panelY+panelH*0.52f;
    float trackW=panelW*0.76f;

    // Calculate the local mouse position relative to the track and clamp it within the track's bounds
    float localX=(float)mouseX-trackX;
    if(localX<0.0f)localX=0.0f;
    if(localX>trackW)localX=trackW;

    // Calculate the normalized position of the mouse along the track and update the sun speed based on this position, clamping it between the minimum and maximum sun speed values
    float t=std::clamp(localX/trackW,0.0f,1.0f);
    sunSpeed=0.05f+t*(2.0f-0.05f);
}

// Create a simple shader program for rendering the UI elements (sun speed slider) with a vertex and fragment shader. The vertex shader transforms the 2D positions of the UI elements, while the fragment shader sets the color of the UI elements based on a uniform color value.
GLuint createUIShader(){
    const char* vertexShader=R"(
#version 330 core
layout(location=0) in vec2 aPos;
void main(){
    gl_Position=vec4(aPos,0.0,1.0);
}
)";

    const char* fragmentShader=R"(
#version 330 core
out vec4 FragColor;
uniform vec3 uColor;
void main(){
    FragColor=vec4(uColor,1.0);
}
)";

    // Compile the vertex and fragment shaders, create a shader program, attach the shaders, link the program, and delete the shaders after linking. Return the shader program ID.
    GLuint vs=compileShader(GL_VERTEX_SHADER,vertexShader);
    GLuint fs=compileShader(GL_FRAGMENT_SHADER,fragmentShader);
    GLuint program=glCreateProgram();
    glAttachShader(program,vs);
    glAttachShader(program,fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return program;
}

// Draw the sun speed UI slider, including the panel, track, and knob, using the shader program, VAO, and VBO. The function calculates the positions of the UI elements based on the current sun speed and renders them with appropriate colors.
void drawSunSpeedUI(GLuint uiShader,GLuint uiVAO,GLuint uiVBO){
    // Disable depth testing and enable blending for rendering the UI elements with transparency
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    // Define the position and dimensions of the sun speed UI panel and track in normalized device coordinates (NDC)
    float panelX=0.80f;
    float panelY=0.06f;
    float panelW=0.12f;
    float panelH=0.12f;
    float trackX=panelX+0.02f;
    float trackY=panelY+0.04f;
    float trackW=panelW-0.04f;
    float trackH=0.025f;

    // Calculate the position of the slider knob based on the current sun speed, mapping it to the track's width
    float sliderPos=trackX + (sunSpeed-0.05f)/(2.0f-0.05f)*trackW;
    float knobW=0.018f;
    float knobH=0.045f;

    // Lambda function to add a quad (rectangle) to the vertex buffer, converting the coordinates from normalized device coordinates (NDC) to screen space
    auto addQuad=[&](std::vector<float>& verts,float x0,float y0,float x1,float y1){
        float x0Ndc=x0*2.0f-1.0f;
        float y0Ndc=y0*2.0f-1.0f;
        float x1Ndc=x1*2.0f-1.0f;
        float y1Ndc=y1*2.0f-1.0f;

        // Add two triangles to form the quad and push the vertex positions into the vertex buffer
        verts.push_back(x0Ndc);verts.push_back(y0Ndc);
        verts.push_back(x1Ndc);verts.push_back(y0Ndc);
        verts.push_back(x1Ndc);verts.push_back(y1Ndc);
        verts.push_back(x0Ndc);verts.push_back(y0Ndc);
        verts.push_back(x1Ndc);verts.push_back(y1Ndc);
        verts.push_back(x0Ndc);verts.push_back(y1Ndc);
    };

    // Create a vertex buffer for the UI elements and add the panel, track, and knob quads to it
    std::vector<float> vertices;
    addQuad(vertices,panelX,panelY,panelX+panelW,panelY+panelH);
    addQuad(vertices,trackX,trackY,trackX+trackW,trackY+trackH);
    addQuad(vertices,sliderPos-knobW*0.5f,trackY-knobH*0.25f,sliderPos+knobW*0.5f,trackY+trackH+knobH*0.25f);

    // Use the UI shader program, bind the VAO and VBO, and upload the vertex data to the GPU
    glUseProgram(uiShader);
    glBindVertexArray(uiVAO);
    glBindBuffer(GL_ARRAY_BUFFER,uiVBO);
    glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(float),vertices.data(),GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,(void*)0);

    // Define the colors for the panel, track, and knob
    const float panelColor[3]={0.10f,0.12f,0.15f};
    const float trackColor[3]={0.25f,0.25f,0.27f};
    const float knobColor[3]={0.95f,0.72f,0.18f};

    // Set the uniform color for each UI element and draw the corresponding quads using GL_TRIANGLES mode
    glUniform3fv(glGetUniformLocation(uiShader,"uColor"),1,panelColor);
    glDrawArrays(GL_TRIANGLES,0,6);
    glUniform3fv(glGetUniformLocation(uiShader,"uColor"),1,trackColor);
    glDrawArrays(GL_TRIANGLES,6,6);
    glUniform3fv(glGetUniformLocation(uiShader,"uColor"),1,knobColor);
    glDrawArrays(GL_TRIANGLES,12,6);

    // Disable blending and re-enable depth testing after rendering the UI elements
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

// Handle mouse button events
void mouseButtonCallback(GLFWwindow* window,int button,int action,int mods){
    // Check if the left mouse button is pressed or released
    if(button==GLFW_MOUSE_BUTTON_LEFT){
        // If the left mouse button is pressed, check if the mouse is over the sun speed UI slider and start dragging if it is. Update the sun speed based on the mouse position while dragging. If the button is released, stop dragging.  
        if(action==GLFW_PRESS){
            // Get the current mouse position and window size
            double xpos,ypos;
            glfwGetCursorPos(window,&xpos,&ypos);
            int width,height;
            glfwGetWindowSize(window,&width,&height);

            // Define the position and dimensions of the sun speed UI panel in screen space
            float panelX=width*0.80f;
            float panelY=height*0.06f;
            float panelW=width*0.12f;
            float panelH=height*0.12f;
            float mouseY=height-ypos;

            // Check if the mouse is within the bounds of the sun speed UI panel and start dragging if it is. Update the sun speed based on the mouse position while dragging.
            if(pointInRect((float)xpos,mouseY,panelX,panelY,panelW,panelH)){
                sunSpeedUIDragging=true;
                updateSunSpeedFromMouse(window,xpos,ypos);
                return;
            }
        } else {
            sunSpeedUIDragging=false;
        }

        // Update the mouseDown state and store the last mouse position when the left mouse button is pressed
        mouseDown=action==GLFW_PRESS;
        if(mouseDown)glfwGetCursorPos(window,&lastMouseX,&lastMouseY);
    }
}

// Handle mouse movement events
void cursorCallback(GLFWwindow* window,double xpos,double ypos){
    // If the sun speed UI slider is being dragged, update the sun speed based on the mouse position and return early
    if(sunSpeedUIDragging){
        updateSunSpeedFromMouse(window,xpos,ypos);
        return;
    }

    // If the left mouse button is not pressed, return early without updating the camera orientation
    if(!mouseDown)return;

    // Calculate the change in mouse position since the last frame and update the last mouse position
    float dx=(float)(xpos-lastMouseX);
    float dy=(float)(ypos-lastMouseY);

    // Update the camera yaw and pitch based on the mouse movement, applying sensitivity scaling. Clamp the pitch to prevent flipping the camera upside down.
    lastMouseX=xpos;
    lastMouseY=ypos;

    cameraYaw+=dx*0.15f;
    cameraPitch-=dy*0.15f;
    cameraPitch=std::clamp(cameraPitch,-89.0f,89.0f);
}

// Handle mouse scroll events to zoom the camera in and out by moving the camera position along the camera's front vector based on the scroll offset.
void scrollCallback(GLFWwindow* window,double xoffset,double yoffset){
    Vec3 front=getCameraFront();
    cameraPosition.x+=front.x*(float)yoffset;
    cameraPosition.y+=front.y*(float)yoffset;
    cameraPosition.z+=front.z*(float)yoffset;
}

// Process keyboard input for camera movement, sun speed adjustment, and resetting camera positions based on key presses.
void processInput(GLFWwindow* window,float deltaTime){
    // Calculate the movement speed based on the delta time to ensure consistent movement regardless of frame rate
    float speed=5.0f*deltaTime;
    Vec3 front=getCameraFront();
    Vec3 right=normalize(cross(front,{0,1,0}));

    // Handle camera movement based on WASD keys for forward, backward, left, and right movement, and  Q and E keys for vertical movement. Update the camera position accordingly.
    if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS){
        cameraPosition.x+=front.x*speed;
        cameraPosition.y+=front.y*speed;
        cameraPosition.z+=front.z*speed;
    }

    if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS){
        cameraPosition.x-=front.x*speed;
        cameraPosition.y-=front.y*speed;
        cameraPosition.z-=front.z*speed;
    }

    if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS){
        cameraPosition.x-=right.x*speed;
        cameraPosition.y-=right.y*speed;
        cameraPosition.z-=right.z*speed;
    }

    if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS){
        cameraPosition.x+=right.x*speed;
        cameraPosition.y+=right.y*speed;
        cameraPosition.z+=right.z*speed;
    }

    if(glfwGetKey(window,GLFW_KEY_Q)==GLFW_PRESS)cameraPosition.y+=speed;
    if(glfwGetKey(window,GLFW_KEY_E)==GLFW_PRESS)cameraPosition.y-=speed;

    // Handle camera position resets based on number keys 1, 2, and 3, setting the camera to predefined positions and orientations for different views of the scene.
    if(glfwGetKey(window,GLFW_KEY_1)==GLFW_PRESS){
        cameraPosition={0.0f,12.0f,0.1f};
        cameraYaw=0.0f;
        cameraPitch=-89.0f;
    }

    if(glfwGetKey(window,GLFW_KEY_2)==GLFW_PRESS){
        cameraPosition={7.5f,4.0f,7.5f};
        cameraYaw=-135.0f;
        cameraPitch=-20.0f;
    }

    if(glfwGetKey(window,GLFW_KEY_3)==GLFW_PRESS){
        cameraPosition={4.5f,7.5f,4.5f};
        cameraYaw=-135.0f;
        cameraPitch=-45.0f;
    }

    // Handle sun speed adjustment (to minand max) based on the plus and minus keys, clamping the sun speed between a minimum and maximum value to prevent it from going too fast or too slow.
    if(glfwGetKey(window,GLFW_KEY_KP_ADD)==GLFW_PRESS||glfwGetKey(window,GLFW_KEY_EQUAL)==GLFW_PRESS)sunSpeed=std::clamp(sunSpeed+0.05f,0.05f,2.0f);
    if(glfwGetKey(window,GLFW_KEY_KP_SUBTRACT)==GLFW_PRESS||glfwGetKey(window,GLFW_KEY_MINUS)==GLFW_PRESS)sunSpeed=std::clamp(sunSpeed-0.05f,0.05f,2.0f);

    // Handle window close request when the Escape key is pressed
    if(glfwGetKey(window,GLFW_KEY_ESCAPE)==GLFW_PRESS)
        glfwSetWindowShouldClose(window,true);
}

// Main function to initialize GLFW, create a window, set up OpenGL context, load shaders and textures, and run the main rendering loop.
int main(){
    // Initialize GLFW and check for successful initialization. If it fails, return -1 to indicate an error.
    if(!glfwInit())return -1;

    // Set the GLFW window hints to specify the OpenGL version and profile to use for the context. In this case, OpenGL 3.3 with the core profile
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);

    // Create GLFW window with given width, height, and title. If the window creation fails, terminate GLFW and return -1 to indicate error
    GLFWwindow* window=glfwCreateWindow(1000,700,"OpenGL Sundial",nullptr,nullptr);
    if(!window){
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if(!gladLoadGL()){
        std::cerr<<"Failed to initialize GLAD"<<std::endl;
        return -1;
    }

    // Set the mouse button, cursor position, and scroll callbacks for handling user input events
    glfwSetMouseButtonCallback(window,mouseButtonCallback);
    glfwSetCursorPosCallback(window,cursorCallback);
    glfwSetScrollCallback(window,scrollCallback);

    // Enable depth testing to ensure proper rendering of 3D objects based on their depth values, allowing for correct occlusion and visibility of objects in the scene.
    glEnable(GL_DEPTH_TEST);

    // Create shader programs for rendering the main scene, shadow mapping, and UI elements using the provided vertex and fragment shader source code. Store the program IDs for later use in rendering.
    GLuint shader=createProgram(vertexShaderSource,fragmentShaderSource);
    GLuint shadowShader=createProgram(shadowVertexShaderSource,shadowFragmentShaderSource);
    GLuint uiShader=createUIShader();
    GLuint uiVAO,uiVBO;
    // Generate vertex array object (VAO) and vertex buffer object (VBO) for the UI elements, bind them, and set up the vertex attribute pointers for rendering the UI quads.
    glGenVertexArrays(1,&uiVAO);
    glGenBuffers(1,&uiVBO);
    glBindVertexArray(uiVAO);
    glBindBuffer(GL_ARRAY_BUFFER,uiVBO);
    glBufferData(GL_ARRAY_BUFFER,12*sizeof(float),nullptr,GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,2*sizeof(float),(void*)0);
    glBindVertexArray(0);

    // Create meshes for the floor, sundial base, hour marks, gnomon, and sun using the provided mesh creation functions. Store the mesh data for later rendering.
    Mesh floorMesh=createFloor();
    Mesh baseMesh=createTexturedCylinder(2.35f,0.7f,64);
    Mesh hourMesh=createHourMarks();
    Mesh gnomonMesh=createGnomon();
    Mesh sunMesh=createSphere(0.45f,24,32);
    // Load textures for the stone, black marble, and gold materials from the specified file paths. If the texture loading fails, attempt to load from an alternative path. Store the texture IDs for later use in rendering.
    GLuint stoneTexture=loadTexture("../src/textures/stone.png");
    if(stoneTexture==0)stoneTexture=loadTexture("src/textures/stone.png");
    GLuint blackMarbleTexture=loadTexture("../src/textures/black_marble.jpg");
    if(blackMarbleTexture==0)blackMarbleTexture=loadTexture("src/textures/black_marble.jpg");
    GLuint goldTexture=loadTexture("../src/textures/gold_texture.png");
    if(goldTexture==0)goldTexture=loadTexture("src/textures/gold_texture.png");

    // Create a framebuffer object (FBO) for rendering the depth map used in shadow mapping. Generate a texture to store the depth information and configure its parameters for filtering and wrapping. Attach the depth texture to the FBO and set the draw and read buffers to none, as only depth information is needed.
    GLuint depthMapFBO;
    glGenFramebuffers(1,&depthMapFBO);

    GLuint depthMap;
    glGenTextures(1,&depthMap);
    glBindTexture(GL_TEXTURE_2D,depthMap);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT,2048,2048,0,GL_DEPTH_COMPONENT,GL_FLOAT,nullptr);
    // Set texture parameters for the depth map texture, including filtering and wrapping modes. Use nearest filtering for both minification and magnification, and clamp the texture coordinates to the border color to avoid artifacts at the edges of the shadow map.
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_BORDER);

    // Set the border color for the depth map texture to white (1.0, 1.0, 1.0, 1.0) to ensure that fragments outside the shadow map are considered fully lit (not in shadow).
    float borderColor[]={1.0f,1.0f,1.0f,1.0f};
    glTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,borderColor);

    // Bind the framebuffer object (FBO) and attach the depth map texture to it as the depth attachment. 
    glBindFramebuffer(GL_FRAMEBUFFER,depthMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depthMap,0);
    // Set the draw and read buffers to none, as only depth information is needed for shadow mapping.
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    // Unbind the FBO to return to the default framebuffer for rendering the main scene.
    glBindFramebuffer(GL_FRAMEBUFFER,0);

    // Set the initial time for calculating delta time between frames, which will be used for smooth camera movement and sun animation.
    float lastFrame=0.0f;

    // Main rendering loop that continues until the window is closed. The loop handles input processing, updates the sun position, performs shadow mapping, and renders the scene with shadows and lighting.
    while(!glfwWindowShouldClose(window)){
        // Calculate the current time and delta time since the last frame to ensure smooth animations and consistent movement speed regardless of frame rate
        float currentFrame=(float)glfwGetTime();
        float deltaTime=currentFrame-lastFrame;
        lastFrame=currentFrame;

        // Process user input for camera movement, sun speed adjustment based on the current window and delta time
        processInput(window,deltaTime);

        // The visible Sun and the  light source are in the same position.
        sunAngle+=deltaTime*sunSpeed;
        const float sunRadius=9.0f,sunHeight=8.5f;

        // Update the sun angle based on the delta time and sun speed to animate the Sun's movement across the sky
        Vec3 sunPosition={
            sunRadius*cos(sunAngle),
            sunHeight,
            sunRadius*sin(sunAngle)
        };

        // Shadow camera is positioned at the Sun position.
        // Calculate the light view matrix using the lookAt function, with the sun position as the eye position, a target point slightly above the origin, and an up vector pointing upwards. This defines the view from the light's perspective for shadow mapping.
        Mat4 lightView=lookAt(sunPosition,{0,0.25f,0},{0,1,0});
        Mat4 lightProjection=orthographic(-10.0f,10.0f,-10.0f,10.0f,0.1f,30.0f);
        Mat4 lightSpaceMatrix=multiply(lightProjection,lightView);

        // Shadow pass
        // Render the scene from the light's perspective to create the depth map for shadow mapping. Set the viewport to match the depth map resolution, bind the depth map framebuffer, and clear the depth buffer before rendering the shadow casters.
        glViewport(0,0,2048,2048);
        glBindFramebuffer(GL_FRAMEBUFFER,depthMapFBO);
        glClear(GL_DEPTH_BUFFER_BIT);

        // Render the shadow casters (base, hour marks, and gnomon) to the depth map using the drawShadow function, which sets up the model and light space matrices for each mesh and renders them to the depth buffer.
        // Floor is a shadow receiver but not caster.
        drawShadow(baseMesh,identity(),lightSpaceMatrix,shadowShader);
        drawShadow(hourMesh,identity(),lightSpaceMatrix,shadowShader);
        drawShadow(gnomonMesh,identity(),lightSpaceMatrix,shadowShader);

        // Unbind the depth map framebuffer to return to the default framebuffer for rendering the main scene
        glBindFramebuffer(GL_FRAMEBUFFER,0);

        // Render pass
        // Get the current framebuffer size to set the viewport for rendering the main scene.
        int width,height;
        glfwGetFramebufferSize(window,&width,&height);

        glViewport(0,0,width,height);
        // Clear the color and depth buffers to prepare for rendering the main scene. Set the clear color to a light blue sky color.
        glClearColor(0.35f,0.65f,0.90f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

        // Calculate the camera's front vector based on the current yaw and pitch angles, and determine the camera target position by adding the front vector to the camera position. This defines the direction the camera is looking at.
        Vec3 front=getCameraFront();
        Vec3 cameraTarget={
            cameraPosition.x+front.x,
            cameraPosition.y+front.y,
            cameraPosition.z+front.z
        };

        // Calculate the view and projection matrices for the camera using the lookAt function for the view matrix and the perspective function for the projection matrix. 
        // The projection matrix uses a 45-degree field of view, aspect ratio based on the window size, and near/far clipping planes.
        Mat4 view=lookAt(cameraPosition,cameraTarget,{0,1,0});
        Mat4 projection=perspective(45.0f*M_PI/180.0f,(float)width/height,0.1f,100.0f);

        // Every object receives sunPosition as lightPos.
        // There is no separate/opposite light source.
        drawObject(floorMesh,identity(),view,projection,lightSpaceMatrix,shader,0.45f,0.45f,0.45f,sunPosition,cameraPosition,depthMap,false,blackMarbleTexture!=0,blackMarbleTexture,0.85f);
        drawObject(baseMesh,identity(),view,projection,lightSpaceMatrix,shader,0.45f,0.32f,0.15f,sunPosition,cameraPosition,depthMap,false,stoneTexture!=0,stoneTexture);
        drawObject(hourMesh,identity(),view,projection,lightSpaceMatrix,shader,0.55f,0.25f,0.03f,sunPosition,cameraPosition,depthMap,false,goldTexture!=0,goldTexture,0.70f,true);
        drawObject(gnomonMesh,identity(),view,projection,lightSpaceMatrix,shader,0.15f,0.15f,0.15f,sunPosition,cameraPosition,depthMap,false,blackMarbleTexture!=0,blackMarbleTexture,0.85f);

        // The Sun is emissive, so it does not get lit by itself.
        drawObject(sunMesh,translation(sunPosition.x,sunPosition.y,sunPosition.z),view,projection,lightSpaceMatrix,shader,1.0f,0.70f,0.10f,sunPosition,cameraPosition,depthMap,true);
        // Draw the sun speed UI slider on top of the scene, using the UI shader program, VAO, and VBO to render the panel, track, and knob based on the current sun speed value.
        drawSunSpeedUI(uiShader,uiVAO,uiVBO);

        // Swap the front and back buffers to display the rendered frame on the screen, and poll for any pending events (such as input or window events) to process them in the next iteration of the loop.
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}