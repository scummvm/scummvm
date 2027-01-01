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

#include "common/scummsys.h"

#include "graphics/opengl/system_headers.h"

#if defined(USE_OPENGL_GAME) && !USE_FORCED_GLES && !USE_FORCED_GLES2

#include "graphics/opengl/context.h"
#include "graphics/surface.h"

#include "director/w3d/w3drenderer_opengl.h"

namespace Director {

static const uint kMaxLights = 8;	// All what OpenGL guarantees

// Used by all renderers. It is lost when the graphics mode changes.
static struct {
	GLuint frameBuffer, colors, depths;
	int width, height;
	uint generation;
} g_target;

static void loadMatrix(GLenum mode, const float *columns) {
	glMatrixMode(mode);
	glLoadMatrixf(columns);
}

bool W3DRendererOpenGL::isAvailable() {
	return OpenGLContext.type == OpenGL::kContextGL && OpenGLContext.framebufferObjectSupported && OpenGLContext.NPOTSupported;
}

// The buffer has a name of its own in each context, the 2D graphics have none
static bool hasTarget() {
	return W3DRendererOpenGL::isAvailable() && g_target.frameBuffer && glIsFramebuffer(g_target.frameBuffer);
}

W3DRendererOpenGL::~W3DRendererOpenGL() {
	if (hasTarget() && _generation == g_target.generation)
		deleteTextures();
}

bool W3DRendererOpenGL::start(uint faces, int width, int height) {
	if (!isAvailable())
		return false;
	GLint limit = 0;
	glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &limit);
	if (width > limit || height > limit)
		return false;

	// The 2D graphics expect to find all as they left it
	GLint value = 0;
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &value);
	_oldFrameBuffer = value;
	value = 0;

	if (OpenGLContext.shadersSupported) {
		glGetIntegerv(GL_CURRENT_PROGRAM, &value);
		glUseProgram(0);
	}

	_oldProgram = value;
	glPushAttrib(GL_ALL_ATTRIB_BITS);
	glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS);

	static const GLenum modes[] = { GL_TEXTURE, GL_PROJECTION, GL_MODELVIEW };
	for (auto &mode : modes) {
		glMatrixMode(mode);
		glPushMatrix();
		glLoadIdentity();
	}

	if (!hasTarget()) {
		g_target.generation++;
		g_target.width = g_target.height = 0;
		glGenFramebuffers(1, &g_target.frameBuffer);
		glGenRenderbuffers(1, &g_target.colors);
		glGenRenderbuffers(1, &g_target.depths);
	}

	if (_generation != g_target.generation) {
		forgetTextures();
		_generation = g_target.generation;
	}

	glBindFramebuffer(GL_FRAMEBUFFER, g_target.frameBuffer);

	if (width > g_target.width || height > g_target.height) {
		g_target.width = MAX(width, g_target.width);
		g_target.height = MAX(height, g_target.height);
		glBindRenderbuffer(GL_RENDERBUFFER, g_target.colors);
		glRenderbufferStorage(GL_RENDERBUFFER, GL_RGB8, g_target.width, g_target.height);

		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, g_target.colors);
		glBindRenderbuffer(GL_RENDERBUFFER, g_target.depths);
		glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, g_target.width, g_target.height);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, g_target.depths);
		glBindRenderbuffer(GL_RENDERBUFFER, 0);
	}

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		warning("W3DRendererOpenGL::start(): No buffer of %dx%d pixels", width, height);
		g_target.width = g_target.height = 0;
		restoreState();
		return false;
	}

	if (OpenGLContext.shadersSupported) {
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
		for (uint i = 0; i < 4; i++)	// More are not used in 2D
			glDisableVertexAttribArray(i);
	}

	if (OpenGLContext.multitextureSupported) {
		glActiveTexture(GL_TEXTURE0);
		glClientActiveTexture(GL_TEXTURE0);
	}

	static const GLenum unused[] = { GL_ALPHA_TEST, GL_COLOR_LOGIC_OP, GL_DITHER, GL_POLYGON_OFFSET_FILL, GL_STENCIL_TEST };
	for (auto &it : unused)
		glDisable(it);

	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glPixelStorei(GL_PACK_ROW_LENGTH, 0);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
	glEnable(GL_SCISSOR_TEST);

	return true;
}

void W3DRendererOpenGL::restoreState() {
	static const GLenum modes[] = { GL_TEXTURE, GL_PROJECTION, GL_MODELVIEW };
	for (auto &mode : modes) {
		glMatrixMode(mode);
		glPopMatrix();
	}

	glPopClientAttrib();
	glPopAttrib();
	if (OpenGLContext.shadersSupported)
		glUseProgram(_oldProgram);
	glBindFramebuffer(GL_FRAMEBUFFER, _oldFrameBuffer);
}

Graphics::Surface *W3DRendererOpenGL::finish() {
	Graphics::Surface *result = new Graphics::Surface();
	result->create(_width, _height, Graphics::PixelFormat::createFormatRGBA32());
	glReadPixels(0, 0, _width, _height, GL_RGBA, GL_UNSIGNED_BYTE, result->getPixels());
	result->flipVertical(Common::Rect(_width, _height));
	restoreState();
	return result;
}

