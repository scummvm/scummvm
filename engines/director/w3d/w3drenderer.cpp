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

#include "common/algorithm.h"
#include "common/memstream.h"
#include "common/textconsole.h"

#include "graphics/surface.h"

#ifdef USE_TINYGL
#include "graphics/tinygl/tinygl.h"
#endif

#include "image/jpeg.h"

#include "director/w3d/w3drenderer.h"

namespace Director {

static Graphics::Surface *decodeJPEG(const Common::Array<byte> &data, const Graphics::PixelFormat &format) {
	Common::MemoryReadStream stream(data.data(), data.size());
	Image::JPEGDecoder decoder;
	if (!decoder.loadStream(stream) || !decoder.getSurface())
		return nullptr;
	return decoder.getSurface()->convertTo(format);
}

static uint32 getNextTextureId() {
	static uint32 id = 0;
	return ++id;
}

W3DTexture::W3DTexture() : id(getNextTextureId()) {
}

W3DTexture::~W3DTexture() {
	if (image) {
		image->free();
		delete image;
	}
}

void W3DTexture::setImage(W3DTextureSource newSource, Graphics::Surface *newImage) {
	if (image) {
		image->free();
		delete image;
	}
	image = newImage;
	source = newSource;
	id = getNextTextureId();
}

void W3DTexture::setRenderFormat(const Common::String &format) {
	renderFormat = format;
	id = getNextTextureId();
}

void W3DTexture::setDefaultFormat(const Common::String &format) {
	if (defaultFormat == format)
		return;
	defaultFormat = format;
	if (renderFormat.equalsIgnoreCase("default"))
		id = getNextTextureId();
}

// The formats are named after the bits of red, green, blue and alpha
static void reduceAlpha(Graphics::Surface &image, const Common::String &renderFormat, bool &hasAlpha) {
	const char bits = renderFormat.lastChar();
	hasAlpha = false;
	for (int y = 0; y < image.h; y++) {
		for (int x = 0; x < image.w; x++) {
			byte a, r, g, b;
			image.format.colorToARGB(image.getPixel(x, y), a, r, g, b);
			if (bits == '0')
				a = 255;
			else if (bits != '4' && bits != '8')
				a = a < 128 ? 0 : 255;
			hasAlpha |= a < 255;
			image.setPixel(x, y, image.format.ARGBToColor(a, r, g, b));
		}
	}
}

Common::SharedPtr<W3DTexture> W3DTexture::clone() const {
	Common::SharedPtr<W3DTexture> result(new W3DTexture());
	result->name = name;
	if (image) {
		result->image = new Graphics::Surface();
		result->image->copyFrom(*image);
	}
	result->source = source;
	result->member = member;
	result->castLib = castLib;
	result->isSmooth = isSmooth;
	result->compressed = compressed;
	result->nearFiltering = nearFiltering;
	result->quality = quality;
	result->renderFormat = renderFormat;
	result->defaultFormat = defaultFormat;
	result->type = type;
	result->data = data;
	result->alphaType = alphaType;
	result->alphaData = alphaData;
	return result;
}

Graphics::Surface *W3DTexture::decode(bool &hasAlpha) const {
	const Graphics::PixelFormat format = Graphics::PixelFormat::createFormatRGBA32();
	const Common::String &usedFormat = renderFormat.equalsIgnoreCase("default") ? defaultFormat : renderFormat;
	hasAlpha = false;
	if (image) {
		Graphics::Surface *copy = new Graphics::Surface();
		copy->copyFrom(*image);
		reduceAlpha(*copy, usedFormat, hasAlpha);
		return copy;
	}
	if (type != kW3DTextureJpeg24) {
		// shortcut: the other formats are only known from the format's
		// description, add them once there is a file to test with
		if (type)
			warning("W3DTexture::decode(): Format %d of texture '%s' is not supported", type, name.c_str());
		return nullptr;
	}

	Graphics::Surface *result = decodeJPEG(data, format);
	if (!result) {
		warning("W3DTexture::decode(): Texture '%s' is damaged", name.c_str());
		return nullptr;
	}

	if (alphaType == kW3DTextureJpeg8) {
		Graphics::Surface *alpha = decodeJPEG(alphaData, format);
		if (alpha && alpha->w == result->w && alpha->h == result->h) {
			for (int y = 0; y < result->h; y++) {
				for (int x = 0; x < result->w; x++) {
					byte a, r, g, b;
					format.colorToRGB(alpha->getPixel(x, y), a, g, b);
					format.colorToRGB(result->getPixel(x, y), r, g, b);
					result->setPixel(x, y, format.ARGBToColor(a, r, g, b));
				}
			}
			reduceAlpha(*result, usedFormat, hasAlpha);
		}
		if (alpha) {
			alpha->free();
			delete alpha;
		}
	}
	return result;
}

#ifndef USE_TINYGL

W3DRenderer::~W3DRenderer() {
}

Graphics::Surface *W3DRenderer::render(const W3DWorld &world, const Common::Array<W3DNode *> &cameras, int width, int height, bool isScaled, bool isAntiAliased) {
	warning("W3DRenderer::render(): This build has no TinyGL");
	return nullptr;
}

#else

static const int kTextureSize = 256;

// The part of a model which has the same shader
struct W3DRenderer::Part {
	const W3DParticles *particles = nullptr;	// Instead of a mesh and a shader
	const W3DMesh *mesh = nullptr;
	const W3DShader *shader = nullptr;
	const W3DInker *inker = nullptr;	// If lines are drawn
	Math::Matrix4 transform;
	uint visibility;
	float distance;

