#ifndef SHADERCLASS_H
#define SHADERCLASS_H
#include<glad/glad.h>
#include<string>
#include<fstream>
#include<sstream>
#include<iostream>
#include<cerrno>

static void printShaderLog(GLuint shader, const char* name);
static void printProgramLog(GLuint program);
std::string readShaderFile(const std::string& filePath);

class Shader
{
public:

    GLuint ID;
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    void Activate();
    void Delete();

};

#endif // SHADERCLASS_H
