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
#include "common/compression/deflate.h"
#include "common/memstream.h"
#include "common/textconsole.h"

#include "graphics/opengl/system_headers.h"
#include "graphics/surface.h"

#include "image/jpeg.h"

#include "director/w3d/w3drenderer_opengl.h"
#include "director/w3d/w3drenderer_tinygl.h"

namespace Director {

static Graphics::Surface *decodeJPEG(const Common::Array<byte> &data, const Graphics::PixelFormat &format) {
	Common::MemoryReadStream stream(data.data(), data.size());
	Image::JPEGDecoder decoder;
	if (!decoder.loadStream(stream) || !decoder.getSurface())
		return nullptr;
	return decoder.getSurface()->convertTo(format);
}

// Alpha without losses, the lowest row first: width, height, for packed rows
// also their size, and the rows
static Graphics::Surface *decodeRows(byte type, const Common::Array<byte> &data, const Graphics::PixelFormat &format) {
	const uint32 headerSize = type == kW3DTextureZlib8 ? 12 : 8;
	if (data.size() < headerSize)
		return nullptr;
	const uint32 width = READ_LE_UINT32(&data[0]), height = READ_LE_UINT32(&data[4]);
	if (!width || !height || width > 4096 || height > 4096)
		return nullptr;

	Common::Array<byte> rows(width * height);
	if (type == kW3DTextureZlib8) {
		unsigned long size = rows.size();
		if (!Common::inflateZlib(rows.data(), &size, data.data() + headerSize, data.size() - headerSize) || size != rows.size())
			return nullptr;
	} else {
		if (data.size() - headerSize < rows.size())
			return nullptr;

		memcpy(rows.data(), data.data() + headerSize, rows.size());
	}

	Graphics::Surface *result = new Graphics::Surface();
	result->create(width, height, format);
	for (uint y = 0; y < height; y++) {
		const byte *row = &rows[(height - 1 - y) * width];
		for (uint x = 0; x < width; x++)
			result->setPixel(x, y, format.RGBToColor(row[x], row[x], row[x]));
	}

	return result;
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
	scaledDown = 0;
	isRendered = false;
	lingoImage.reset();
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
	result->compressed = compressed;
	result->nearFiltering = nearFiltering;
	result->quality = quality;
	result->renderFormat = renderFormat;
	result->isImageUpdated = isImageUpdated;
	result->isRendered = isRendered;
	result->defaultFormat = defaultFormat;
	result->type = type;
	result->data = data;
	result->alphaType = alphaType;
	result->alphaData = alphaData;
	result->scaledDown = scaledDown;

	return result;
}

// shortcut: a side of 1 pixel stays, in Director it becomes 0 and the texture is damaged
void W3DTexture::scaleDown() {
	if (scaledDown < 15)
		scaledDown++;
	id = getNextTextureId();
}

static Graphics::Surface *decodeAlpha(const W3DTexture &texture, const Graphics::PixelFormat &format) {
	return texture.alphaType == kW3DTextureJpeg8 ? decodeJPEG(texture.alphaData, format) : decodeRows(texture.alphaType, texture.alphaData, format);
}

// Each pixel gets the average of a square, which becomes one pixel unless the size is kept
Graphics::Surface *W3DTexture::decode(bool &hasAlpha, bool keepsSize) const {
	Graphics::Surface *full = decodeImage(hasAlpha);
	if (!full || !scaledDown)
		return full;

	const int w = MAX(full->w >> scaledDown, 1), h = MAX(full->h >> scaledDown, 1);
	const int blockW = MAX(full->w / w, 1), blockH = MAX(full->h / h, 1);
	Graphics::Surface *result = new Graphics::Surface();
	result->create(keepsSize ? full->w : w, keepsSize ? full->h : h, full->format);

	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			uint sum[4] = { 0, 0, 0, 0 };
			for (int i = 0; i < blockW * blockH; i++) {
				byte a, r, g, b;
				full->format.colorToARGB(full->getPixel(x * blockW + i % blockW, y * blockH + i / blockW), a, r, g, b);
				sum[0] += a;
				sum[1] += r;
				sum[2] += g;
				sum[3] += b;
			}

			for (auto &it : sum)
				it /= blockW * blockH;
			const uint32 color = full->format.ARGBToColor(sum[0], sum[1], sum[2], sum[3]);
			if (keepsSize)
				result->fillRect(Common::Rect(x * blockW, y * blockH, x == w - 1 ? full->w : (x + 1) * blockW, y == h - 1 ? full->h : (y + 1) * blockH), color);
			else
				result->setPixel(x, y, color);
		}
	}

	full->free();
	delete full;

	return result;
}