	// For drawing the farthest ones first
	bool operator<(const Part &other) const { return distance > other.distance; }
};

static void loadMatrix(const Math::Matrix4 &matrix) {
	TGLfloat m[16];
	for (int col = 0; col < 4; col++)
		for (int row = 0; row < 4; row++)
			m[col * 4 + row] = matrix(row, col);
	tglLoadMatrixf(m);
}

static Math::Vector3d getAxis(const Math::Matrix4 &matrix, int col) {
	return Math::Vector3d(matrix(0, col), matrix(1, col), matrix(2, col));
}

// Makes the texture an environment that is reflected by the mesh
static void mapReflection(const W3DMesh &mesh, const Math::Matrix4 &modelView, Common::Array<Math::Vector2d> &coords) {
	coords.resize(mesh.positions.size());
	for (uint i = 0; i < coords.size(); i++) {
		Math::Vector3d eye = mesh.positions[i], normal = mesh.normals[i];
		modelView.transform(&eye, true);
		modelView.transform(&normal, false);
		eye.normalize();
		normal.normalize();
		Math::Vector3d ray = eye - normal * (2 * Math::Vector3d::dotProduct(normal, eye));
		float scale = 0.5f / sqrtf(1 + ray.getSquareMagnitude());
		coords[i] = Math::Vector2d(0.5f + scale * ray.x(), 0.5f + scale * ray.y());
	}
}

static Math::Vector3d transformed(const Math::Matrix4 &matrix, Math::Vector3d vector, bool translate) {
	matrix.transform(&vector, translate);
	return vector;
}

// Projects the texture onto the mesh, scaled to its size
static void mapWrapped(const W3DMesh &mesh, const W3DTextureLayer &layer, Common::Array<Math::Vector2d> &coords) {
	Math::Matrix4 wrap = layer.wrapTransform;
	wrap.inverse();
	Common::Array<Math::Vector3d> points;
	for (auto &it : mesh.positions)
		points.push_back(transformed(wrap, it, true));

	Math::Vector3d low = points[0], high = points[0], scale;
	for (auto &it : points) {
		for (int axis = 0; axis < 3; axis++) {
			low.setValue(axis, MIN(low.getValue(axis), it.getValue(axis)));
			high.setValue(axis, MAX(high.getValue(axis), it.getValue(axis)));
		}
	}
	for (int axis = 0; axis < 3; axis++) {
		float size = high.getValue(axis) - low.getValue(axis);
		scale.setValue(axis, size > 0 ? 1 / size : 0);
	}

	const float turn = 2 * (float)M_PI;
	coords.resize(points.size());
	for (uint i = 0; i < points.size(); i++) {
		Math::Vector3d p = points[i] - low;
		p = Math::Vector3d(p.x() * scale.x(), p.y() * scale.y(), p.z() * scale.z());
		if (layer.mode == kW3DModeWrapPlanar) {
			coords[i] = Math::Vector2d(p.x() * 0.98f + 0.01f, p.y() * 0.98f + 0.01f);
			continue;
		}
		const float height = p.z() * 0.98f + 0.01f;
		p -= Math::Vector3d(0.5f, 0.5f, 0.5f);
		const float angle = atan2f(p.x(), p.y()) / turn;
		if (layer.mode == kW3DModeWrapCylindrical) {
			coords[i] = Math::Vector2d(0.5f - angle, height);
		} else {
			p.normalize();
			coords[i] = Math::Vector2d(1 - angle, asinf(CLIP<float>(p.z(), -1, 1)) / turn + 0.5f);
		}
	}
}

// Makes the texture what is seen from the light, for its center to be the
// brightest place. The border is used for what is not lit.
static void mapLight(const W3DMesh &mesh, const Math::Matrix4 &light, const Math::Matrix4 &model, const Math::Matrix4 &view, float shininess, bool isSpecular, Common::Array<Math::Vector2d> &coords, Common::Array<bool> &isUnlit) {
	Math::Matrix4 toLight = light, camera = view;
	toLight.inverse();
	camera.inverse();
	const Math::Matrix4 modelToLight = toLight * model;
	const Math::Vector3d eye = transformed(toLight, camera.getPosition(), true);
	Math::Vector3d look = transformed(toLight, transformed(camera, Math::Vector3d(0, 0, -1), false), false);
	look.normalize();

	coords.resize(mesh.positions.size());
	isUnlit.resize(coords.size());
	for (uint i = 0; i < coords.size(); i++) {
		Math::Vector3d normal = transformed(modelToLight, mesh.normals[i], false);
		normal.normalize();
		isUnlit[i] = normal.z() < 0;
		if (isSpecular && shininess <= 0) {
			coords[i] = Math::Vector2d(0, 0);
			isUnlit[i] = true;
		} else if (isUnlit[i]) {
			const Math::Vector3d side = look.z() >= 0 ? -look : normal - look;
			coords[i] = Math::Vector2d(side.x() < 0 ? 0 : 1, side.y() < 0 ? 0 : 1);
		} else if (isSpecular) {
			Math::Vector3d half = eye - transformed(modelToLight, mesh.positions[i], true);
			half.normalize();
			half.z() += 1;
			half.normalize();
			half = (half - normal) * (shininess * 5 + 1);
			coords[i] = Math::Vector2d(0.5f - half.x() * 0.5f, 0.5f - half.y() * 0.5f);
		} else {
			coords[i] = Math::Vector2d(normal.x() * 0.5f + 0.5f, normal.y() * 0.5f + 0.5f);
		}
	}
}

// What is not lit stays at the border
static void transformCoords(Math::Matrix4 transform, Common::Array<Math::Vector2d> &coords, const Common::Array<bool> &isUnlit) {
	transform(2, 0) = transform(2, 1) = 0;
	transform(2, 2) = 1;
	transform.inverse();
	for (uint i = 0; i < coords.size(); i++) {
		const Math::Vector2d c = coords[i];
		if (i >= isUnlit.size() || !isUnlit[i])
			coords[i] = Math::Vector2d(
				transform(0, 0) * c.getX() + transform(0, 1) * c.getY() + transform(0, 3),
				transform(1, 0) * c.getX() + transform(1, 1) * c.getY() + transform(1, 3));
	}
}

W3DRenderer::~W3DRenderer() {
	if (_context)
		TinyGL::destroyContext((TinyGL::ContextHandle *)_context);
}

void W3DRenderer::setSize(const W3DWorld &world, int width, int height) {
	uint faces = 0;
	for (auto &model : world._modelResources) {
		for (auto &mesh : model->meshes)
			faces += mesh.faces.size();
		faces += model->particles.particles.size() * 2;
	}
	for (auto &node : world._nodes) {
		const int index = node->subdivision.attached ? W3DWorld::find(world._modelResources, node->resource) : -1;
		uint count = 0;
		for (uint i = 0; index >= 0 && i < world._modelResources[index]->meshes.size(); i++)
			count += world._modelResources[index]->meshes[i].faces.size();
		faces += count << (2 * node->subdivision.getLevels(count));
	}

	// Lingo can change the number of particles all the time
	if (_context && width == _width && height == _height && faces <= _faces) {
		TinyGL::setContext((TinyGL::ContextHandle *)_context);
		return;
	}

	if (_context)
		TinyGL::destroyContext((TinyGL::ContextHandle *)_context);
	_textures.clear();
	_width = width;
	_height = height;
	_faces = faces;

	// All the vertices of a frame are stored until it is finished
	uint32 memory = MIN<uint32>(faces, 200000) * 3 * 512 + 5 * 1024 * 1024;
	_context = TinyGL::createContext(width, height, Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0), kTextureSize, false, false, memory);
}

