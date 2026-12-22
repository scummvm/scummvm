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

Graphics::Surface *W3DTexture::decode(bool &hasAlpha) const {
	const Graphics::PixelFormat format = Graphics::PixelFormat::createFormatRGBA32();
	hasAlpha = false;
	if (image) {
		Graphics::Surface *copy = new Graphics::Surface();
		copy->copyFrom(*image);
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
			hasAlpha = true;
			for (int y = 0; y < result->h; y++) {
				for (int x = 0; x < result->w; x++) {
					byte a, r, g, b;
					format.colorToRGB(alpha->getPixel(x, y), a, g, b);
					format.colorToRGB(result->getPixel(x, y), r, g, b);
					result->setPixel(x, y, format.ARGBToColor(a, r, g, b));
				}
			}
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

Graphics::Surface *W3DRenderer::render(const W3DWorld &world, const Common::Array<W3DNode *> &cameras, int width, int height) {
	warning("W3DRenderer::render(): This build has no TinyGL");
	return nullptr;
}

#else

static const int kTextureSize = 256;

// How a texture layer is combined with what is below it
enum {
	kLayerReplace = 0,
	kLayerAdd = 1,
	kLayerMultiply = 2,
	kLayerBlend = 3
};

enum {
	kBlendAlpha = 0,
	kBlendConstant = 1
};

// Where the texture coordinates come from
enum {
	kModeNone = 0,		// The mesh
	kModeReflection = 4
};

// The part of a model which has the same shader
struct W3DRenderer::Part {
	const W3DParticles *particles = nullptr;	// Instead of a mesh and a shader
	const W3DMesh *mesh = nullptr;
	const W3DShader *shader = nullptr;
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
	if (result.source == source)
		return result;

	// Not used before, or another one has got this name
	if (result.id)
		tglDeleteTextures(1, &result.id);
	result = Texture();
	result.source = source;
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
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MIN_FILTER, texture.isSmooth ? TGL_LINEAR : TGL_NEAREST);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MAG_FILTER, texture.isSmooth ? TGL_LINEAR : TGL_NEAREST);
	tglPixelStorei(TGL_UNPACK_ALIGNMENT, 1);
	tglTexImage2D(TGL_TEXTURE_2D, 0, TGL_RGBA, image->w, image->h, 0, TGL_RGBA, TGL_UNSIGNED_BYTE, image->getPixels());
	image->free();
	delete image;

	result.id = id;
	return result;
}

