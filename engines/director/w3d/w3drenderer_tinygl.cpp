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

#ifdef USE_TINYGL

#include "graphics/surface.h"
#include "graphics/tinygl/tinygl.h"

#include "director/w3d/w3drenderer_tinygl.h"

namespace Director {

static const int kTextureSize = 256;
static const uint kMaxLights = 32;

static void loadMatrix(TGLenum mode, const float *columns) {
	tglMatrixMode(mode);
	tglLoadMatrixf(columns);
}

W3DRendererTinyGL::~W3DRendererTinyGL() {
	if (_context)
		TinyGL::destroyContext((TinyGL::ContextHandle *)_context);
}

bool W3DRendererTinyGL::start(uint faces, int width, int height) {
	// Lingo can change the number of particles all the time, and draw textures of
	// other sizes for each picture
	if (_context && width <= _contextWidth && height <= _contextHeight && faces <= _faces) {
		TinyGL::setContext((TinyGL::ContextHandle *)_context);
		return true;
	}

	if (_context)
		TinyGL::destroyContext((TinyGL::ContextHandle *)_context);
	forgetTextures();
	_faces = MAX(faces, _faces);
	_contextWidth = MAX(width, _contextWidth);
	_contextHeight = MAX(height, _contextHeight);

	// All the vertices of a frame are stored until it is finished
	uint32 memory = MIN<uint32>(_faces, 200000) * 3 * 512 + 5 * 1024 * 1024;
	_context = TinyGL::createContext(_contextWidth, _contextHeight, Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0), kTextureSize, false, false, memory);
	return true;
}

Graphics::Surface W3DRendererTinyGL::getScreen() const {
	Graphics::Surface screen;
	TinyGL::getSurfaceRef(screen);
	// The first line of TinyGL is the bottom
	return screen.getSubArea(Common::Rect(0, _contextHeight - _height, _width, _contextHeight));
}

Graphics::Surface *W3DRendererTinyGL::finish() {
	Graphics::Surface *result = new Graphics::Surface();
	result->copyFrom(getScreen());
	return result;
}

void W3DRendererTinyGL::fill(const Common::Rect &rect, const Math::Vector3d &color) {
	Graphics::Surface screen = getScreen();
	screen.fillRect(rect, screen.format.RGBToColor(color.x() * 255, color.y() * 255, color.z() * 255));
}

void W3DRendererTinyGL::drawPicture(const Graphics::Surface &picture) {
	Graphics::Surface screen = getScreen();
	Graphics::Surface *converted = picture.convertTo(screen.format);
	screen.copyRectToSurface(*converted, 0, 0, Common::Rect(_width, _height));
	converted->free();
	delete converted;
}

uint W3DRendererTinyGL::createTexture(const byte *pixels, int width, int height, bool isSmooth) {
	TGLuint id;
	tglGenTextures(1, &id);
	tglBindTexture(TGL_TEXTURE_2D, id);

	// TinyGL uses the first one for all but very large textures, and only looks at it here
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MIN_FILTER, isSmooth ? TGL_LINEAR : TGL_NEAREST);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MAG_FILTER, isSmooth ? TGL_LINEAR : TGL_NEAREST);
	tglPixelStorei(TGL_UNPACK_ALIGNMENT, 1);
	tglTexImage2D(TGL_TEXTURE_2D, 0, TGL_RGBA, width, height, 0, TGL_RGBA, TGL_UNSIGNED_BYTE, pixels);
	return id;
}

void W3DRendererTinyGL::deleteTexture(uint id) {
	TGLuint texture = id;
	tglDeleteTextures(1, &texture);
}

void W3DRendererTinyGL::startCamera(const W3DNode &camera, const Common::Rect &visible, const Math::Matrix4 &view) {
	tglViewport(camera.rect.left, _height - camera.rect.bottom, camera.rect.width(), camera.rect.height());

	// Nothing may be drawn outside of the screen
	tglScissor(visible.left, _height - visible.bottom, visible.width(), visible.height());
	if (visible == camera.rect && _width == _contextWidth && _height == _contextHeight)
		tglDisable(TGL_SCISSOR_TEST);
	else
		tglEnable(TGL_SCISSOR_TEST);

	tglDepthMask(TGL_TRUE);
	tglClear(TGL_DEPTH_BUFFER_BIT);
	tglEnable(TGL_DEPTH_TEST);
	tglDepthFunc(TGL_LEQUAL);
	tglEnable(TGL_NORMALIZE);
	tglLightModeli(TGL_LIGHT_MODEL_LOCAL_VIEWER, TGL_TRUE);
	tglFrontFace(TGL_CCW);
	tglEnableClientState(TGL_VERTEX_ARRAY);

	// For the positions of the lights
	float columns[16];
	getColumns(view, columns);
	loadMatrix(TGL_MODELVIEW, columns);

	if (!camera.fogEnabled) {
		tglDisable(TGL_FOG);
		return;
	}

	static const TGLint modes[] = { TGL_LINEAR, TGL_EXP, TGL_EXP2 };
	tglHint(TGL_FOG_HINT, TGL_FASTEST);	// The depth counts, not the distance
	tglFogi(TGL_FOG_MODE, modes[camera.fogMode]);
	tglFogf(TGL_FOG_START, camera.fogNear);
	tglFogf(TGL_FOG_END, camera.fogFar);
	tglFogf(TGL_FOG_DENSITY, getFogDensity(camera));
	tglEnable(TGL_FOG);
}