const W3DRenderer::Texture &W3DRenderer::getTexture(const W3DWorld &world, const Common::String &name) {
	Texture &result = _textures[name];
	int index = W3DWorld::find(world._textures, name);
	uint32 source = index >= 0 ? world._textures[index]->id : 0;
	const bool isSmooth = index >= 0 && world._textures[index]->isSmooth && world._textures[index]->nearFiltering;
	if (result.source == source && result.isSmooth == isSmooth)
		return result;

	// Not used before, or another one has got this name
	if (result.id)
		tglDeleteTextures(1, &result.id);
	result = Texture();
	result.source = source;
	result.isSmooth = isSmooth;
	if (index < 0)
		return result;
	const W3DTexture &texture = *world._textures[index];

	Graphics::Surface *image = texture.decode(result.hasAlpha);
	if (!image)
		return result;

	// The first line of a texture is its bottom
	image->flipVertical(Common::Rect(image->w, image->h));

	TGLuint id;
	tglGenTextures(1, &id);
	tglBindTexture(TGL_TEXTURE_2D, id);
	// TinyGL uses the first one for all but very large textures, and only looks at it here
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MIN_FILTER, isSmooth ? TGL_LINEAR : TGL_NEAREST);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MAG_FILTER, isSmooth ? TGL_LINEAR : TGL_NEAREST);
	tglPixelStorei(TGL_UNPACK_ALIGNMENT, 1);
	tglTexImage2D(TGL_TEXTURE_2D, 0, TGL_RGBA, image->w, image->h, 0, TGL_RGBA, TGL_UNSIGNED_BYTE, image->getPixels());
	image->free();
	delete image;

	result.id = id;
	return result;
}

// Besides the lights below the root node of the camera, Director also uses the
// ones below the nodes which follow it in the list of children
static bool isLightUsed(const W3DWorld &world, const W3DNode &light, const W3DNode *root) {
	if (!root || world.isAncestor(*root, light))
		return root;
	const W3DNode *parent = world.getParent(*root);
	if (!parent || !world.isAncestor(*parent, light) || parent == &light)
		return false;
	const W3DNode *sibling = &light;
	while (world.getParent(*sibling) != parent)
		sibling = world.getParent(*sibling);
	return sibling->order > root->order;
}

// The view matrix has to be active
void W3DRenderer::setLights(const W3DWorld &world, const W3DNode *root) {
	Math::Vector3d ambient;
	bool hasOtherLight = false;	// Than ambient ones
	int count = 0;
	_lightTransforms.clear();
	_hasLight = false;

	for (auto &node : world._nodes) {
		if (node->type != kW3DNodeLight || !isLightUsed(world, *node, root))
			continue;

		int index = W3DWorld::find(world._lights, node->resource);
		if (index < 0)
			continue;

		const W3DLight &light = *world._lights[index];
		if (!light.enabled)
			continue;
		if (light.type == kW3DLightAmbient) {
			ambient += light.color;
			if (!_hasLight && !hasOtherLight) {
				_hasLight = _isLightDirectional = true;
				_light = world.getWorldTransform(*node);
				_lightColor = light.color;
			}
			continue;
		}
		if (count == 32)	// The limit of TinyGL
			continue;

		TGLenum id = TGL_LIGHT0 + count++;
		Math::Matrix4 transform = world.getWorldTransform(*node);
		Math::Vector3d direction = getAxis(transform, 2);
		Math::Vector3d location = transform.getPosition();
		bool isDirectional = light.type == kW3DLightDirectional;
		_lightTransforms.push_back(transform);
		if (!hasOtherLight) {
			_hasLight = hasOtherLight = true;
			_isLightDirectional = isDirectional;
			_light = transform;
			_lightColor = light.color;
		}

		const TGLfloat black[] = { 0, 0, 0, 1 };
		const TGLfloat color[] = { light.color.x(), light.color.y(), light.color.z(), 1 };
		// Lights shine along their negative Z axis
		const TGLfloat position[] = {
			isDirectional ? direction.x() : location.x(),
			isDirectional ? direction.y() : location.y(),
			isDirectional ? direction.z() : location.z(),
			isDirectional ? 0.0f : 1.0f };
		const TGLfloat spotDirection[] = { -direction.x(), -direction.y(), -direction.z(), 0 };

		tglEnable(id);
		tglLightfv(id, TGL_AMBIENT, black);
		tglLightfv(id, TGL_DIFFUSE, color);
		tglLightfv(id, TGL_SPECULAR, light.specular ? color : black);
		tglLightfv(id, TGL_POSITION, position);
		tglLightf(id, TGL_CONSTANT_ATTENUATION, light.attenuation.x());
		tglLightf(id, TGL_LINEAR_ATTENUATION, light.attenuation.y());
		tglLightf(id, TGL_QUADRATIC_ATTENUATION, light.attenuation.z());
		tglLightfv(id, TGL_SPOT_DIRECTION, spotDirection);
		tglLightf(id, TGL_SPOT_CUTOFF, light.type == kW3DLightSpot ? CLIP<float>(light.spotAngle, 0, 90) : 180);
		tglLightf(id, TGL_SPOT_EXPONENT, light.spotDecay ? 1 : 0);
	}

	for (int i = count; i < 32; i++)
		tglDisable(TGL_LIGHT0 + i);

	_ambient = ambient;
	const TGLfloat color[] = { ambient.x(), ambient.y(), ambient.z(), 1 };
	tglLightModelfv(TGL_LIGHT_MODEL_AMBIENT, color);
}

void W3DRenderer::drawFaces(const W3DMesh &mesh, bool blend, uint source, uint destination) {
	// The fog may only be added once.
	// shortcut: not exact for layers which are multiplied, that needs all layers in one pass
	const float neutral = destination == TGL_ONE ? 0 : 1;
	const bool isLayer = blend && (destination == TGL_ONE || source == TGL_DST_COLOR);
	const TGLfloat fog[] = { isLayer ? neutral : _fogColor.x(), isLayer ? neutral : _fogColor.y(), isLayer ? neutral : _fogColor.z(), 1 };
	tglFogfv(TGL_FOG_COLOR, fog);

	if (blend) {
		tglEnable(TGL_BLEND);
		tglBlendFunc(source, destination);
	} else {
		tglDisable(TGL_BLEND);
	}
	tglDrawElements(TGL_TRIANGLES, mesh.faces.size() * 3, TGL_UNSIGNED_INT, mesh.faces.data());
}

static void endColors() {
	tglDisable(TGL_COLOR_MATERIAL);
	tglDisableClientState(TGL_COLOR_ARRAY);
}

// How much of the light each vertex gets, from 0 to 1
bool W3DRenderer::getLight(const Part &part, Common::Array<float> &amounts) const {
	Math::Matrix4 toModel = part.transform;
	if (!_hasLight || !toModel.inverse())
		return false;
	const Math::Vector3d position = transformed(toModel, _light.getPosition(), true);
	Math::Vector3d direction = transformed(toModel, getAxis(_light, 2), false);
	direction.normalize();
	for (uint i = 0; i < part.mesh->positions.size(); i++) {
		if (!_isLightDirectional) {
			direction = position - part.mesh->positions[i];
			direction.normalize();
		}
		amounts.push_back(MAX<float>(Math::Vector3d::dotProduct(part.mesh->normals[i], direction), 0));
	}
	return true;
}

