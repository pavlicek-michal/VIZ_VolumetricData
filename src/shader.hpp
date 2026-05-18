#ifndef SHADER_HPP
#define SHADER_HPP

#include <GL/gl.h>
#include <string>

GLuint compileSingleShader(GLenum type, const std::string &source);
GLuint createShaderProgram(const std::string &vertexShaderSource,
						   const std::string &fragmentShaderSource);

struct ShaderPrograms
{
	GLuint dvr;
	GLuint bruckner;
	GLuint pinto;
	GLuint composite;
	GLuint clearView;
};

ShaderPrograms createShaderPrograms();

#endif // SHADER_HPP