Graphics::Surface *W3DTexture::decodeImage(bool &hasAlpha) const {
	const Graphics::PixelFormat format = Graphics::PixelFormat::createFormatRGBA32();
	const Common::String &usedFormat = renderFormat.equalsIgnoreCase("default") ? defaultFormat : renderFormat;
	hasAlpha = false;

	if (image) {
		Graphics::Surface *copy = new Graphics::Surface();
		copy->copyFrom(*image);
		if (!isRendered)	// These have none
			reduceAlpha(*copy, usedFormat, hasAlpha);
		return copy;
	}

	Graphics::Surface *result = nullptr;
	switch (type) {
	case kW3DTextureJpeg24:
		result = decodeJPEG(data, format);
		break;

	case kW3DTextureRaw24:
	case kW3DTextureRaw32:
		// The original doesn't show them either
		warning("W3DTexture::decode(): Texture '%s' has uncompressed colors, it is not shown", name.c_str());
		return nullptr;

	case kW3DTextureDeclaration:
		// Only announced. A grey one, which has just the channel of alpha, is white
		if (!alphaType || data.size() < 9 || data[8] != 1)
			return nullptr;

		result = decodeAlpha(*this, format);
		if (result)
			result->fillRect(Common::Rect(result->w, result->h), format.RGBToColor(255, 255, 255));
		break;

	case 0:
		return nullptr;

	default:
		warning("W3DTexture::decode(): Texture '%s' has the unknown format %d", name.c_str(), type);
		return nullptr;
	}

	if (!result) {
		warning("W3DTexture::decode(): Texture '%s' is damaged", name.c_str());
		return nullptr;
	}

	if (alphaType && type == kW3DTextureJpeg24) {
		Graphics::Surface *alpha = decodeAlpha(*this, format);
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
		} else {
			warning("W3DTexture::decode(): The alpha channel of texture '%s' is damaged or has another size", name.c_str());
		}

		if (alpha) {
			alpha->free();
			delete alpha;
		}
	}

	return result;
}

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

void W3DRenderer::getColumns(const Math::Matrix4 &matrix, float *columns) {
	for (int col = 0; col < 4; col++)
		for (int row = 0; row < 4; row++)
			columns[col * 4 + row] = matrix(row, col);
}

float W3DRenderer::getFogDensity(const W3DNode &camera) {
	// 1 % is left at fogFar
	const float amount = logf(100);
	return camera.fogFar > 0 ? (camera.fogMode == kW3DFogExponential2 ? sqrtf(amount) : amount) / camera.fogFar : 0;
}