// Without light, the texture is all what is seen
void W3DRenderer::useImage(const Common::Array<byte> &pixels, int width, int height, bool isSmooth) {
	TGLuint id;
	tglGenTextures(1, &id);
	_images.push_back(id);
	tglEnable(TGL_TEXTURE_2D);
	tglBindTexture(TGL_TEXTURE_2D, id);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MIN_FILTER, isSmooth ? TGL_LINEAR : TGL_NEAREST);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MAG_FILTER, isSmooth ? TGL_LINEAR : TGL_NEAREST);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_WRAP_S, height > 1 ? TGL_REPEAT : TGL_CLAMP_TO_EDGE);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_WRAP_T, TGL_CLAMP_TO_EDGE);
	tglPixelStorei(TGL_UNPACK_ALIGNMENT, 1);
	tglTexImage2D(TGL_TEXTURE_2D, 0, TGL_RGBA, width, height, 0, TGL_RGBA, TGL_UNSIGNED_BYTE, pixels.data());
	tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, TGL_REPLACE);
	tglEnableClientState(TGL_TEXTURE_COORD_ARRAY);
	tglDisable(TGL_LIGHTING);
}

static Math::Vector3d getProduct(const Math::Vector3d &a, const Math::Vector4d &b) {
	return Math::Vector3d(a.x() * b.x(), a.y() * b.y(), a.z() * b.z());
}

static Math::Vector3d clipColor(const Math::Vector3d &color) {
	return Math::Vector3d(CLIP<float>(color.x(), 0, 1), CLIP<float>(color.y(), 0, 1), CLIP<float>(color.z(), 0, 1));
}

void W3DRenderer::drawPainted(const Part &part, const W3DPainter &painter, const W3DMaterial &material) {
	Common::Array<float> amounts;
	if (!getLight(part, amounts))
		return;
	Common::Array<Math::Vector2d> coords;
	for (auto &it : amounts)
		coords.push_back(Math::Vector2d(it, 0));

	const Math::Vector3d ambient = getProduct(_ambient, material.ambient);
	const Math::Vector3d bright = clipColor((ambient + getProduct(_lightColor, material.diffuse)) * painter.highlightStrength);
	const Math::Vector3d middle = clipColor(ambient), dark = clipColor(middle * painter.shadowStrength);
	const int shadows = painter.shadowPercentage * painter.colorSteps / 100, highlights = painter.highlightPercentage * painter.colorSteps / 100;

	Common::Array<byte> pixels;
	for (int i = 0; i < painter.colorSteps; i++) {
		Math::Vector3d color = middle;
		if (painter.style == W3DPainter::kBlackAndWhite)
			color = i < shadows ? Math::Vector3d(0, 0, 0) : Math::Vector3d(1, 1, 1);
		else if (painter.style == W3DPainter::kGradient)
			color = i ? dark + (bright - dark) * ((i + 1) / (float)painter.colorSteps) : dark;
		else if (i >= painter.colorSteps - highlights)
			color = bright;
		else if (i < shadows)
			color = dark;
		for (int j = 0; j < 3; j++)
			pixels.push_back(color.getValue(j) * 255);
		pixels.push_back(255);
	}

	useImage(pixels, painter.colorSteps, 1, false);
	tglTexCoordPointer(2, TGL_FLOAT, sizeof(Math::Vector2d), coords.data());
	drawFaces(*part.mesh, false, TGL_ONE, TGL_ZERO);
	tglEnable(TGL_LIGHTING);
}

// Lines or dots on the screen, which are larger where there is more light
void W3DRenderer::drawHatched(const Part &part, const Math::Matrix4 &view, const W3DMaterial &material) {
	Common::Array<float> amounts;
	if (!getLight(part, amounts))
		return;
	const W3DShader &shader = *part.shader;
	const bool isEngraver = !strcmp(shader.type, "engraver");
	const float angle = isEngraver ? Math::deg2rad(shader.rotation) : 0;
	const Math::Matrix4 toScreen = _projection * view * part.transform;

	Common::Array<Math::Vector2d> coords[2];
	for (uint i = 0; i < amounts.size(); i++) {
		float bright = amounts[i] + shader.brightness / 100, offset = 0;
		if (isEngraver)
			offset = MIN<float>(MIN<float>(MAX<float>(1 - bright, -bright), 0.1f), bright);
		const Math::Vector3d &p = part.mesh->positions[i];
		const Math::Vector4d point = toScreen * Math::Vector4d(p.x(), p.y(), p.z(), 1);
		const float w = point.w() != 0 ? point.w() : 1;
		const float x = (point.x() / w + 1) / 2, y = (point.y() / w + 1) / 2;
		const float u = (x * cosf(angle) - y * sinf(angle)) * shader.density, v = (x * sinf(angle) + y * cosf(angle)) * shader.density;
		coords[0].push_back(Math::Vector2d(u + v, MIN<float>(bright - offset, 1)));
		coords[1].push_back(Math::Vector2d(u - v, MIN<float>(bright + offset, 1)));
	}

	// Each line of the texture has the color in as much of it as there is light.
	// It is drawn twice, crossed.
	const int size = 64;
	Common::Array<byte> pixels;
	uint32 seed = 1;
	for (int y = 0; y < size; y++) {
		for (int x = 0; x < size; x++) {
			seed = seed * 1664525 + 1013904223;
			const bool isColored = isEngraver ? x <= y : (int)(seed >> 26) < y + (y == size - 1);
			for (int j = 0; j < 3; j++)
				pixels.push_back(isColored ? sqrtf(CLIP<float>(material.diffuse.getValue(j), 0, 1)) * 255 : 0);
			pixels.push_back(255);
		}
	}

	useImage(pixels, size, size, false);
	for (int i = 0; i < 2; i++) {
		tglTexCoordPointer(2, TGL_FLOAT, sizeof(Math::Vector2d), coords[i].data());
		drawFaces(*part.mesh, i > 0, TGL_DST_COLOR, TGL_ZERO);
	}
	tglEnable(TGL_LIGHTING);
}