void W3DRendererOpenGL::fill(const Common::Rect &rect, const Math::Vector3d &color) {
	glScissor(rect.left, _height - rect.bottom, rect.width(), rect.height());
	glClearColor(color.x(), color.y(), color.z(), 1);
	glClear(GL_COLOR_BUFFER_BIT);
}

void W3DRendererOpenGL::drawPicture(const Graphics::Surface &picture) {
	const float scale[2] = { _overlayScale[0], _overlayScale[1] };
	_overlayScale[0] = _overlayScale[1] = 1;
	drawOverlay(W3DOverlay(), picture, false, Common::Rect(_width, _height));
	_overlayScale[0] = scale[0];
	_overlayScale[1] = scale[1];
}

uint W3DRendererOpenGL::createTexture(const byte *pixels, int width, int height, bool isSmooth) {
	GLuint id;
	glGenTextures(1, &id);
	glBindTexture(GL_TEXTURE_2D, id);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, isSmooth ? GL_LINEAR : GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, isSmooth ? GL_LINEAR : GL_NEAREST);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
	return id;
}

void W3DRendererOpenGL::deleteTexture(uint id) {
	GLuint texture = id;
	glDeleteTextures(1, &texture);
}

void W3DRendererOpenGL::startCamera(const W3DNode &camera, const Common::Rect &visible, const Math::Matrix4 &view) {
	glViewport(camera.rect.left, _height - camera.rect.bottom, camera.rect.width(), camera.rect.height());

	// Nothing may be drawn outside of the screen
	glScissor(visible.left, _height - visible.bottom, visible.width(), visible.height());
	glDepthMask(GL_TRUE);
	glClear(GL_DEPTH_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);

	glDepthFunc(GL_LEQUAL);
	glEnable(GL_NORMALIZE);
	glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);
	glFrontFace(GL_CCW);
	glEnableClientState(GL_VERTEX_ARRAY);

	// For the positions of the lights
	float columns[16];
	getColumns(view, columns);
	loadMatrix(GL_MODELVIEW, columns);

	if (!camera.fogEnabled) {
		glDisable(GL_FOG);
		return;
	}

	static const GLint modes[] = { GL_LINEAR, GL_EXP, GL_EXP2 };
	glHint(GL_FOG_HINT, GL_FASTEST);	// The depth counts, not the distance
	glFogi(GL_FOG_MODE, modes[camera.fogMode]);
	glFogf(GL_FOG_START, camera.fogNear);
	glFogf(GL_FOG_END, camera.fogFar);
	glFogf(GL_FOG_DENSITY, getFogDensity(camera));
	glEnable(GL_FOG);
}

void W3DRendererOpenGL::setLights(const Common::Array<Light> &lights, const Math::Vector3d &ambient) {
	for (uint i = 0; i < kMaxLights; i++) {
		const GLenum id = GL_LIGHT0 + i;
		if (i >= lights.size()) {
			glDisable(id);
			continue;
		}

		const Light &light = lights[i];
		const GLfloat black[] = { 0, 0, 0, 1 };
		const GLfloat color[] = { light.color.x(), light.color.y(), light.color.z(), 1 };
		const GLfloat direction[] = { light.direction.x(), light.direction.y(), light.direction.z(), 0 };

		glEnable(id);
		glLightfv(id, GL_AMBIENT, black);
		glLightfv(id, GL_DIFFUSE, color);
		glLightfv(id, GL_SPECULAR, light.hasSpecular ? color : black);
		glLightfv(id, GL_POSITION, light.position.getData());

		glLightf(id, GL_CONSTANT_ATTENUATION, light.attenuation.x());
		glLightf(id, GL_LINEAR_ATTENUATION, light.attenuation.y());
		glLightf(id, GL_QUADRATIC_ATTENUATION, light.attenuation.z());
		glLightfv(id, GL_SPOT_DIRECTION, direction);
		glLightf(id, GL_SPOT_CUTOFF, light.angle);
		glLightf(id, GL_SPOT_EXPONENT, light.exponent);
	}

	const GLfloat color[] = { ambient.x(), ambient.y(), ambient.z(), 1 };
	glLightModelfv(GL_LIGHT_MODEL_AMBIENT, color);
}

static void setEnabled(GLenum capability, bool isEnabled) {
	if (isEnabled)
		glEnable(capability);
	else
		glDisable(capability);
}

static void setArrayEnabled(GLenum array, bool isEnabled) {
	if (isEnabled)
		glEnableClientState(array);
	else
		glDisableClientState(array);
}