void W3DRendererTinyGL::finishCamera() {
	TinyGL::presentBuffer();
}

void W3DRendererTinyGL::setLights(const Common::Array<Light> &lights, const Math::Vector3d &ambient) {
	for (uint i = 0; i < kMaxLights; i++) {
		const TGLenum id = TGL_LIGHT0 + i;
		if (i >= lights.size()) {
			tglDisable(id);
			continue;
		}

		const Light &light = lights[i];
		const TGLfloat black[] = { 0, 0, 0, 1 };
		const TGLfloat color[] = { light.color.x(), light.color.y(), light.color.z(), 1 };
		const TGLfloat direction[] = { light.direction.x(), light.direction.y(), light.direction.z(), 0 };

		tglEnable(id);
		tglLightfv(id, TGL_AMBIENT, black);
		tglLightfv(id, TGL_DIFFUSE, color);
		tglLightfv(id, TGL_SPECULAR, light.hasSpecular ? color : black);
		tglLightfv(id, TGL_POSITION, light.position.getData());

		tglLightf(id, TGL_CONSTANT_ATTENUATION, light.attenuation.x());
		tglLightf(id, TGL_LINEAR_ATTENUATION, light.attenuation.y());
		tglLightf(id, TGL_QUADRATIC_ATTENUATION, light.attenuation.z());
		tglLightfv(id, TGL_SPOT_DIRECTION, direction);
		tglLightf(id, TGL_SPOT_CUTOFF, light.angle);
		tglLightf(id, TGL_SPOT_EXPONENT, light.exponent);
	}

	const TGLfloat color[] = { ambient.x(), ambient.y(), ambient.z(), 1 };
	tglLightModelfv(TGL_LIGHT_MODEL_AMBIENT, color);
}

static void setEnabled(TGLenum capability, bool isEnabled) {
	if (isEnabled)
		tglEnable(capability);
	else
		tglDisable(capability);
}

static void setArrayEnabled(TGLenum array, bool isEnabled) {
	if (isEnabled)
		tglEnableClientState(array);
	else
		tglDisableClientState(array);
}