void W3DRenderer::drawLines(const Part &part, const Math::Matrix4 &view) {
	const Math::Matrix4 modelView = view * part.transform;
	Math::Matrix4 toModel = modelView;
	if (!toModel.inverse())
		return;
	const bool isDirection = _projection(3, 3) != 0;	// Without perspective
	Common::Array<uint32> lines;
	part.inker->findLines(*part.mesh, isDirection ? transformed(toModel, Math::Vector3d(0, 0, -1), false) : toModel.getPosition(), isDirection, lines);
	if (lines.empty())
		return;

	// The depths of a line and of the faces next to it are not exactly the same
	const float offset = (part.inker->useLineOffset ? part.inker->lineOffset * 1e-6f : 0) - 1e-4f;
	Math::Matrix4 projection = _projection;
	for (int col = 0; col < 4; col++)
		projection(2, col) += projection(3, col) * offset;
	tglMatrixMode(TGL_PROJECTION);
	loadMatrix(projection);
	tglMatrixMode(TGL_MODELVIEW);
	loadMatrix(modelView);

	tglDisable(TGL_LIGHTING);
	tglDisable(TGL_TEXTURE_2D);
	tglDisable(TGL_BLEND);
	tglDisableClientState(TGL_TEXTURE_COORD_ARRAY);
	const Math::Vector3d &color = part.inker->lineColor;
	tglColor4f(color.x(), color.y(), color.z(), 1);
	tglEnableClientState(TGL_VERTEX_ARRAY);
	tglVertexPointer(3, TGL_FLOAT, sizeof(Math::Vector3d), part.mesh->positions.data());
	tglDrawElements(TGL_LINES, lines.size(), TGL_UNSIGNED_INT, lines.data());
	tglEnable(TGL_LIGHTING);

	tglMatrixMode(TGL_PROJECTION);
	loadMatrix(_projection);
	tglMatrixMode(TGL_MODELVIEW);
}

// Shaders of these types never use textures
static bool isStandard(const W3DShader &shader) {
	return !strcmp(shader.type, "standard") || !strcmp(shader.type, "inker");
}

void W3DRenderer::drawPart(const W3DWorld &world, const Part &part, const Math::Matrix4 &view) {
	const W3DMesh &mesh = *part.mesh;
	if (mesh.faces.empty() || mesh.normals.size() != mesh.positions.size())
		return;

	// The usable texture layers. Those without texture coordinates of their own use the first ones.
	Common::Array<const W3DTextureLayer *> layers;
	bool hasAlpha = false;
	const bool hasColors = !mesh.colors.empty() && mesh.colors.size() == mesh.positions.size();
	for (auto &layer : part.shader->layers) {
		if (mesh.texCoords.empty() && layer.mode == kW3DModeNone)
			continue;
		const Texture &texture = getTexture(world, layer.texture);
		if (!texture.id)
			continue;
		layers.push_back(&layer);
		hasAlpha |= texture.hasAlpha;
	}

	W3DMaterial defaultMaterial;
	const W3DMaterial *material = world.getMaterial(*part.shader);
	if (!material)
		material = &defaultMaterial;

	Math::Vector4d diffuse = material->diffuse;
	if (!layers.empty() && !part.shader->useDiffuseWithTexture)
		diffuse = Math::Vector4d(1, 1, 1, 1);
	diffuse.w() = material->opacity;
	tglMaterialfv(TGL_FRONT_AND_BACK, TGL_AMBIENT, material->ambient.getData());
	tglMaterialfv(TGL_FRONT_AND_BACK, TGL_DIFFUSE, diffuse.getData());
	// Files from 3ds Max have highlights brighter than white, they are not drawn as such
	const Math::Vector4d &color = material->specular;
	const TGLfloat specular[] = { MIN<float>(color.x(), 1), MIN<float>(color.y(), 1), MIN<float>(color.z(), 1), 1 };
	const TGLfloat noSpecular[] = { 0, 0, 0, 1 };
	const bool hasSpecular = material->reflectivity > 0 && (specular[0] > 0 || specular[1] > 0 || specular[2] > 0);
	tglMaterialfv(TGL_FRONT_AND_BACK, TGL_SPECULAR, hasSpecular && layers.empty() ? specular : noSpecular);
	tglMaterialfv(TGL_FRONT_AND_BACK, TGL_EMISSION, material->emissive.getData());
	tglMaterialf(TGL_FRONT_AND_BACK, TGL_SHININESS, CLIP<float>(material->reflectivity, 0, 1) * 128);

	if (hasColors) {
		tglEnableClientState(TGL_COLOR_ARRAY);
		tglColorPointer(3, TGL_FLOAT, sizeof(Math::Vector3d), mesh.colors.data());
		tglColorMaterial(TGL_FRONT_AND_BACK, TGL_DIFFUSE);
		tglEnable(TGL_COLOR_MATERIAL);
	}

	const bool isPainted = part.inker && part.inker->isToon;
	const bool isPlain = !isPainted && isStandard(*part.shader);
	bool isTransparent = isPlain && part.shader->transparent && (material->opacity < 1 || hasAlpha);
	tglDepthMask(isTransparent ? TGL_FALSE : TGL_TRUE);

	// Back faces are lit from their own side
	tglLightModeli(TGL_LIGHT_MODEL_TWO_SIDE, part.visibility == 1 ? TGL_FALSE : TGL_TRUE);
	if (part.visibility == 3) {
		tglDisable(TGL_CULL_FACE);
	} else {
		tglEnable(TGL_CULL_FACE);
		tglCullFace(part.visibility == 1 ? TGL_BACK : TGL_FRONT);
	}

	tglShadeModel(part.shader->flat ? TGL_FLAT : TGL_SMOOTH);
	static const TGLenum polygonModes[] = { TGL_FILL, TGL_LINE, TGL_POINT };
	tglPolygonMode(TGL_FRONT_AND_BACK, polygonModes[part.shader->renderStyle]);

	const Math::Matrix4 modelView = view * part.transform;
	loadMatrix(modelView);
	tglEnableClientState(TGL_VERTEX_ARRAY);
	tglVertexPointer(3, TGL_FLOAT, sizeof(Math::Vector3d), mesh.positions.data());
	tglEnableClientState(TGL_NORMAL_ARRAY);
	tglNormalPointer(TGL_FLOAT, sizeof(Math::Vector3d), mesh.normals.data());

	if (!isPlain) {
		endColors();
		if (isPainted || !strcmp(part.shader->type, "painter"))
			drawPainted(part, isPainted ? part.inker->painter : part.shader->painter, *material);
		else
			drawHatched(part, view, *material);
		return;
	}

	// TinyGL has a single texture unit. The first layer is drawn together with
	// the light if possible, and the others on top.
	bool isFirstOnTop = !layers.empty() && (layers[0]->blendFunction == kW3DLayerAdd || layers[0]->blendFunction == kW3DLayerBlend);
	if (layers.empty() || isFirstOnTop) {
		tglDisable(TGL_TEXTURE_2D);
		tglDisableClientState(TGL_TEXTURE_COORD_ARRAY);
		drawFaces(mesh, isTransparent, TGL_SRC_ALPHA, TGL_ONE_MINUS_SRC_ALPHA);
	}

	uint light = 0;
	for (uint i = 0; i < layers.size(); i++) {
		const W3DTextureLayer &layer = *layers[i];
		const bool isLightMap = layer.mode == kW3DModeDiffuseLight || layer.mode == kW3DModeSpecularLight;
		Common::Array<Math::Vector2d> coords;
		Common::Array<bool> isUnlit;
		if (layer.mode == kW3DModeReflection) {
			mapReflection(mesh, modelView, coords);
		} else if (isLightMap) {
			// Each one is for the next light
			if (light >= _lightTransforms.size())
				continue;
			mapLight(mesh, _lightTransforms[light++], part.transform, view, MIN<float>(material->reflectivity, 1), layer.mode == kW3DModeSpecularLight, coords, isUnlit);
		} else if (layer.mode != kW3DModeNone) {
			mapWrapped(mesh, layer, coords);
		} else {
			coords = mesh.texCoords[layer.index < mesh.texCoords.size() ? layer.index : 0];
		}
		if (coords.size() != mesh.positions.size())
			continue;
		if (!(layer.textureTransform == Math::Matrix4()))
			transformCoords(layer.textureTransform, coords, isUnlit);

		tglEnable(TGL_TEXTURE_2D);
		tglBindTexture(TGL_TEXTURE_2D, getTexture(world, layer.texture).id);
		TGLint wrap = layer.repeat && !isLightMap ? TGL_REPEAT : TGL_CLAMP_TO_EDGE;
		tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_WRAP_S, wrap);
		tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_WRAP_T, wrap);
		tglEnableClientState(TGL_TEXTURE_COORD_ARRAY);
		tglTexCoordPointer(2, TGL_FLOAT, sizeof(Math::Vector2d), coords.data());

		if (i == 0 && !isFirstOnTop) {
			tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, layer.blendFunction == kW3DLayerReplace ? TGL_REPLACE : TGL_MODULATE);
			drawFaces(mesh, isTransparent, TGL_SRC_ALPHA, TGL_ONE_MINUS_SRC_ALPHA);
			continue;
		}

		endColors();
		// Not lit again. Without TGL_LIGHTING the depth would differ slightly.
		bool isConstant = layer.blendFunction == kW3DLayerBlend && layer.blendSource == kW3DBlendConstant;
		const TGLfloat black[] = { 0, 0, 0, isConstant ? layer.blendConstant : 1 };
		const TGLfloat white[] = { 1, 1, 1, 1 };
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_AMBIENT, black);
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_DIFFUSE, black);
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_SPECULAR, black);
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_EMISSION, white);
		tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, TGL_MODULATE);
		if (layer.blendFunction == kW3DLayerMultiply)
			drawFaces(mesh, true, TGL_DST_COLOR, TGL_ZERO);
		else if (layer.blendFunction == kW3DLayerAdd)
			drawFaces(mesh, true, TGL_ONE, TGL_ONE);
		else
			drawFaces(mesh, layer.blendFunction == kW3DLayerBlend, TGL_SRC_ALPHA, TGL_ONE_MINUS_SRC_ALPHA);
	}

	endColors();

	// The highlights are not colored by the texture
	if (hasSpecular && !layers.empty() && layers[0]->blendFunction != kW3DLayerReplace) {
		tglDisable(TGL_TEXTURE_2D);
		tglDisableClientState(TGL_TEXTURE_COORD_ARRAY);
		const TGLfloat black[] = { 0, 0, 0, material->opacity };
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_AMBIENT, black);
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_DIFFUSE, black);
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_EMISSION, black);
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_SPECULAR, specular);
		drawFaces(mesh, true, isTransparent ? TGL_SRC_ALPHA : TGL_ONE, TGL_ONE);
	}
}