void W3DRenderer::deleteTextures() {
	for (auto &it : _textures) {
		if (it._value.id)
			deleteTexture(it._value.id);
	}
	_textures.clear();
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

W3DRenderer *W3DRenderer::create(bool useOpenGL) {
	if (useOpenGL) {
#if defined(USE_OPENGL_GAME) && !USE_FORCED_GLES && !USE_FORCED_GLES2
		if (W3DRendererOpenGL::isAvailable())
			return new W3DRendererOpenGL();
#endif
		warning("W3DRenderer::create(): The graphics mode has no usable OpenGL");
	}
#ifdef USE_TINYGL
	return new W3DRendererTinyGL();
#else
	warning("W3DRenderer::create(): This build has no TinyGL");

	return nullptr;
#endif
}

static bool isNormalMapped(const W3DShader &shader) {
	return !strcmp(shader.type, "normalMap") || !strcmp(shader.type, "parallaxMap");
}

static const uint kSmallFaces = 40000;

uint W3DRenderer::getFaceCount(const W3DWorld &world) {
	uint faces = 0;
	for (auto &shader : world._shaders) {
		if (isNormalMapped(*shader)) {
			faces += kSmallFaces;
			break;
		}
	}

	for (auto &model : world._modelResources) {
		for (auto &mesh : model->meshes)
			faces += mesh.faces.size();
		faces += model->particles.particles.size() * 2;
	}

	for (auto &node : world._nodes) {
		const W3DModelResource *model = world.getModelResource(*node);
		if (!model || !model->subdivision.attached)
			continue;

		uint count = 0;
		for (auto &mesh : model->meshes)
			count += mesh.faces.size();
		faces += count << (2 * model->subdivision.getLevels(count));
	}

	return faces;
}

W3DRenderer::Texture &W3DRenderer::getTexture(const W3DWorld &world, const Common::String &name) {
	Texture &result = _textures[name];
	int index = W3DWorld::find(world._textures, name);
	uint32 source = index >= 0 ? world._textures[index]->id : 0;
	const bool isSmooth = index >= 0 && world._textures[index]->nearFiltering;
	if (result.source == source && result.isSmooth == isSmooth)
		return result;

	// Not used before, or another one has got this name
	if (result.id)
		deleteTexture(result.id);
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

	result.id = createTexture((const byte *)image->getPixels(), image->w, image->h, isSmooth);
	image->free();
	delete image;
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

void W3DRenderer::findLights(const W3DWorld &world, const W3DNode *root) {
	Math::Vector3d ambient;
	bool hasOtherLight = false;	// Than ambient ones
	Common::Array<Light> &lights = _lights;
	lights.clear();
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

		Light used;
		used.color = light.color;

		// Lights shine along their negative Z axis
		used.position = isDirectional ? Math::Vector4d(direction.x(), direction.y(), direction.z(), 0) : Math::Vector4d(location.x(), location.y(), location.z(), 1);
		used.direction = -direction;
		used.attenuation = light.attenuation;
		used.hasSpecular = light.specular;
		used.angle = light.type == kW3DLightSpot ? CLIP<float>(light.spotAngle, 0, 90) : 180;
		used.exponent = light.spotDecay ? 1 : 0;
		lights.push_back(used);
	}

	_ambient = ambient;
	setLights(lights, ambient);
}

void W3DRenderer::drawFaces(DrawCall &call, W3DBlendMode blend) {
	call.blend = blend;

	// The fog may only be added once.
	// shortcut: not exact for layers which are multiplied, that needs all layers in one pass
	if (blend == kW3DDrawAdded || blend == kW3DDrawAddedAlpha)
		call.fogColor = Math::Vector3d(0, 0, 0);
	else if (blend == kW3DDrawMultiplied)
		call.fogColor = Math::Vector3d(1, 1, 1);
	else
		call.fogColor = _fogColor;

	draw(call);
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
void W3DRenderer::useImage(DrawCall &call, const Common::Array<byte> &pixels, int width, int height) {
	call.texture = createTexture(pixels.data(), width, height, false);
	_images.push_back(call.texture);
	call.isRepeatedS = height > 1;
	call.isRepeatedT = false;
	call.isReplacing = true;
	call.isLit = false;
}

static Math::Vector3d getProduct(const Math::Vector3d &a, const Math::Vector4d &b) {
	return Math::Vector3d(a.x() * b.x(), a.y() * b.y(), a.z() * b.z());
}

static Math::Vector3d clipColor(const Math::Vector3d &color) {
	return Math::Vector3d(CLIP<float>(color.x(), 0, 1), CLIP<float>(color.y(), 0, 1), CLIP<float>(color.z(), 0, 1));
}

void W3DRenderer::drawPainted(DrawCall &call, const Part &part, const W3DPainter &painter, const W3DMaterial &material) {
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

	useImage(call, pixels, painter.colorSteps, 1);
	call.coords = coords.data();
	drawFaces(call, kW3DDrawOpaque);
}

// Lines or dots on the screen, which are larger where there is more light
void W3DRenderer::drawHatched(DrawCall &call, const Part &part, const Math::Matrix4 &view, const W3DMaterial &material) {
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

	useImage(call, pixels, size, size);
	for (int i = 0; i < 2; i++) {
		call.coords = coords[i].data();
		drawFaces(call, i > 0 ? kW3DDrawMultiplied : kW3DDrawOpaque);
	}
}

bool W3DRenderer::getCoords(const W3DMesh &mesh, const W3DTextureLayer &layer, const Math::Matrix4 &modelView, Common::Array<Math::Vector2d> &coords) const {
	if (layer.mode == kW3DModeReflection)
		mapReflection(mesh, modelView, coords);
	else if (layer.mode != kW3DModeNone)
		mapWrapped(mesh, layer, coords);
	else if (!mesh.texCoords.empty())
		coords = mesh.texCoords[layer.index < mesh.texCoords.size() ? layer.index : 0];
	return coords.size() == mesh.positions.size();
}

// Reads the colors of a layer
struct W3DRenderer::Sampler {
	const W3DTextureLayer *layer = nullptr;
	const Graphics::Surface *image = nullptr;
	bool isSmooth = false;
	Common::Array<Math::Vector2d> coords;

	Math::Vector3d getTexel(int x, int y) const {
		x = layer->repeatU ? ((x % image->w) + image->w) % image->w : CLIP<int>(x, 0, image->w - 1);
		y = layer->repeatV ? ((y % image->h) + image->h) % image->h : CLIP<int>(y, 0, image->h - 1);
		byte r, g, b;
		image->format.colorToRGB(image->getPixel(x, y), r, g, b);
		return Math::Vector3d(r, g, b) / 255;
	}

	Math::Vector3d getColor(const uint32 *vertices, const float *weights) const {
		float u = 0, v = 0;
		for (int i = 0; i < 3; i++) {
			u += coords[vertices[i]].getX() * weights[i];
			v += coords[vertices[i]].getY() * weights[i];
		}

		u *= image->w;
		v *= image->h;
		if (!isSmooth)
			return getTexel(floorf(u), floorf(v));

		const int x = floorf(u - 0.5f), y = floorf(v - 0.5f);
		const float right = u - 0.5f - x, up = v - 0.5f - y;

		return (getTexel(x, y) * (1 - right) + getTexel(x + 1, y) * right) * (1 - up) + (getTexel(x, y + 1) * (1 - right) + getTexel(x + 1, y + 1) * right) * up;
	}
};

static Math::Vector3d interpolate(const Common::Array<Math::Vector3d> &values, const uint32 *vertices, const float *weights) {
	return values[vertices[0]] * weights[0] + values[vertices[1]] * weights[1] + values[vertices[2]] * weights[2];
}

static Math::Vector3d normalized(Math::Vector3d v) {
	v.normalize();
	return v;
}

// The layers are the normal map, the picture, the color of the highlights, and
// up to three which are blended with the picture. Ambient lights and the blend
// of the shader have no effect. The heights for #parallaxMap would be layer 7,
// but Director ignores them here.
// The colors are calculated for the corners of small faces.
// shortcut: these are larger than some pixels if there are too many of them, textures look blurred then
void W3DRenderer::drawNormalMapped(DrawCall &call, const W3DWorld &world, const Part &part, const Math::Matrix4 &view, const W3DMaterial &material) {
	const W3DMesh &mesh = *part.mesh;
	Sampler samplers[6];
	for (auto &layer : part.shader->layers) {
		if (layer.index >= ARRAYSIZE(samplers))
			continue;

		Sampler &sampler = samplers[layer.index];
		Texture &texture = getTexture(world, layer.texture);
		if (!texture.id || !getCoords(mesh, layer, call.modelView, sampler.coords))
			continue;

		if (!texture.image) {
			bool hasAlpha;
			texture.image = Common::SharedPtr<Graphics::Surface>(world._textures[W3DWorld::find(world._textures, layer.texture)]->decode(hasAlpha), Graphics::SurfaceDeleter());
			texture.image->flipVertical(Common::Rect(texture.image->w, texture.image->h));
		}

		if (!(layer.textureTransform == Math::Matrix4()))
			transformCoords(layer.textureTransform, sampler.coords, Common::Array<bool>());
		sampler.layer = &layer;
		sampler.image = texture.image.get();
		sampler.isSmooth = texture.isSmooth;
	}

	const Sampler &normalMap = samplers[0];

	// The directions of the normal map at each vertex
	const uint count = mesh.positions.size();
	Common::Array<Math::Vector3d> tangents(count), binormals(count);

	for (uint i = 0; normalMap.image && i < mesh.faces.size(); i++) {
		const uint32 *v = mesh.faces[i].vertices;
		const Math::Vector3d a = mesh.positions[v[1]] - mesh.positions[v[0]], b = mesh.positions[v[2]] - mesh.positions[v[0]];
		const Math::Vector2d s = normalMap.coords[v[1]] - normalMap.coords[v[0]], t = normalMap.coords[v[2]] - normalMap.coords[v[0]];
		const float area = s.getX() * t.getY() - t.getX() * s.getY();
		if (area == 0)
			continue;

		const Math::Vector3d tangent = normalized((a * t.getY() - b * s.getY()) / area), binormal = normalized((b * s.getX() - a * t.getX()) / area);
		for (int j = 0; j < 3; j++) {
			tangents[v[j]] += tangent;
			binormals[v[j]] += binormal;
		}
	}

	// Like Director does it, some of the vectors are only exact at the vertices
	Math::Matrix4 toWorld = view;
	toWorld.inverse();

	const Math::Vector3d eye = toWorld.getPosition();
	Common::Array<Math::Vector3d> eyeDirections(count);
	Common::Array<Common::Array<Math::Vector3d> > lightDirections(_lights.size()), halfAngles(_lights.size());
	Common::Array<Common::Array<float> > amounts(_lights.size());

	for (uint i = 0; i < count; i++) {
		const Math::Vector3d position = transformed(part.transform, mesh.positions[i], true);
		const Math::Vector3d axes[] = { normalized(transformed(part.transform, tangents[i], false)), normalized(transformed(part.transform, binormals[i], false)), normalized(transformed(part.transform, mesh.normals[i], false)) };
		Math::Vector3d toEye = eye - position;
		eyeDirections[i] = normalized(Math::Vector3d(Math::Vector3d::dotProduct(axes[0], toEye), Math::Vector3d::dotProduct(axes[1], toEye), Math::Vector3d::dotProduct(axes[2], toEye)));

		for (uint j = 0; j < _lights.size(); j++) {
			const Light &light = _lights[j];
			Math::Vector3d toLight(light.position.x(), light.position.y(), light.position.z());
			float amount = 1;
			if (light.position.w() != 0) {
				toLight -= position;

				const float distance = toLight.getMagnitude();
				const float divisor = light.attenuation.x() + light.attenuation.y() * distance + light.attenuation.z() * distance * distance;
				amount = divisor > 0 ? MIN<float>(1 / divisor, 10) : 10;
				if (light.angle < 180) {
					const float cosine = Math::Vector3d::dotProduct(normalized(toLight), -normalized(light.direction));
					amount = cosine < cosf(Math::deg2rad(light.angle)) ? 0 : amount * powf(cosine, light.exponent);
				}
			}

			const Math::Vector3d direction = normalized(Math::Vector3d(Math::Vector3d::dotProduct(axes[0], toLight), Math::Vector3d::dotProduct(axes[1], toLight), Math::Vector3d::dotProduct(axes[2], toLight)));
			lightDirections[j].push_back(direction);
			halfAngles[j].push_back(normalized(direction + eyeDirections[i]));
			amounts[j].push_back(amount);
		}
	}

	// All faces are divided in the same way, so that there are no gaps between them
	const Math::Matrix4 toScreen = _projection * call.modelView;
	Common::Array<Math::Vector2d> points;
	for (auto &it : mesh.positions) {
		const Math::Vector4d point = toScreen * Math::Vector4d(it.x(), it.y(), it.z(), 1);
		const float w = MAX<float>(point.w(), 0.001f);
		points.push_back(Math::Vector2d(CLIP<float>(point.x() / w, -2, 2) * _width / 2, CLIP<float>(point.y() / w, -2, 2) * _height / 2));
	}

	float length = 0;
	for (auto &it : mesh.faces)
		for (int i = 0; i < 3; i++)
			length = MAX<float>(length, (points[it.vertices[i]] - points[it.vertices[(i + 1) % 3]]).getMagnitude());

	const uint limit = MAX<int>(sqrtf(_smallFaces / mesh.faces.size()), 1);
	const uint steps = part.shader->renderStyle == kW3DRenderFill ? CLIP<uint>(ceilf(length / 2), 1, limit) : 1;
	_smallFaces -= MIN<uint>(_smallFaces, mesh.faces.size() * steps * steps);

	const float exponent = CLIP<float>(material.reflectivity, 0, 1) * 64;
	Common::Array<Math::Vector3d> positions;
	Common::Array<Math::Vector4d> colors;
	Common::Array<uint32> indices;
	for (auto &face : mesh.faces) {
		const uint32 *v = face.vertices;

		for (uint row = 0; row <= steps; row++) {
			for (uint col = 0; col <= steps - row; col++) {
				if (row < steps - col) {
					const uint32 first = positions.size(), next = first + steps - row + 1;
					indices.push_back(first);
					indices.push_back(first + 1);
					indices.push_back(next);

					if (row + 1 < steps - col) {
						indices.push_back(first + 1);
						indices.push_back(next + 1);
						indices.push_back(next);
					}
				}

				const float weights[] = { 1 - (row + col) / (float)steps, col / (float)steps, row / (float)steps };
				positions.push_back(interpolate(mesh.positions, v, weights));

				Math::Vector3d base;
				if (samplers[1].image)
					base = samplers[1].getColor(v, weights);

				for (int i = 3; i < ARRAYSIZE(samplers); i++) {
					if (!samplers[i].image)
						continue;

					const Math::Vector3d color = samplers[i].getColor(v, weights);
					const W3DTextureLayer &layer = *samplers[i].layer;
					if (layer.blendFunction == kW3DLayerMultiply)
						base = Math::Vector3d(base.x() * color.x(), base.y() * color.y(), base.z() * color.z());
					else if (layer.blendFunction == kW3DLayerAdd)
						base += color;
					else
						base = layer.blendFunction == kW3DLayerBlend ? base * (1 - layer.blendConstant) + color * layer.blendConstant : color;
				}

				Math::Vector3d normal(0, 0, 1);
				if (normalMap.image)
					normal = normalized(normalMap.getColor(v, weights) * 2 - Math::Vector3d(1, 1, 1));
				const float eyeZ = interpolate(eyeDirections, v, weights).z();
				Math::Vector3d diffuse(material.ambient.x(), material.ambient.y(), material.ambient.z()), highlight;
				for (uint i = 0; i < _lights.size(); i++) {
					const float amount = amounts[i][v[0]] * weights[0] + amounts[i][v[1]] * weights[1] + amounts[i][v[2]] * weights[2];

					// Director normalizes the direction together with that of the eye
					const Math::Vector3d direction = interpolate(lightDirections[i], v, weights);
					const float size = sqrtf(Math::Vector3d::dotProduct(direction, direction) + eyeZ * eyeZ);
					if (size > 0)
						diffuse += _lights[i].color * amount * MAX<float>(Math::Vector3d::dotProduct(normal, direction) / size, 0);
					if (samplers[2].image && _lights[i].hasSpecular)
						highlight += _lights[i].color * amount * powf(MAX<float>(Math::Vector3d::dotProduct(normal, normalized(interpolate(halfAngles[i], v, weights))), 0), exponent);
				}

				if (samplers[2].image) {
					const Math::Vector3d color = samplers[2].getColor(v, weights);
					highlight = getProduct(Math::Vector3d(highlight.x() * color.x(), highlight.y() * color.y(), highlight.z() * color.z()), material.specular);
				}

				const Math::Vector3d color = clipColor(Math::Vector3d(diffuse.x() * base.x(), diffuse.y() * base.y(), diffuse.z() * base.z()) + highlight + Math::Vector3d(material.emissive.x(), material.emissive.y(), material.emissive.z()));
				colors.push_back(Math::Vector4d(color.x(), color.y(), color.z(), 1));
			}
		}
	}

	call.isLit = false;
	call.positions = positions.data();
	call.colors = colors.data();
	call.indices = indices.data();
	call.count = indices.size();
	drawFaces(call, kW3DDrawOpaque);
}

void W3DRenderer::drawLines(const Part &part, const Math::Matrix4 &view, bool isWritingDepth) {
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
	DrawCall call;
	call.projection = _projection;
	for (int col = 0; col < 4; col++)
		call.projection(2, col) += call.projection(3, col) * offset;

	call.modelView = modelView;
	call.isLines = true;
	call.positions = part.mesh->positions.data();
	call.indices = lines.data();
	call.count = lines.size();

	const Math::Vector3d &color = part.inker->lineColor;
	call.color = Math::Vector4d(color.x(), color.y(), color.z(), 1);
	call.isWritingDepth = isWritingDepth;
	drawFaces(call, kW3DDrawOpaque);
}

// Shaders of these types never use textures
static bool isStandard(const W3DShader &shader) {
	return !strcmp(shader.type, "standard") || !strcmp(shader.type, "inker");
}

// The indices of the vertices, the farthest face is the first one
static Common::Array<uint32> sortFaces(const W3DMesh &mesh, const Math::Matrix4 &modelView) {
	struct Face {
		float depth;
		uint index;
		bool operator<(const Face &other) const { return depth != other.depth ? depth < other.depth : index < other.index; }
	};

	Common::Array<Face> faces;
	for (uint i = 0; i < mesh.faces.size(); i++) {
		float depth = 0;
		for (uint vertex : mesh.faces[i].vertices) {
			const Math::Vector3d &p = mesh.positions[vertex];
			depth += modelView(2, 0) * p.x() + modelView(2, 1) * p.y() + modelView(2, 2) * p.z();
		}

		faces.push_back({ depth, i });
	}

	Common::sort(faces.begin(), faces.end());

	Common::Array<uint32> indices;
	for (auto &it : faces)
		for (uint vertex : mesh.faces[it.index].vertices)
			indices.push_back(vertex);
	return indices;
}

// Returns whether the depth was written
bool W3DRenderer::drawPart(const W3DWorld &world, const Part &part, const Math::Matrix4 &view) {
	const W3DMesh &mesh = *part.mesh;
	if (mesh.faces.empty() || mesh.normals.size() != mesh.positions.size())
		return false;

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

	DrawCall call;
	call.projection = _projection;
	call.modelView = view * part.transform;
	call.positions = mesh.positions.data();
	call.normals = mesh.normals.data();
	call.indices = &mesh.faces[0].vertices[0];
	call.count = mesh.faces.size() * 3;
	call.isLit = true;
	call.ambient = material->ambient;
	call.diffuse = diffuse;
	call.emission = material->emissive;
	call.shininess = CLIP<float>(material->reflectivity, 0, 1) * 128;

	// Files from 3ds Max have highlights brighter than white, they are not drawn as such
	const Math::Vector4d &color = material->specular;
	const Math::Vector4d black(0, 0, 0, 1), specular(MIN<float>(color.x(), 1), MIN<float>(color.y(), 1), MIN<float>(color.z(), 1), 1);
	const bool hasSpecular = material->reflectivity > 0 && (specular.x() > 0 || specular.y() > 0 || specular.z() > 0);
	call.specular = hasSpecular && layers.empty() ? specular : black;
	if (hasColors)
		call.diffuseColors = mesh.colors.data();

	const bool isPainted = part.inker && part.inker->isToon;
	const bool isPlain = !isPainted && isStandard(*part.shader);
	bool isTransparent = isPlain && part.shader->transparent && (material->opacity < 1 || hasAlpha);
	call.isWritingDepth = !isTransparent;
	call.visibility = part.visibility;
	call.isFlat = part.shader->flat;
	call.renderStyle = part.shader->renderStyle;

	if (!isPlain) {
		call.diffuseColors = nullptr;

		if (!isPainted && isNormalMapped(*part.shader))
			drawNormalMapped(call, world, part, view, *material);
		else if (isPainted || !strcmp(part.shader->type, "painter"))
			drawPainted(call, part, isPainted ? part.inker->painter : part.shader->painter, *material);
		else
			drawHatched(call, part, view, *material);

		return true;
	}

	Common::Array<uint32> sorted;
	if (isTransparent && part.shader->alphaSort) {
		sorted = sortFaces(mesh, call.modelView);
		call.indices = sorted.data();
	}

	// Only one texture is used at a time. The first layer is drawn together with
	// the light if possible, and the others on top.
	bool isFirstOnTop = !layers.empty() && (layers[0]->blendFunction == kW3DLayerAdd || layers[0]->blendFunction == kW3DLayerBlend);
	const W3DBlendMode blend = isTransparent ? kW3DDrawAlpha : kW3DDrawOpaque;
	if (layers.empty() || isFirstOnTop)
		drawFaces(call, blend);

	uint light = 0;
	for (uint i = 0; i < layers.size(); i++) {
		const W3DTextureLayer &layer = *layers[i];
		const bool isLightMap = layer.mode == kW3DModeDiffuseLight || layer.mode == kW3DModeSpecularLight;
		Common::Array<Math::Vector2d> coords;
		Common::Array<bool> isUnlit;

		if (isLightMap) {
			// Each one is for the next light
			if (light >= _lightTransforms.size())
				continue;

			mapLight(mesh, _lightTransforms[light++], part.transform, view, MIN<float>(material->reflectivity, 1), layer.mode == kW3DModeSpecularLight, coords, isUnlit);
		}

		if (isLightMap ? coords.size() != mesh.positions.size() : !getCoords(mesh, layer, call.modelView, coords))
			continue;
		if (!(layer.textureTransform == Math::Matrix4()))
			transformCoords(layer.textureTransform, coords, isUnlit);

		call.texture = getTexture(world, layer.texture).id;
		call.isRepeatedS = layer.repeatU && !isLightMap;
		call.isRepeatedT = layer.repeatV && !isLightMap;
		call.coords = coords.data();

		if (i == 0 && !isFirstOnTop) {
			call.isReplacing = layer.blendFunction == kW3DLayerReplace;
			drawFaces(call, blend);
			continue;
		}

		// Not lit again. Without light the depth would differ slightly.
		bool isConstant = layer.blendFunction == kW3DLayerBlend && layer.blendSource == kW3DBlendConstant;
		call.diffuseColors = nullptr;
		call.ambient = call.diffuse = Math::Vector4d(0, 0, 0, isConstant ? layer.blendConstant : 1);
		call.specular = black;
		call.emission = Math::Vector4d(1, 1, 1, 1);
		call.isReplacing = false;

		if (layer.blendFunction == kW3DLayerMultiply)
			drawFaces(call, kW3DDrawMultiplied);
		else if (layer.blendFunction == kW3DLayerAdd)
			drawFaces(call, kW3DDrawAdded);
		else
			drawFaces(call, layer.blendFunction == kW3DLayerBlend ? kW3DDrawAlpha : kW3DDrawOpaque);
	}

	// The highlights are not colored by the texture
	if (hasSpecular && !layers.empty() && (layers[0]->blendFunction != kW3DLayerReplace || hasHighlightsOnReplaced())) {
		call.texture = 0;
		call.diffuseColors = nullptr;
		call.ambient = call.diffuse = call.emission = Math::Vector4d(0, 0, 0, material->opacity);
		call.specular = specular;
		drawFaces(call, isTransparent ? kW3DDrawAddedAlpha : kW3DDrawAdded);
	}

	// Director draws the front of sorted faces a second time
	if (!sorted.empty() && part.visibility == 3) {
		Part front = part;
		front.visibility = 1;
		drawPart(world, front, view);
	}

	return !isTransparent;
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

Graphics::Surface *W3DRenderer::render(const Common::Array<W3DView> &views, int width, int height, bool isScaled, bool isAntiAliased) {
	if (width <= 0 || height <= 0 || views.empty())
		return nullptr;

	_samples = isAntiAliased ? 2 : 1;
	width *= _samples;
	height *= _samples;

	uint faces = 0;
	for (uint i = 0; i < views.size(); i++) {
		bool isCounted = false;
		for (uint j = 0; j < i; j++)
			isCounted |= views[j].world == views[i].world;
		if (!isCounted)
			faces += getFaceCount(*views[i].world);
	}

	if (!start(faces, width, height))
		return nullptr;

	_width = width;
	_height = height;

	const Common::Rect first = views[0].camera->rect;
	Common::Array<Common::Rect> rects;
	for (auto &view : views)
		rects.push_back(view.camera->rect);

	_overlayScale[0] = isScaled && first.width() > 0 ? (float)width / first.width() : _samples;
	_overlayScale[1] = isScaled && first.height() > 0 ? (float)height / first.height() : _samples;
	views[0].camera->rect = Common::Rect(width, height);

	if (isScaled) {
		// The first one keeps its position, and leaves the rest black
		views[0].camera->rect.translate(first.left * _samples, first.top * _samples);
		fill(Common::Rect(width, height), Math::Vector3d(0, 0, 0));
	}

	for (uint i = 1; i < views.size(); i++) {
		Common::Rect &rect = views[i].camera->rect;
		rect = Common::Rect(rect.left * _overlayScale[0], rect.top * _overlayScale[1], rect.right * _overlayScale[0], rect.bottom * _overlayScale[1]);
	}

	_smallFaces = kSmallFaces;
	for (uint i = 0; i < views.size(); i++)
		drawCamera(*views[i].world, *views[i].camera, i == 0);

	for (uint i = 0; i < views.size(); i++)
		views[i].camera->rect = rects[i];
	if (!isScaled)
		views[0].camera->rect = Common::Rect(width / _samples, height / _samples);

	Graphics::Surface *result = finish();
	return _samples > 1 ? shrink(result, _samples) : result;
}

bool W3DRenderer::renderToTexture(const W3DView &view, W3DTexture &texture) {
	const int width = texture.image ? texture.image->w : 0, height = texture.image ? texture.image->h : 0;
	if (!width || !height || !start(getFaceCount(*view.world), width, height))
		return false;

	_samples = 1;
	_smallFaces = kSmallFaces;
	_width = width;
	_height = height;

	// The camera gets the whole texture, wherever it is in the sprite
	W3DNode &camera = *view.camera;
	const Common::Rect rect = camera.rect;
	_overlayScale[0] = rect.width() > 0 ? (float)width / rect.width() : 1;
	_overlayScale[1] = rect.height() > 0 ? (float)height / rect.height() : 1;
	camera.rect = Common::Rect(width, height);

	const bool isKept = !camera.clearAtRender && texture.isRendered;
	if (isKept)
		drawPicture(*texture.image);
	drawCamera(*view.world, camera, !isKept);
	camera.rect = rect;

	Graphics::Surface *image = finish();
	if (!image)
		return false;

	const Graphics::PixelFormat format = Graphics::PixelFormat::createFormatRGBA32();
	if (image->format != format)
		image->convertToInPlace(format);
	texture.setImage(kW3DTextureRendered, image);
	texture.isRendered = true;

	return true;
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
	Common::Array<Math::Vector3d> positions;
	Common::Array<Math::Vector2d> coords;
	Common::Array<Math::Vector4d> colors;
	Common::Array<uint32> indices;
	for (auto &particle : particles.particles) {
		if (particle.state != W3DParticle::kAlive)
			continue;

		const float amount = !isTweened ? 0 : particles.tweenBySpeed ?
			(particle.velocity.getSquareMagnitude() - slowest) / (fastest - slowest) : particle.age / particles.lifetime;
		const Math::Vector4d color = particles.startColor + (particles.endColor - particles.startColor) * amount;
		const float size = (particles.startSize + (particles.endSize - particles.startSize) * amount) / 2;
		Math::Vector3d position = particle.position;
		modelView.transform(&position, true);

		static const int triangles[] = { 0, 1, 2, 0, 2, 3 };
		for (auto &it : triangles)
			indices.push_back(positions.size() + it);

		static const int corners[4][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
		for (auto &corner : corners) {
			positions.push_back(position + right * (corner[0] ? size : -size) + up * (corner[1] ? size : -size));
			coords.push_back(Math::Vector2d(corner[0], corner[1]));
			colors.push_back(color);
		}
	}

	if (indices.empty())
		return;

	DrawCall call;
	call.projection = _projection;
	call.positions = positions.data();
	call.coords = coords.data();
	call.colors = colors.data();
	call.indices = indices.data();
	call.count = indices.size();
	call.texture = texture.id;
	call.isFlat = true;
	call.isWritingDepth = false;
	static const W3DBlendMode blendModes[] = { kW3DDrawOpaque, kW3DDrawAdded, kW3DDrawMultiplied, kW3DDrawAlpha };	// As in W3DLayerBlendFunction
	drawFaces(call, blendModes[particles.blendFunction]);
}

void W3DRenderer::drawOverlays(const W3DWorld &world, const W3DNode &camera, bool isBackdrop) {
	for (auto &overlay : isBackdrop ? camera.backdrops : camera.overlays) {
		const int index = W3DWorld::find(world._textures, overlay.texture);
		if (index < 0 || overlay.scale == 0)
			continue;

		// shortcut: JPEG textures are decoded for each picture, keep them if this is too slow
		bool hasAlpha = false;
		Graphics::Surface *image = world._textures[index]->decode(hasAlpha, true);
		if (!image)
			continue;

		drawOverlay(overlay, *image, hasAlpha, camera.rect);
		image->free();
		delete image;
	}
}

void W3DRenderer::drawCamera(const W3DWorld &world, const W3DNode &camera, bool isFirst) {
	Common::Rect visible = camera.rect.findIntersectingRect(Common::Rect(_width, _height));
	if (isFirst || camera.clearAtRender)
		fill(visible, camera.clearColor);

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
		float yon = camera.yon;
		if (!hasYon) {
			yon = 1e5f * hither;
			const Common::SharedPtr<W3DNode> root = world.getRootNode(camera);
			Math::Vector3d center;
			const float radius = root ? world.getBoundingSphere(*root, center) : -1;
			view.transform(&center, true);

			if (radius >= 0 && -center.z() + 2 * radius > yon) {
				// Models far away need both planes near them, or there is not enough precision
				yon = -center.z() + 2 * radius;
				hither = MAX(hither, -center.z() - 1.2f * radius);
			}
		}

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

	_projection = projection;
	_fogColor = camera.fogColor;
	startCamera(camera, visible, view);
	const Common::SharedPtr<W3DNode> root = world.getRootNode(camera);
	findLights(world, root.get());

	Common::Array<Part> opaque, transparent;
	W3DWorld::List<W3DMesh> changedMeshes;
	for (auto &node : world._nodes) {
		if (node->type != kW3DNodeModel || !(node->visibility & 3) || !root || !world.isAncestor(*root, *node))
			continue;

		int index = W3DWorld::find(world._modelResources, node->resource, node->resourceIndex);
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

		if (model.subdivision.attached && model.subdivision.enabled) {
			const Common::Array<W3DMesh> &divided = model.subdivision.subdivide(meshes);
			for (uint i = 0; i < meshes.size(); i++)
				meshes[i] = &divided[i];
		}

		part.inker = model.inker.attached ? &model.inker : nullptr;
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
		const bool isWritingDepth = drawPart(world, part, view);
		if (part.inker)
			drawLines(part, view, isWritingDepth);
	}

	Common::sort(transparent.begin(), transparent.end());

	for (auto &part : transparent) {
		if (part.particles) {
			drawParticles(world, part, view);
			continue;
		}

		const bool isWritingDepth = drawPart(world, part, view);
		if (part.inker)
			drawLines(part, view, isWritingDepth);
	}

	finishCamera();
	for (auto &image : _images)
		deleteTexture(image);
	_images.clear();

	drawOverlays(world, camera, false);
}

} // End of namespace Director