// The view matrix has to be active
void W3DRenderer::setLights(const W3DWorld &world) {
	Math::Vector3d ambient;
	int count = 0;

	for (auto &node : world._nodes) {
		if (node->type != kW3DNodeLight || !world.isInWorld(*node))
			continue;

		int index = W3DWorld::find(world._lights, node->resource);
		if (index < 0)
			continue;

		const W3DLight &light = *world._lights[index];
		if (!light.enabled)
			continue;
		if (light.type == kW3DLightAmbient) {
			ambient += light.color;
			continue;
		}
		if (count == 32)	// The limit of TinyGL
			continue;

		TGLenum id = TGL_LIGHT0 + count++;
		Math::Matrix4 transform = world.getWorldTransform(*node);
		Math::Vector3d direction = getAxis(transform, 2);
		Math::Vector3d location = transform.getPosition();
		bool isDirectional = light.type == kW3DLightDirectional;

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

	const TGLfloat color[] = { ambient.x(), ambient.y(), ambient.z(), 1 };
	tglLightModelfv(TGL_LIGHT_MODEL_AMBIENT, color);
}

static void drawFaces(const W3DMesh &mesh, bool blend, TGLenum source, TGLenum destination) {
	if (blend) {
		tglEnable(TGL_BLEND);
		tglBlendFunc(source, destination);
	} else {
		tglDisable(TGL_BLEND);
	}
	tglDrawElements(TGL_TRIANGLES, mesh.faces.size() * 3, TGL_UNSIGNED_INT, mesh.faces.data());
}

void W3DRenderer::drawPart(const W3DWorld &world, const Part &part, const Math::Matrix4 &view) {
	const W3DMesh &mesh = *part.mesh;
	if (mesh.faces.empty() || mesh.normals.size() != mesh.positions.size())
		return;

	// The usable texture layers. Those without texture coordinates of their own use the first ones.
	Common::Array<const W3DTextureLayer *> layers;
	bool hasAlpha = false;
	for (auto &layer : part.shader->layers) {
		if (mesh.texCoords.empty() && layer.mode != kModeReflection)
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
	tglMaterialfv(TGL_FRONT_AND_BACK, TGL_SPECULAR, material->reflectivity > 0 ? specular : noSpecular);
	tglMaterialfv(TGL_FRONT_AND_BACK, TGL_EMISSION, material->emissive.getData());
	tglMaterialf(TGL_FRONT_AND_BACK, TGL_SHININESS, CLIP<float>(material->reflectivity, 0, 1) * 128);

	bool isTransparent = part.shader->transparent && (material->opacity < 1 || hasAlpha);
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

	// TinyGL has a single texture unit. The first layer is drawn together with
	// the light if possible, and the others on top.
	bool isFirstOnTop = !layers.empty() && (layers[0]->blendFunction == kLayerAdd || layers[0]->blendFunction == kLayerBlend);
	if (layers.empty() || isFirstOnTop) {
		tglDisable(TGL_TEXTURE_2D);
		tglDisableClientState(TGL_TEXTURE_COORD_ARRAY);
		drawFaces(mesh, isTransparent, TGL_SRC_ALPHA, TGL_ONE_MINUS_SRC_ALPHA);
	}

	Common::Array<Math::Vector2d> reflection;
	for (uint i = 0; i < layers.size(); i++) {
		const W3DTextureLayer &layer = *layers[i];
		const Common::Array<Math::Vector2d> *coords = &reflection;
		// shortcut: other modes use the coordinates of the mesh, and texture
		// transforms are ignored, until there is a movie which needs them
		if (layer.mode == kModeReflection)
			mapReflection(mesh, modelView, reflection);
		else
			coords = &mesh.texCoords[layer.index < mesh.texCoords.size() ? layer.index : 0];
		if (coords->size() != mesh.positions.size())
			continue;

		tglEnable(TGL_TEXTURE_2D);
		tglBindTexture(TGL_TEXTURE_2D, getTexture(world, layer.texture).id);
		TGLint wrap = layer.repeat ? TGL_REPEAT : TGL_CLAMP_TO_EDGE;
		tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_WRAP_S, wrap);
		tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_WRAP_T, wrap);
		tglEnableClientState(TGL_TEXTURE_COORD_ARRAY);
		tglTexCoordPointer(2, TGL_FLOAT, sizeof(Math::Vector2d), coords->data());

		if (i == 0 && !isFirstOnTop) {
			tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, layer.blendFunction == kLayerReplace ? TGL_REPLACE : TGL_MODULATE);
			drawFaces(mesh, isTransparent, TGL_SRC_ALPHA, TGL_ONE_MINUS_SRC_ALPHA);
			continue;
		}

		// Not lit again. Without TGL_LIGHTING the depth would differ slightly.
		bool isConstant = layer.blendFunction == kLayerBlend && layer.blendSource == kBlendConstant;
		const TGLfloat black[] = { 0, 0, 0, isConstant ? layer.blendConstant : 1 };
		const TGLfloat white[] = { 1, 1, 1, 1 };
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_AMBIENT, black);
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_DIFFUSE, black);
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_SPECULAR, black);
		tglMaterialfv(TGL_FRONT_AND_BACK, TGL_EMISSION, white);
		tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, TGL_MODULATE);
		if (layer.blendFunction == kLayerMultiply)
			drawFaces(mesh, true, TGL_DST_COLOR, TGL_ZERO);
		else if (layer.blendFunction == kLayerAdd)
			drawFaces(mesh, true, TGL_ONE, TGL_ONE);
		else
			drawFaces(mesh, layer.blendFunction == kLayerBlend, TGL_SRC_ALPHA, TGL_ONE_MINUS_SRC_ALPHA);
	}
}