// Makes each square of pixels one with their average color
static Graphics::Surface *shrink(Graphics::Surface *image, int samples) {
	Graphics::Surface *result = new Graphics::Surface();
	result->create(image->w / samples, image->h / samples, image->format);
	for (int y = 0; y < result->h; y++) {
		for (int x = 0; x < result->w; x++) {
			uint sum[3] = { 0, 0, 0 };
			for (int i = 0; i < samples * samples; i++) {
				byte color[3];
				image->format.colorToRGB(image->getPixel(x * samples + i % samples, y * samples + i / samples), color[0], color[1], color[2]);
				for (int j = 0; j < 3; j++)
					sum[j] += color[j];
			}
			const uint count = samples * samples;
			result->setPixel(x, y, image->format.RGBToColor(sum[0] / count, sum[1] / count, sum[2] / count));
		}
	}
	image->free();
	delete image;
	return result;
}

Graphics::Surface *W3DRenderer::render(const W3DWorld &world, const Common::Array<W3DNode *> &cameras, int width, int height, bool isScaled, bool isAntiAliased) {
	if (width <= 0 || height <= 0 || cameras.empty())
		return nullptr;

	_samples = isAntiAliased ? 2 : 1;
	width *= _samples;
	height *= _samples;
	setSize(world, width, height);

	const Common::Rect first = cameras[0]->rect;
	Common::Array<Common::Rect> rects;
	for (auto &camera : cameras)
		rects.push_back(camera->rect);

	_overlayScale[0] = isScaled && first.width() > 0 ? (float)width / first.width() : _samples;
	_overlayScale[1] = isScaled && first.height() > 0 ? (float)height / first.height() : _samples;
	cameras[0]->rect = Common::Rect(width, height);
	if (isScaled) {
		// The first one keeps its position, and leaves the rest black
		cameras[0]->rect.translate(first.left * _samples, first.top * _samples);
		Graphics::Surface screen;
		TinyGL::getSurfaceRef(screen);
		screen.fillRect(Common::Rect(width, height), screen.format.RGBToColor(0, 0, 0));
	}
	for (uint i = 1; i < cameras.size(); i++) {
		Common::Rect &rect = cameras[i]->rect;
		rect = Common::Rect(rect.left * _overlayScale[0], rect.top * _overlayScale[1], rect.right * _overlayScale[0], rect.bottom * _overlayScale[1]);
	}

	for (uint i = 0; i < cameras.size(); i++)
		drawCamera(world, *cameras[i], i == 0);

	for (uint i = 0; i < cameras.size(); i++)
		cameras[i]->rect = rects[i];
	if (!isScaled)
		cameras[0]->rect = Common::Rect(width / _samples, height / _samples);

	Graphics::Surface *result = TinyGL::copyFromFrameBuffer(Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0));
	return _samples > 1 ? shrink(result, _samples) : result;
}