void W3DRendererTinyGL::draw(const DrawCall &call) {
	float columns[16];
	getColumns(call.projection, columns);
	loadMatrix(TGL_PROJECTION, columns);
	getColumns(call.modelView, columns);
	loadMatrix(TGL_MODELVIEW, columns);

	setEnabled(TGL_LIGHTING, call.isLit);

	if (call.isLit) {
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_AMBIENT, call.ambient.getData());
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_DIFFUSE, call.diffuse.getData());
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_SPECULAR, call.specular.getData());
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_EMISSION, call.emission.getData());
		tglMaterialf(TGL_FRONT_AND_BACK, TGL_SHININESS, call.shininess);

		// Back faces are lit from their own side
		tglLightModeli(TGL_LIGHT_MODEL_TWO_SIDE, call.visibility == 1 ? TGL_FALSE : TGL_TRUE);
	}

	setArrayEnabled(TGL_NORMAL_ARRAY, call.isLit);
	if (call.isLit)
		tglNormalPointer(TGL_FLOAT, sizeof(Math::Vector3d), call.normals);

	const bool hasDiffuseColors = call.isLit && call.diffuseColors;
	if (hasDiffuseColors) {
		tglColorPointer(3, TGL_FLOAT, sizeof(Math::Vector3d), call.diffuseColors);
		tglColorMaterial(TGL_FRONT_AND_BACK, TGL_DIFFUSE);
	} else if (call.colors) {
		tglColorPointer(4, TGL_FLOAT, sizeof(Math::Vector4d), call.colors);
	} else if (!call.isLit) {
		tglColor4f(call.color.x(), call.color.y(), call.color.z(), call.color.w());
	}

	setEnabled(TGL_COLOR_MATERIAL, hasDiffuseColors);
	setArrayEnabled(TGL_COLOR_ARRAY, hasDiffuseColors || call.colors);

	setEnabled(TGL_TEXTURE_2D, call.texture);
	setArrayEnabled(TGL_TEXTURE_COORD_ARRAY, call.texture);

	if (call.texture) {
		tglBindTexture(TGL_TEXTURE_2D, call.texture);
		tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_WRAP_S, call.isRepeatedS ? TGL_REPEAT : TGL_CLAMP_TO_EDGE);
		tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_WRAP_T, call.isRepeatedT ? TGL_REPEAT : TGL_CLAMP_TO_EDGE);
		tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, call.isReplacing ? TGL_REPLACE : TGL_MODULATE);
		tglTexCoordPointer(2, TGL_FLOAT, sizeof(Math::Vector2d), call.coords);
	}

	setEnabled(TGL_CULL_FACE, call.visibility != 3);
	tglCullFace(call.visibility == 1 ? TGL_BACK : TGL_FRONT);
	tglShadeModel(call.isFlat ? TGL_FLAT : TGL_SMOOTH);
	static const TGLenum polygonModes[] = { TGL_FILL, TGL_LINE, TGL_POINT };
	tglPolygonMode(TGL_FRONT_AND_BACK, polygonModes[call.renderStyle]);
	tglDepthMask(call.isWritingDepth ? TGL_TRUE : TGL_FALSE);

	static const TGLenum blendFactors[][2] = {	// As in W3DBlendMode
		{ TGL_ONE, TGL_ZERO },
		{ TGL_SRC_ALPHA, TGL_ONE_MINUS_SRC_ALPHA },
		{ TGL_DST_COLOR, TGL_ZERO },
		{ TGL_ONE, TGL_ONE },
		{ TGL_SRC_ALPHA, TGL_ONE }
	};

	setEnabled(TGL_BLEND, call.blend != kW3DDrawOpaque);
	tglBlendFunc(blendFactors[call.blend][0], blendFactors[call.blend][1]);
	const TGLfloat fog[] = { call.fogColor.x(), call.fogColor.y(), call.fogColor.z(), 1 };
	tglFogfv(TGL_FOG_COLOR, fog);

	tglVertexPointer(3, TGL_FLOAT, sizeof(Math::Vector3d), call.positions);
	tglDrawElements(call.isLines ? TGL_LINES : TGL_TRIANGLES, call.count, TGL_UNSIGNED_INT, call.indices);
}

void W3DRendererTinyGL::drawOverlay(const W3DOverlay &overlay, const Graphics::Surface &image, bool hasAlpha, const Common::Rect &cameraRect) {
	Graphics::Surface screen = getScreen();

	const float scale = overlay.scale, angle = Math::deg2rad(overlay.rotation);
	const float cosine = cosf(angle), sine = sinf(angle);

	// In the size the camera has on the stage
	const float centerX = overlay.pos.x - overlay.regPoint.x + image.w * scale / 2;
	const float centerY = overlay.pos.y - overlay.regPoint.y + image.h * scale / 2;
	const float radius = hypotf(image.w, image.h) * fabsf(scale) / 2;
	const Common::Rect clip = cameraRect.findIntersectingRect(Common::Rect(_width, _height));
	const int left = MAX<float>(clip.left, cameraRect.left + floorf((centerX - radius) * _overlayScale[0]));
	const int right = MIN<float>(clip.right, cameraRect.left + ceilf((centerX + radius) * _overlayScale[0]));
	const int top = MAX<float>(clip.top, cameraRect.top + floorf((centerY - radius) * _overlayScale[1]));
	const int bottom = MIN<float>(clip.bottom, cameraRect.top + ceilf((centerY + radius) * _overlayScale[1]));

	for (int y = top; y < bottom; y++) {
		for (int x = left; x < right; x++) {
			// Where the center of the pixel is in the image
			const float dx = (x + 0.5f - cameraRect.left) / _overlayScale[0] - centerX;
			const float dy = (y + 0.5f - cameraRect.top) / _overlayScale[1] - centerY;
			const float u = (dx * cosine + dy * sine) / scale + image.w / 2.0f;
			const float v = (dy * cosine - dx * sine) / scale + image.h / 2.0f;
			if (!(u >= 0 && u < image.w && v >= 0 && v < image.h))
				continue;

			byte a, r, g, b, oldR, oldG, oldB;
			image.format.colorToARGB(image.getPixel((int)u, (int)v), a, r, g, b);
			screen.format.colorToRGB(screen.getPixel(x, y), oldR, oldG, oldB);

			const float alpha = CLIP<float>((hasAlpha ? a / 255.0f : 1) * overlay.blend / 100, 0, 1);
			r = (byte)(r * alpha + oldR * (1 - alpha) + 0.5f);
			g = (byte)(g * alpha + oldG * (1 - alpha) + 0.5f);
			b = (byte)(b * alpha + oldB * (1 - alpha) + 0.5f);
			screen.setPixel(x, y, screen.format.RGBToColor(r, g, b));
		}
	}
}

} // End of namespace Director

#endif // USE_TINYGL