Graphics::Surface *W3DRenderer::render(const W3DWorld &world, const Common::Array<W3DNode *> &cameras, int width, int height) {
	if (width <= 0 || height <= 0 || cameras.empty())
		return nullptr;

	setSize(world, width, height);

	cameras[0]->rect = Common::Rect(width, height);
	for (uint i = 0; i < cameras.size(); i++)
		drawCamera(world, *cameras[i], i == 0);

	return TinyGL::copyFromFrameBuffer(Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0));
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

void W3DRenderer::drawCamera(const W3DWorld &world, const W3DNode &camera, bool isFirst) {
	Graphics::Surface screen;
	TinyGL::getSurfaceRef(screen);
	Common::Rect visible = camera.rect.findIntersectingRect(Common::Rect(_width, _height));
	if (isFirst || camera.clearAtRender)
		screen.fillRect(visible, screen.format.RGBToColor(camera.clearColor.x() * 255, camera.clearColor.y() * 255, camera.clearColor.z() * 255));

	int width = camera.rect.width(), height = camera.rect.height();
	if (visible.isEmpty())
		return;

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
	loadMatrix(projection);
	tglMatrixMode(TGL_MODELVIEW);
	loadMatrix(view);
	setLights(world);

	Common::Array<Part> opaque, transparent;
	W3DWorld::List<W3DMesh> changedMeshes;
	for (auto &node : world._nodes) {
		if (node->type != kW3DNodeModel || !(node->visibility & 3) || !world.isInWorld(*node))
			continue;

		int index = W3DWorld::find(world._modelResources, node->resource);
		if (index < 0)
			continue;
		W3DModelResource &model = *world._modelResources[index];

		Part part;
		part.visibility = node->visibility & 3;
		part.transform = world.getWorldTransform(*node);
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
			const float level = world.getRadius(*node) * height * lod.bias * size / model.maxResolution;
			lod.level = level < 1 ? level : 1;
		}
		const uint32 resolution = lod.level * model.maxResolution;

		for (uint i = 0; i < model.meshes.size(); i++) {
			int shader = W3DWorld::find(world._shaders, i < node->shaders.size() ? node->shaders[i] : Common::String("DefaultShader"));
			if (shader < 0)
				continue;
			part.mesh = &model.meshes[i];
			const bool hasBones = node->bonesPlayer.attached && !part.mesh->weights.empty();
			if (hasBones || resolution < model.maxResolution) {
				Common::SharedPtr<W3DMesh> mesh(new W3DMesh());
				mesh->positions = part.mesh->positions;
				mesh->normals = part.mesh->normals;
				mesh->texCoords = part.mesh->texCoords;
				mesh->faces = resolution < model.maxResolution ? part.mesh->getFaces(resolution) : part.mesh->faces;
				if (hasBones)
					node->bonesPlayer.deform(*mesh, part.mesh->weights);
				changedMeshes.push_back(mesh);
				part.mesh = mesh.get();
			}
			part.shader = world._shaders[shader].get();

			const W3DMaterial *material = world.getMaterial(*part.shader);
			bool isTransparent = material && material->opacity < 1;
			for (auto &layer : part.shader->layers)
				isTransparent |= getTexture(world, layer.texture).hasAlpha;
			(isTransparent && part.shader->transparent ? transparent : opaque).push_back(part);
		}
	}

	for (auto &part : opaque)
		drawPart(world, part, view);
	Common::sort(transparent.begin(), transparent.end());
	for (auto &part : transparent) {
		if (part.particles)
			drawParticles(world, part, view);
		else
			drawPart(world, part, view);
	}

	TinyGL::presentBuffer();
}

#endif

} // End of namespace Director
