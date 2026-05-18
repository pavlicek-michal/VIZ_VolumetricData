#if defined(__APPLE__)
#include <OpenGL/gl3.h>
#else
#include <GL/glew.h>
#endif

#include "common.hpp"
#include "shader.hpp"

#include <vector>

GLuint compileSingleShader(GLenum type, const std::string &source)
{
	GLuint id = glCreateShader(type);
	const char *src = source.c_str();
	glShaderSource(id, 1, &src, nullptr);
	glCompileShader(id);

	int result;
	glGetShaderiv(id, GL_COMPILE_STATUS, &result);
	if (result == GL_FALSE)
	{
		int length;
		glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length);
		std::vector<char> message(length);
		glGetShaderInfoLog(id, length, &length, &message[0]);

		print(LogStatus::ERROR, LogSystem::SHADER, "Shader compilation failed",
			  std::string(message.begin(), message.end()));

		glDeleteShader(id);
		return 0;
	}

	return id;
}

GLuint createShaderProgram(const std::string &vertexShaderSource,
						   const std::string &fragmentShaderSource)
{
	GLuint program = glCreateProgram();

	GLuint vs = compileSingleShader(GL_VERTEX_SHADER, vertexShaderSource);
	GLuint fs = compileSingleShader(GL_FRAGMENT_SHADER, fragmentShaderSource);

	glAttachShader(program, vs);
	glAttachShader(program, fs);
	glLinkProgram(program);
	glValidateProgram(program);

	glDeleteShader(vs);
	glDeleteShader(fs);

	return program;
}

ShaderPrograms createShaderPrograms()
{
	std::string vertSourceStr = loadShaderSource("shaders/shader.vert");
	std::string fragSourceStr = loadShaderSource("shaders/shader.frag");

	std::string dvrCode = "#version 410 core\n#define MODE_DVR\n" + fragSourceStr;
	std::string brucknerCode = "#version 410 core\n#define MODE_BRUCKNER\n" + fragSourceStr;
	std::string pintoCode = "#version 410 core\n#define MODE_PINTO\n" + fragSourceStr;

	ShaderPrograms programs;
	programs.dvr = createShaderProgram(vertSourceStr, dvrCode);
	programs.bruckner = createShaderProgram(vertSourceStr, brucknerCode);
	programs.pinto = createShaderProgram(vertSourceStr, pintoCode);

	std::string compVert = loadShaderSource("shaders/composite.vert");
	std::string compFrag = loadShaderSource("shaders/composite.frag");
	programs.composite = createShaderProgram(compVert, compFrag);

	std::string clearviewFrag = loadShaderSource("shaders/clearview.frag");
	programs.clearView = createShaderProgram(vertSourceStr, clearviewFrag);

	return programs;
}
