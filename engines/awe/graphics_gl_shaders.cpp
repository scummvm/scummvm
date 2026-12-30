/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "awe/graphics_gl.h"

#ifdef USE_OPENGL_SHADERS

#include "graphics/opengl/shader.h"

namespace Awe {

static const char *const VERTEX_SHADER =
	"in vec2 position;\n"
	"in vec2 texcoord;\n"
	"out vec2 var_texcoord;\n"
	"void main() {\n"
	"	var_texcoord = texcoord;\n"
	"	gl_Position = vec4(position, 0.0, 1.0);\n"
	"}\n";

static const char *const FRAGMENT_SHADER =
	"in vec2 var_texcoord;\n"
	"OUTPUT\n"
	"uniform sampler2D tex;\n"
	"uniform vec4 color;\n"
	"void main() {\n"
	"	outColor = texture(tex, var_texcoord) * color;\n"
	"}\n";

class GraphicsGLShaders : public GraphicsGL {
protected:
	void initRenderer() override;
	void finiRenderer() override;
	void drawStrip(const GLVertex *vertices, int count, const float rgba[4], GLuint texture) override;

private:
	OpenGL::Shader *_shader = nullptr;
	GLuint _vbo = 0;
	GLTexture _whiteTex; // used for solid colors
};

void GraphicsGLShaders::initRenderer() {
	static const char *const attributes[] = { "position", "texcoord", nullptr };
	_shader = OpenGL::Shader::fromStrings("awe", VERTEX_SHADER, FRAGMENT_SHADER, attributes, 120);

	_vbo = OpenGL::Shader::createBuffer(GL_ARRAY_BUFFER, sizeof(GLVertex) * QuadStrip::MAX_VERTICES, nullptr, GL_STREAM_DRAW);
	_shader->enableVertexAttribute("position", _vbo, 2, GL_FLOAT, GL_FALSE, sizeof(GLVertex), 0);
	_shader->enableVertexAttribute("texcoord", _vbo, 2, GL_FLOAT, GL_FALSE, sizeof(GLVertex), 2 * sizeof(float));

	static const uint8 white[4] = { 255, 255, 255, 255 };
	_whiteTex.upload(white, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE);
}

void GraphicsGLShaders::finiRenderer() {
	_whiteTex.clear();
	OpenGL::Shader::freeBuffer(_vbo);
	_vbo = 0;
	delete _shader;
	_shader = nullptr;
}

void GraphicsGLShaders::drawStrip(const GLVertex *vertices, int count, const float rgba[4], GLuint texture) {
	glBindBuffer(GL_ARRAY_BUFFER, _vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(GLVertex) * count, vertices, GL_STREAM_DRAW);

	// Force a reload, as the backend uses its own shaders between frames
	_shader->use(true);
	_shader->setUniform("tex", 0);
	_shader->setUniform("color", Math::Vector4d(rgba[0], rgba[1], rgba[2], rgba[3]));

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture ? texture : _whiteTex._id);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, count);

	glBindTexture(GL_TEXTURE_2D, 0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	_shader->unbind();
}

GraphicsGL *GraphicsGLShaders_create() {
	return new GraphicsGLShaders();
}

} // namespace Awe

#endif