void W3DRenderer::drawParticles(const W3DWorld &world, const Part &part, const Math::Matrix4 &view) {
	const W3DParticles &particles = *part.particles;
	const Math::Matrix4 modelView = view * part.transform;

	// The directions of the squares
	Math::Vector3d right(1, 0, 0), up(0, 1, 0);
	if (!particles.faceCamera) {
		up = getAxis(modelView, 1);
		right = -getAxis(modelView, 0);
	} else if (particles.useUpVector) {
		up = particles.upVector;
		modelView.transform(&up, false);
		right = Math::Vector3d::crossProduct(up, Math::Vector3d(0, 0, 1));
	}
	if (right.getSquareMagnitude() < 1e-5f || up.getSquareMagnitude() < 1e-5f)
		return;
	right.normalize();
	up.normalize();

	float slowest = std::numeric_limits<float>::max(), fastest = 0;
	for (auto &particle : particles.particles) {
		if (particle.state != W3DParticle::kAlive)
			continue;
		const float speed = particle.velocity.getSquareMagnitude();
		slowest = MIN(slowest, speed);
		fastest = MAX(fastest, speed);
	}
	const bool isTweened = particles.startSize != particles.endSize || particles.startColor != particles.endColor;
	if (isTweened && particles.tweenBySpeed && !(fastest > slowest))
		return;	// Director does not draw them either

	const Texture &texture = getTexture(world, particles.texture);
	if (texture.id) {
		tglEnable(TGL_TEXTURE_2D);
		tglBindTexture(TGL_TEXTURE_2D, texture.id);
		tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, TGL_MODULATE);
	} else {
		tglDisable(TGL_TEXTURE_2D);
	}
	tglDisable(TGL_LIGHTING);
	tglDisable(TGL_CULL_FACE);
	tglShadeModel(TGL_FLAT);
	tglPolygonMode(TGL_FRONT_AND_BACK, TGL_FILL);
	tglDepthMask(TGL_FALSE);
	tglEnable(TGL_BLEND);
	tglBlendFunc(TGL_SRC_ALPHA, TGL_ONE_MINUS_SRC_ALPHA);

	tglLoadIdentity();
	tglBegin(TGL_QUADS);
	for (auto &particle : particles.particles) {
		if (particle.state != W3DParticle::kAlive)
			continue;
		const float amount = !isTweened ? 0 : particles.tweenBySpeed ?
			(particle.velocity.getSquareMagnitude() - slowest) / (fastest - slowest) : particle.age / particles.lifetime;
		const Math::Vector4d color = particles.startColor + (particles.endColor - particles.startColor) * amount;
		const float size = (particles.startSize + (particles.endSize - particles.startSize) * amount) / 2;
		Math::Vector3d position = particle.position;
		modelView.transform(&position, true);

		tglColor4f(color.x(), color.y(), color.z(), color.w());
		static const int corners[4][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
		for (auto &corner : corners) {
			const Math::Vector3d point = position + right * (corner[0] ? size : -size) + up * (corner[1] ? size : -size);
			tglTexCoord2f(corner[0], corner[1]);
			tglVertex3f(point.x(), point.y(), point.z());
		}
	}
	tglEnd();
	tglEnable(TGL_LIGHTING);
}

void W3DRenderer::drawOverlays(const W3DWorld &world, const W3DNode &camera, bool isBackdrop) {
	Graphics::Surface screen;
	TinyGL::getSurfaceRef(screen);

	for (auto &overlay : isBackdrop ? camera.backdrops : camera.overlays) {
		const int index = W3DWorld::find(world._textures, overlay.texture);
		if (index < 0 || overlay.scale == 0)
			continue;
		// shortcut: JPEG textures are decoded for each picture, keep them if this is too slow
		bool hasAlpha = false;
		Graphics::Surface *image = world._textures[index]->decode(hasAlpha);
		if (!image)
			continue;

		const float scale = overlay.scale, angle = Math::deg2rad(overlay.rotation);
		const float cosine = cosf(angle), sine = sinf(angle);
		// In the size the camera has on the stage
		const float centerX = overlay.pos.x - overlay.regPoint.x + image->w * scale / 2;
		const float centerY = overlay.pos.y - overlay.regPoint.y + image->h * scale / 2;
		const float radius = hypotf(image->w, image->h) * fabsf(scale) / 2;
		const Common::Rect clip = camera.rect.findIntersectingRect(Common::Rect(_width, _height));
		const int left = MAX<float>(clip.left, camera.rect.left + floorf((centerX - radius) * _overlayScale[0]));
		const int right = MIN<float>(clip.right, camera.rect.left + ceilf((centerX + radius) * _overlayScale[0]));
		const int top = MAX<float>(clip.top, camera.rect.top + floorf((centerY - radius) * _overlayScale[1]));
		const int bottom = MIN<float>(clip.bottom, camera.rect.top + ceilf((centerY + radius) * _overlayScale[1]));

		for (int y = top; y < bottom; y++) {
			for (int x = left; x < right; x++) {
				// Where the center of the pixel is in the image
				const float dx = (x + 0.5f - camera.rect.left) / _overlayScale[0] - centerX;
				const float dy = (y + 0.5f - camera.rect.top) / _overlayScale[1] - centerY;
				const float u = (dx * cosine + dy * sine) / scale + image->w / 2.0f;
				const float v = (dy * cosine - dx * sine) / scale + image->h / 2.0f;
				if (!(u >= 0 && u < image->w && v >= 0 && v < image->h))
					continue;

				byte a, r, g, b, oldR, oldG, oldB;
				image->format.colorToARGB(image->getPixel((int)u, (int)v), a, r, g, b);
				screen.format.colorToRGB(screen.getPixel(x, y), oldR, oldG, oldB);
				const float alpha = CLIP<float>((hasAlpha ? a / 255.0f : 1) * overlay.blend / 100, 0, 1);
				r = (byte)(r * alpha + oldR * (1 - alpha) + 0.5f);
				g = (byte)(g * alpha + oldG * (1 - alpha) + 0.5f);
				b = (byte)(b * alpha + oldB * (1 - alpha) + 0.5f);
				screen.setPixel(x, y, screen.format.RGBToColor(r, g, b));
			}
		}
		image->free();
		delete image;
	}
}