void W3DRendererOpenGL::draw(const DrawCall &call) {
	float columns[16];
	getColumns(call.projection, columns);
	loadMatrix(GL_PROJECTION, columns);
	getColumns(call.modelView, columns);
	loadMatrix(GL_MODELVIEW, columns);

	const bool hasDiffuseColors = call.isLit && call.diffuseColors;
	glDisable(GL_COLOR_MATERIAL);	// It would keep the colors from being changed
	setEnabled(GL_LIGHTING, call.isLit);

	if (call.isLit) {
		glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, call.ambient.getData());
		glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, call.diffuse.getData());
		glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, call.specular.getData());
		glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, call.emission.getData());
		glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, call.shininess);

		// Back faces are lit from their own side
		glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, call.visibility == 1 ? GL_FALSE : GL_TRUE);
	}

	setArrayEnabled(GL_NORMAL_ARRAY, call.isLit);
	if (call.isLit)
		glNormalPointer(GL_FLOAT, sizeof(Math::Vector3d), call.normals);

	if (hasDiffuseColors) {
		glColorPointer(3, GL_FLOAT, sizeof(Math::Vector3d), call.diffuseColors);
		glColorMaterial(GL_FRONT_AND_BACK, GL_DIFFUSE);
		glEnable(GL_COLOR_MATERIAL);
	} else if (call.colors) {
		glColorPointer(4, GL_FLOAT, sizeof(Math::Vector4d), call.colors);
	} else if (!call.isLit) {
		glColor4f(call.color.x(), call.color.y(), call.color.z(), call.color.w());
	}

	setArrayEnabled(GL_COLOR_ARRAY, hasDiffuseColors || call.colors);

	setEnabled(GL_TEXTURE_2D, call.texture);
	setArrayEnabled(GL_TEXTURE_COORD_ARRAY, call.texture);

	if (call.texture) {
		glBindTexture(GL_TEXTURE_2D, call.texture);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, call.isRepeatedS ? GL_REPEAT : GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, call.isRepeatedT ? GL_REPEAT : GL_CLAMP_TO_EDGE);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, call.isReplacing ? GL_REPLACE : GL_MODULATE);
		glTexCoordPointer(2, GL_FLOAT, sizeof(Math::Vector2d), call.coords);
	}

	setEnabled(GL_CULL_FACE, call.visibility != 3);
	glCullFace(call.visibility == 1 ? GL_BACK : GL_FRONT);
	glShadeModel(call.isFlat ? GL_FLAT : GL_SMOOTH);
	static const GLenum polygonModes[] = { GL_FILL, GL_LINE, GL_POINT };
	glPolygonMode(GL_FRONT_AND_BACK, polygonModes[call.renderStyle]);
	glDepthMask(call.isWritingDepth ? GL_TRUE : GL_FALSE);

	static const GLenum blendFactors[][2] = {	// As in W3DBlendMode
		{ GL_ONE, GL_ZERO },
		{ GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA },
		{ GL_DST_COLOR, GL_ZERO },
		{ GL_ONE, GL_ONE },
		{ GL_SRC_ALPHA, GL_ONE }
	};

	setEnabled(GL_BLEND, call.blend != kW3DDrawOpaque);
	glBlendFunc(blendFactors[call.blend][0], blendFactors[call.blend][1]);
	const GLfloat fog[] = { call.fogColor.x(), call.fogColor.y(), call.fogColor.z(), 1 };
	glFogfv(GL_FOG_COLOR, fog);

	glVertexPointer(3, GL_FLOAT, sizeof(Math::Vector3d), call.positions);
	glDrawElements(call.isLines ? GL_LINES : GL_TRIANGLES, call.count, GL_UNSIGNED_INT, call.indices);
}

void W3DRendererOpenGL::drawOverlay(const W3DOverlay &overlay, const Graphics::Surface &image, bool hasAlpha, const Common::Rect &cameraRect) {
	const float scale = overlay.scale, angle = Math::deg2rad(overlay.rotation);
	const float cosine = cosf(angle), sine = sinf(angle);
	// In the size the camera has on the stage
	const float centerX = overlay.pos.x - overlay.regPoint.x + image.w * scale / 2;
	const float centerY = overlay.pos.y - overlay.regPoint.y + image.h * scale / 2;
	const Common::Rect clip = cameraRect.findIntersectingRect(Common::Rect(_width, _height));

	glViewport(0, 0, _width, _height);
	glScissor(clip.left, _height - clip.bottom, clip.width(), clip.height());
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(0, _width, _height, 0, -1, 1);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	static const GLenum unused[] = { GL_LIGHTING, GL_COLOR_MATERIAL, GL_CULL_FACE, GL_DEPTH_TEST, GL_FOG };
	for (auto &it : unused)
		glDisable(it);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	GLuint texture = createTexture((const byte *)image.getPixels(), image.w, image.h, false);
	glEnable(GL_TEXTURE_2D);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	glColor4f(1, 1, 1, CLIP<float>(overlay.blend / 100.0f, 0, 1));
	static const int corners[4][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
	glBegin(GL_QUADS);

	for (auto &corner : corners) {
		const float dx = (corner[0] - 0.5f) * image.w * scale, dy = (corner[1] - 0.5f) * image.h * scale;
		glTexCoord2f(corner[0], corner[1]);
		glVertex2f(cameraRect.left + (centerX + dx * cosine - dy * sine) * _overlayScale[0],
			cameraRect.top + (centerY + dx * sine + dy * cosine) * _overlayScale[1]);
	}

	glEnd();
	deleteTexture(texture);
}

} // End of namespace Director

#endif