void W3DRenderer::drawCamera(const W3DWorld &world, const W3DNode &camera, bool isFirst) {
	Graphics::Surface screen;
	TinyGL::getSurfaceRef(screen);
	Common::Rect visible = camera.rect.findIntersectingRect(Common::Rect(_width, _height));
	if (isFirst || camera.clearAtRender)
		screen.fillRect(visible, screen.format.RGBToColor(camera.clearColor.x() * 255, camera.clearColor.y() * 255, camera.clearColor.z() * 255));

	int width = camera.rect.width(), height = camera.rect.height();
	if (visible.isEmpty())
		return;
	drawOverlays(world, camera, true);

	Math::Matrix4 view = world.getWorldTransform(camera);
	for (int col = 0; col < 3; col++) {
		Math::Vector3d axis = getAxis(view, col);
		if (axis.getMagnitude() == 0)
			return;
		axis.normalize();
		for (int row = 0; row < 3; row++)
			view(row, col) = axis.getValue(row);
	}
	view.inverse();

	float hither = MAX<float>(camera.hither, 1e-3f);
	bool hasYon = camera.yon > hither && camera.yon < 1e6f * hither;
	Math::Matrix4 projection;
	if (camera.orthographic) {
		float yon = hasYon ? camera.yon : 1e5f * hither;
		projection(0, 0) = 2 / (camera.orthoHeight * width / height);
		projection(1, 1) = 2 / camera.orthoHeight;
		projection(2, 2) = -2 / (yon - hither);
		projection(2, 3) = -(yon + hither) / (yon - hither);
	} else {
		// The angle is the vertical one. By default there is no far plane.
		float scale = 1 / tanf(Math::deg2rad(CLIP<float>(camera.fieldOfView, 0.1f, 179) / 2));
		projection(0, 0) = scale * height / width;
		projection(1, 1) = scale;
		projection(2, 2) = hasYon ? -(camera.yon + hither) / (camera.yon - hither) : -1;
		projection(2, 3) = hasYon ? -2 * camera.yon * hither / (camera.yon - hither) : -2 * hither;
		projection(3, 2) = -1;
		projection(3, 3) = 0;
	}

	tglViewport(camera.rect.left, _height - camera.rect.bottom, width, height);
	// Nothing may be drawn outside of the screen
	tglScissor(visible.left, _height - visible.bottom, visible.width(), visible.height());
	if (visible == camera.rect)
		tglDisable(TGL_SCISSOR_TEST);
	else
		tglEnable(TGL_SCISSOR_TEST);
	tglDepthMask(TGL_TRUE);
	tglClear(TGL_DEPTH_BUFFER_BIT);
	tglEnable(TGL_DEPTH_TEST);
	tglDepthFunc(TGL_LEQUAL);
	tglEnable(TGL_NORMALIZE);
	tglEnable(TGL_LIGHTING);
	tglLightModeli(TGL_LIGHT_MODEL_LOCAL_VIEWER, TGL_TRUE);
	tglFrontFace(TGL_CCW);

	tglMatrixMode(TGL_PROJECTION);
	_projection = projection;
	loadMatrix(projection);
	tglMatrixMode(TGL_MODELVIEW);
	loadMatrix(view);
	const Common::SharedPtr<W3DNode> root = world.getRootNode(camera);
	setLights(world, root.get());

	if (camera.fogEnabled) {
		static const TGLint modes[] = { TGL_LINEAR, TGL_EXP, TGL_EXP2 };
		tglHint(TGL_FOG_HINT, TGL_FASTEST);	// The depth counts, not the distance
		tglFogi(TGL_FOG_MODE, modes[camera.fogMode]);
		tglFogf(TGL_FOG_START, camera.fogNear);
		tglFogf(TGL_FOG_END, camera.fogFar);
		// 1 % is left at fogFar
		const float amount = logf(100);
		tglFogf(TGL_FOG_DENSITY, camera.fogFar > 0 ? (camera.fogMode == kW3DFogExponential2 ? sqrtf(amount) : amount) / camera.fogFar : 0);
		_fogColor = camera.fogColor;
		const TGLfloat color[] = { _fogColor.x(), _fogColor.y(), _fogColor.z(), 1 };
		tglFogfv(TGL_FOG_COLOR, color);
		tglEnable(TGL_FOG);
	} else {
		tglDisable(TGL_FOG);
	}

	Common::Array<Part> opaque, transparent;
	W3DWorld::List<W3DMesh> changedMeshes;
	for (auto &node : world._nodes) {
		if (node->type != kW3DNodeModel || !(node->visibility & 3) || !root || !world.isAncestor(*root, *node))
			continue;

		int index = W3DWorld::find(world._modelResources, node->resource);
		if (index < 0)
			continue;
		W3DModelResource &model = *world._modelResources[index];

		Part part;
		part.visibility = node->visibility & 3;
		part.transform = world.getWorldTransform(*node);
		model.updateBounds();
		Math::Vector3d center = model.boundingCenter;
		(view * part.transform).transform(&center, true);
		part.distance = -center.z();
		if (model.type == kW3DResourceParticle) {
			part.particles = &model.particles;
			transparent.push_back(part);
			continue;
		}

		W3DLod &lod = node->hasLod ? node->lod : model.lod;
		if (lod.isAuto && model.maxResolution) {
			const float distance = (part.transform.getPosition() - world.getWorldTransform(camera).getPosition()).getMagnitude();
			const float size = camera.orthographic ? 500 / camera.orthoHeight : 2000 / (distance * camera.fieldOfView);
			const float level = world.getRadius(*node) * height / _samples * lod.bias * size / model.maxResolution;
			lod.level = level < 1 ? level : 1;
		}
		const uint32 resolution = lod.level * model.maxResolution;

		Common::Array<const W3DMesh *> meshes;
		for (auto &it : model.meshes) {
			const bool hasBones = node->bonesPlayer.attached && !it.weights.empty();
			if (!hasBones && resolution >= model.maxResolution) {
				meshes.push_back(&it);
				continue;
			}
			Common::SharedPtr<W3DMesh> mesh(new W3DMesh());
			mesh->positions = it.positions;
			mesh->normals = it.normals;
			mesh->texCoords = it.texCoords;
			mesh->colors = it.colors;
			mesh->faces = resolution < model.maxResolution ? it.getFaces(resolution) : it.faces;
			if (hasBones)
				node->bonesPlayer.deform(*mesh, it.weights);
			changedMeshes.push_back(mesh);
			meshes.push_back(mesh.get());
		}
		if (node->subdivision.attached && node->subdivision.enabled) {
			const Common::Array<W3DMesh> &divided = node->subdivision.subdivide(meshes);
			for (uint i = 0; i < meshes.size(); i++)
				meshes[i] = &divided[i];
		}

		part.inker = node->inker.attached ? &node->inker : nullptr;
		for (uint i = 0; i < meshes.size(); i++) {
			int shader = W3DWorld::find(world._shaders, i < node->shaders.size() ? node->shaders[i] : Common::String("DefaultShader"));
			if (shader < 0)
				continue;
			part.mesh = meshes[i];
			part.shader = world._shaders[shader].get();

			const W3DMaterial *material = world.getMaterial(*part.shader);
			bool isTransparent = material && material->opacity < 1;
			for (auto &layer : part.shader->layers)
				isTransparent |= getTexture(world, layer.texture).hasAlpha;
			const bool isPlain = isStandard(*part.shader) && !(part.inker && part.inker->isToon);
			(isTransparent && isPlain && part.shader->transparent ? transparent : opaque).push_back(part);
		}
	}

	for (auto &part : opaque) {
		drawPart(world, part, view);
		if (part.inker)
			drawLines(part, view);
	}
	Common::sort(transparent.begin(), transparent.end());
	for (auto &part : transparent) {
		if (part.particles)
			drawParticles(world, part, view);
		else
			drawPart(world, part, view);
		if (part.inker)
			drawLines(part, view);
	}

	TinyGL::presentBuffer();
	if (!_images.empty())
		tglDeleteTextures(_images.size(), _images.data());
	_images.clear();

	drawOverlays(world, camera, false);
}

#endif

} // End of namespace Director
