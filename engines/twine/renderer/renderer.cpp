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

#include "twine/renderer/renderer.h"
#include "common/config-manager.h"
#include "common/ptr.h"
#include "common/system.h"
#include "common/util.h"
#include "engines/util.h"
#include "graphics/renderer.h"
#ifdef USE_TINYGL
#include "twine/renderer/renderer_tinygl.h"
#endif
#if defined(USE_OPENGL_GAME) || defined(USE_OPENGL_SHADERS)
#include "graphics/opengl/context.h"
#endif
#ifdef USE_OPENGL_GAME
#include "twine/renderer/renderer_gl.h"
#endif
#ifdef USE_OPENGL_SHADERS
#include "twine/renderer/renderer_opengl_shaders.h"
#endif
#include "twine/menu/interface.h"
#include "twine/renderer/renderer_software.h"
#include "twine/renderer/redraw.h"
#include "twine/renderer/screens.h"
#include "twine/resources/resources.h"
#include "twine/scene/actor.h"
#include "twine/scene/grid.h"
#include "twine/scene/movements.h"
#include "twine/scene/scene.h"
#include "twine/shared.h"
#include "twine/twine.h"
#ifdef ENABLE_EVENTRECORDER
#include "gui/EventRecorder.h"
#endif

namespace TwinE {

#define RENDERTYPE_DRAWLINE 0
#define RENDERTYPE_DRAWPOLYGON 1
#define RENDERTYPE_DRAWSPHERE 2
#define RENDERTYPE_DRAWTEXTUREDPOLYGON 3

Renderer::Renderer(TwinEEngine *engine) : _engine(engine) {
}

Renderer::~Renderer() {
	delete _rasterizer;
}

void Renderer::init() {
#if defined(USE_OPENGL_GAME) || defined(USE_OPENGL_SHADERS) || defined(USE_TINYGL)
	// TwinE also has a native rasterizer for backends without a shared 3D renderer.
	const uint32 available = Graphics::Renderer::getAvailableTypes();
	const Graphics::RendererType desired = Graphics::Renderer::parseTypeCode(ConfMan.get("renderer"));
	const Graphics::RendererType matchingRendererType = available ?
		Graphics::Renderer::getBestMatchingType(desired, available) : Graphics::kRendererTypeDefault;
#endif
#if defined(USE_OPENGL_GAME) || defined(USE_OPENGL_SHADERS)
	if (matchingRendererType == Graphics::kRendererTypeOpenGLShaders ||
	    matchingRendererType == Graphics::kRendererTypeOpenGL) {
		// SDL remembers the supported GL type even after destroying its probe context.
		if (OpenGLContext.type == OpenGL::kContextNone &&
		    g_system->hasFeature(OSystem::kFeatureOpenGLForGame)) {
			g_system->beginGFXTransaction();
			if (g_system->setGraphicsMode("opengl")) {
				g_system->initSize(_engine->width(), _engine->height(), &_engine->_frontVideoBuffer.format);
			}
			g_system->endGFXTransaction();
		}

#if defined(USE_OPENGL_SHADERS)
		bool direct = g_system->hasFeature(OSystem::kFeatureOpenGLForGame);
#ifdef ENABLE_EVENTRECORDER
		direct = direct && g_eventRec.getRecordMode() == GUI::EventRecorder::kPassthrough;
#endif
		auto restore2D = [this]() {
			g_system->beginGFXTransaction();
			g_system->setGraphicsMode("opengl");
			g_system->initSize(_engine->width(), _engine->height(), &_engine->_frontVideoBuffer.format);
			g_system->endGFXTransaction();
		};
		if (matchingRendererType == Graphics::kRendererTypeOpenGLShaders &&
		    OpenGLShaderRenderer::isAvailable()) {
			if (direct)
				initGraphics3d(_engine->width(), _engine->height());
			Common::ScopedPtr<OpenGLShaderRenderer> renderer(new OpenGLShaderRenderer(_engine->_frontVideoBuffer,
				direct ? _engine->_gamePalette : nullptr));
			if (renderer->init()) {
				debug("TwinE: using OpenGL shader renderer (direct presentation: %d)", direct);
				_engine->_directPresentation = direct;
				_rasterizer = renderer.release();
				return;
			}
			if (direct) {
				renderer.reset();
				restore2D();
			}
		}
#endif
#if defined(USE_OPENGL_GAME)
		if (OpenGLRenderer::isAvailable()) {
#ifdef USE_OPENGL_SHADERS
			if (direct && OpenGLContext.shadersSupported && OpenGLContext.isGLVersionOrHigher(2, 0)) {
				initGraphics3d(_engine->width(), _engine->height());
				Common::ScopedPtr<OpenGLRenderer> directRenderer(new OpenGLRenderer(_engine->_frontVideoBuffer));
				if (OpenGLRenderer::isAvailable() && directRenderer->init(_engine->_gamePalette)) {
					debug("TwinE: using OpenGL renderer (direct presentation: 1)");
					_engine->_directPresentation = true;
					_rasterizer = directRenderer.release();
					return;
				}
				directRenderer.reset();
				restore2D();
			}
#endif
			Common::ScopedPtr<OpenGLRenderer> renderer(new OpenGLRenderer(_engine->_frontVideoBuffer));
			if (renderer->init()) {
				debug("TwinE: using OpenGL renderer");
				_rasterizer = renderer.release();
				return;
			}
		}
#endif
		warning("TwinE: OpenGL renderer unavailable");
	}
#endif
#ifdef USE_TINYGL
	if (matchingRendererType == Graphics::kRendererTypeTinyGL) {
		debug("TwinE: using TinyGL renderer");
		_rasterizer = new TinyGLRenderer(_engine->_frontVideoBuffer);
		return;
	}
#endif
	debug("TwinE: using Software renderer");
	_rasterizer = new SoftwareRenderer(_engine->_frontVideoBuffer);
}

void Renderer::renderPolygons(const CmdRenderPolygon &polygon, const ComputedVertex *vertices) {
	_rasterizer->begin(_engine->_interface->_clip);
	_rasterizer->drawPolygon(polygon, vertices, _engine->_cfgfile.PolygonDetails);
	_rasterizer->end();
}

bool Renderer::drawLine(int32 x0, int32 y0, int32 x1, int32 y1, uint8 color) {
	_rasterizer->begin(_engine->_interface->_clip);
	const bool drawn = _rasterizer->drawLine(x0, y0, x1, y1, color);
	_rasterizer->end();
	return drawn;
}

void Renderer::drawBox(const Common::Rect &rect, uint8 color, const Common::Rect &clip) {
	if (!rect.isValidRect()) {
		return;
	}
	_rasterizer->begin(clip);
	_rasterizer->drawBox(rect, color);
	_rasterizer->end();
}

void Renderer::shadeBox(const Common::Rect &rect, int32 colorAdj) {
	_rasterizer->begin(_engine->rect());
	_rasterizer->shadeBox(rect, colorAdj);
	_rasterizer->end();
}

void Renderer::projIso(IVec3 &pos, int32 x, int32 y, int32 z) {
	pos.x = (int16)((((x - z) * 24) / ISO_SCALE) + _projectionCenter.x);
	pos.y = (int16)(((((x + z) * 12) - (y * 30)) / ISO_SCALE) + _projectionCenter.y);
	pos.z = 0;
}

IVec3 Renderer::projectPoint(int32 cX, int32 cY, int32 cZ) { // ProjettePoint
	IVec3 pos;
	if (_typeProj == TYPE_ISO) {
		projIso(pos, cX, cY, cZ);
		return pos;
	}

	if (_cameraRot.z - cZ < _nearClip) {
		pos.x = 0;
		pos.y = 0;
		pos.z = 0;
		return pos;
	}

	cX -= _cameraRot.x;
	cY -= _cameraRot.y;
	cZ = _cameraRot.z - cZ;

	int32 posZ = cZ + _kFactor;
	if (posZ <= 0) {
		posZ = 0x7FFF;
	}

	pos.x = (cX * _lFactorX) / posZ + _projectionCenter.x;
	pos.y = (-cY * _lFactorY) / posZ + _projectionCenter.y;
	pos.z = posZ;
	return pos;
}

IVec3 Renderer::projectScenePoint(const IVec3 &position) {
	if (_engine->_scene->isOutsideScene()) {
		const IVec3 rotated = longWorldRot(position.x, position.y, position.z);
		return projectPoint(rotated);
	}
	return projectPoint(position - _engine->_grid->_worldCube);
}

void Renderer::setProjection(int32 x, int32 y, int32 kfact, int32 lfactx, int32 lfacty, int32 nearClip) {
	_projectionCenter.x = x;
	_projectionCenter.y = y;

	_kFactor = kfact;
	_nearClip = nearClip;
	_lFactorX = lfactx;
	_lFactorY = lfacty;

	_typeProj = TYPE_3D;
}

void Renderer::setPosCamera(int32 x, int32 y, int32 z) {
	_cameraPos.x = x;
	_cameraPos.y = y;
	_cameraPos.z = z;
}

void Renderer::setIsoProjection(int32 x, int32 y, int32 scale) {
	_nearClip = 0;
	_projectionCenter.x = x;
	_projectionCenter.y = y;
	_projectionCenter.z = scale; // not used - IsoScale is always 512

	_typeProj = TYPE_ISO;
}

void Renderer::flipMatrix() { // FlipMatrice
	SWAP(_matrixWorld.row1.y, _matrixWorld.row2.x);
	SWAP(_matrixWorld.row1.z, _matrixWorld.row3.x);
	SWAP(_matrixWorld.row2.z, _matrixWorld.row3.y);
}

IVec3 Renderer::setInverseAngleCamera(int32 alpha, int32 beta, int32 gamma) {
	setAngleCamera(alpha, beta, gamma);
	flipMatrix();
	_cameraRot = longWorldRot(_cameraPos.x, _cameraPos.y, _cameraPos.z);
	return _cameraRot;
}

IVec3 Renderer::setAngleCamera(int32 alpha, int32 beta, int32 gamma) {
	const int32 cAlpha = ClampAngle(alpha);
	const int32 cAlpha2 = ClampAngle(alpha + LBAAngles::ANGLE_90);
	const int32 nSin = LBAAngles::sinTab[cAlpha];
	const int32 nCos = LBAAngles::sinTab[cAlpha2];
	const int32 cGamma = ClampAngle(gamma);
	const int32 cGamma2 = ClampAngle(gamma + LBAAngles::ANGLE_90);
	int32 nSin2 = LBAAngles::sinTab[cGamma];
	int32 nCos2 = LBAAngles::sinTab[cGamma2];

	_matrixWorld.row1.x = nCos2;
	_matrixWorld.row1.y = -nSin2;
	_matrixWorld.row2.x = (nSin2 * nCos) >> 14;
	_matrixWorld.row2.y = (nCos2 * nCos) >> 14;
	_matrixWorld.row3.x = (nSin2 * nSin) >> 14;
	_matrixWorld.row3.y = (nCos2 * nSin) >> 14;

	const int32 cBeta = ClampAngle(beta);
	const int32 cBeta2 = ClampAngle(beta + LBAAngles::ANGLE_90);
	nSin2 = LBAAngles::sinTab[cBeta];
	nCos2 = LBAAngles::sinTab[cBeta2];

	int32 h = _matrixWorld.row1.x;
	_matrixWorld.row1.x = (nCos2 * h) >> 14;
	_matrixWorld.row1.z = (nSin2 * h) >> 14;

	h = _matrixWorld.row2.x;
	_matrixWorld.row2.x = ((nCos2 * h) + (nSin2 * nSin)) >> 14;
	_matrixWorld.row2.z = ((nSin2 * h) - (nCos2 * nSin)) >> 14;

	h = _matrixWorld.row3.x;
	_matrixWorld.row3.x = ((nCos2 * h) - (nSin2 * nCos)) >> 14;
	_matrixWorld.row3.z = ((nCos2 * nCos) + (nSin2 * h)) >> 14;

	_cameraRot = longWorldRot(_cameraPos.x, _cameraPos.y, _cameraPos.z);

	return _cameraRot;
}

IVec3 Renderer::worldRotatePoint(const IVec3& vec) {
	const int32 vx = (_matrixWorld.row1.x * vec.x + _matrixWorld.row1.y * vec.y + _matrixWorld.row1.z * vec.z) >> 14;
	const int32 vy = (_matrixWorld.row2.x * vec.x + _matrixWorld.row2.y * vec.y + _matrixWorld.row2.z * vec.z) >> 14;
	const int32 vz = (_matrixWorld.row3.x * vec.x + _matrixWorld.row3.y * vec.y + _matrixWorld.row3.z * vec.z) >> 14;
	return IVec3(vx, vy, vz);
}

IVec3 Renderer::longWorldRot(int32 x, int32 y, int32 z) {
	const int64 vx = ((int64)_matrixWorld.row1.x * (int64)x + (int64)_matrixWorld.row1.y * (int64)y + (int64)_matrixWorld.row1.z * (int64)z) >> 14;
	const int64 vy = ((int64)_matrixWorld.row2.x * (int64)x + (int64)_matrixWorld.row2.y * (int64)y + (int64)_matrixWorld.row2.z * (int64)z) >> 14;
	const int64 vz = ((int64)_matrixWorld.row3.x * (int64)x + (int64)_matrixWorld.row3.y * (int64)y + (int64)_matrixWorld.row3.z * (int64)z) >> 14;
	return IVec3((int32)vx, (int32)vy, (int32)vz);
}

IVec3 Renderer::longInverseRot(int32 x, int32 y, int32 z) {
	const int64 vx = ((int64)_matrixWorld.row1.x * (int64)x + (int64)_matrixWorld.row2.x * (int64)y + (int64)_matrixWorld.row3.x * (int64)z) >> 14;
	const int64 vy = ((int64)_matrixWorld.row1.y * (int64)x + (int64)_matrixWorld.row2.y * (int64)y + (int64)_matrixWorld.row3.y * (int64)z) >> 14;
	const int64 vz = ((int64)_matrixWorld.row1.z * (int64)x + (int64)_matrixWorld.row2.z * (int64)y + (int64)_matrixWorld.row3.z * (int64)z) >> 14;
	return IVec3((int32)vx, (int32)vy, (int32)vz);
}

IVec3 Renderer::modelPointInWorld(int32 index) {
	assert(index >= 0 && index < ARRAYSIZE(_modelData.computedPoints));
	const I16Vec3 &point = _modelData.computedPoints[index];
	return longInverseRot(point.x, point.y, point.z);
}

IVec3 Renderer::rot(const IMatrix3x3 &matrix, int32 x, int32 y, int32 z) {
	const int32 vx = (matrix.row1.x * x + matrix.row1.y * y + matrix.row1.z * z) >> 14;
	const int32 vy = (matrix.row2.x * x + matrix.row2.y * y + matrix.row2.z * z) >> 14;
	const int32 vz = (matrix.row3.x * x + matrix.row3.y * y + matrix.row3.z * z) >> 14;
	return IVec3(vx, vy, vz);
}

void Renderer::setFollowCamera(int32 targetX, int32 targetY, int32 targetZ, int32 cameraAlpha, int32 cameraBeta, int32 cameraGamma, int32 cameraZoom) {
	_cameraPos.x = targetX;
	_cameraPos.y = targetY;
	_cameraPos.z = targetZ;

	setAngleCamera(cameraAlpha, cameraBeta, cameraGamma);
	_cameraRot.z += cameraZoom;

	_cameraPos = longInverseRot(_cameraRot.x, _cameraRot.y, _cameraRot.z);
}

IVec2 Renderer::rotate(int32 side, int32 forward, int32 angle) const {
	if (angle) {
		const int32 nSin = LBAAngles::sinTab[ClampAngle(angle)];
		const int32 nCos = LBAAngles::sinTab[ClampAngle((angle + LBAAngles::ANGLE_90))];

		const int32 x0 = ((side * nCos) + (forward * nSin)) >> 14;
		const int32 y0 = ((forward * nCos) - (side * nSin)) >> 14;
		return IVec2(x0, y0);
	}
	return IVec2(side, forward);
}

void Renderer::rotMatIndex2(IMatrix3x3 *pDest, const IMatrix3x3 *pSrc, const IVec3 &angleVec) {
	IMatrix3x3 tmp;
	const int32 lAlpha = angleVec.x;
	const int32 lBeta = angleVec.y;
	const int32 lGamma = angleVec.z;

	if (lAlpha) {
		int32 nSin = LBAAngles::sinTab[ClampAngle(lAlpha)];
		int32 nCos = LBAAngles::sinTab[ClampAngle(lAlpha + LBAAngles::ANGLE_90)];

		pDest->row1.x = pSrc->row1.x;
		pDest->row2.x = pSrc->row2.x;
		pDest->row3.x = pSrc->row3.x;

		pDest->row1.y = (pSrc->row1.z * nSin + pSrc->row1.y * nCos) >> 14;
		pDest->row1.z = (pSrc->row1.z * nCos - pSrc->row1.y * nSin) >> 14;
		pDest->row2.y = (pSrc->row2.z * nSin + pSrc->row2.y * nCos) >> 14;
		pDest->row2.z = (pSrc->row2.z * nCos - pSrc->row2.y * nSin) >> 14;
		pDest->row3.y = (pSrc->row3.z * nSin + pSrc->row3.y * nCos) >> 14;
		pDest->row3.z = (pSrc->row3.z * nCos - pSrc->row3.y * nSin) >> 14;
		pSrc = pDest;
	}

	if (lGamma) {
		int32 nSin = LBAAngles::sinTab[ClampAngle(lGamma)];
		int32 nCos = LBAAngles::sinTab[ClampAngle(lGamma + LBAAngles::ANGLE_90)];

		tmp.row1.z = pSrc->row1.z;
		tmp.row2.z = pSrc->row2.z;
		tmp.row3.z = pSrc->row3.z;

		tmp.row1.x = (pSrc->row1.y * nSin + pSrc->row1.x * nCos) >> 14;
		tmp.row1.y = (pSrc->row1.y * nCos - pSrc->row1.x * nSin) >> 14;
		tmp.row2.x = (pSrc->row2.y * nSin + pSrc->row2.x * nCos) >> 14;
		tmp.row2.y = (pSrc->row2.y * nCos - pSrc->row2.x * nSin) >> 14;
		tmp.row3.x = (pSrc->row3.y * nSin + pSrc->row3.x * nCos) >> 14;
		tmp.row3.y = (pSrc->row3.y * nCos - pSrc->row3.x * nSin) >> 14;

		pSrc = &tmp;
	}

	if (lBeta) {
		int32 nSin = LBAAngles::sinTab[ClampAngle(lBeta)];
		int32 nCos = LBAAngles::sinTab[ClampAngle(lBeta + LBAAngles::ANGLE_90)];

		if (pSrc == pDest) {
			tmp.row1.x = pSrc->row1.x;
			tmp.row1.z = pSrc->row1.z;
			tmp.row2.x = pSrc->row2.x;
			tmp.row2.z = pSrc->row2.z;
			tmp.row3.x = pSrc->row3.x;
			tmp.row3.z = pSrc->row3.z;
			pSrc = &tmp;
		} else {
			pDest->row1.y = pSrc->row1.y;
			pDest->row2.y = pSrc->row2.y;
			pDest->row3.y = pSrc->row3.y;
		}

		pDest->row1.x = (pSrc->row1.x * nCos - pSrc->row1.z * nSin) >> 14;
		pDest->row1.z = (pSrc->row1.x * nSin + pSrc->row1.z * nCos) >> 14;
		pDest->row2.x = (pSrc->row2.x * nCos - pSrc->row2.z * nSin) >> 14;
		pDest->row2.z = (pSrc->row2.x * nSin + pSrc->row2.z * nCos) >> 14;
		pDest->row3.x = (pSrc->row3.x * nCos - pSrc->row3.z * nSin) >> 14;
		pDest->row3.z = (pSrc->row3.x * nSin + pSrc->row3.z * nCos) >> 14;
	} else if (pSrc != pDest) {
		*pDest = *pSrc;
	}
}

bool isPolygonVisible(const ComputedVertex *vertices) { // TestVuePoly
	const int32 a = ((int32)vertices[0].y - (int32)vertices[2].y) * ((int32)vertices[1].x - (int32)vertices[0].x);
	const int32 b = ((int32)vertices[1].y - (int32)vertices[0].y) * ((int32)vertices[0].x - (int32)vertices[2].x);
	if (a <= b) {
		return false;
	}
	return true;
}

void Renderer::rotList(const Common::Array<BodyVertex> &vertices, int32 firstPoint, int32 numPoints, I16Vec3 *destPoints, const IMatrix3x3 *rotationMatrix, const IVec3 &destPos) {
	for (int32 i = 0; i < numPoints; ++i) {
		const BodyVertex &vertex = vertices[i + firstPoint];
		destPoints->x = (int16)(((rotationMatrix->row1.x * vertex.x + rotationMatrix->row1.y * vertex.y + rotationMatrix->row1.z * vertex.z) >> 14) + destPos.x);
		destPoints->y = (int16)(((rotationMatrix->row2.x * vertex.x + rotationMatrix->row2.y * vertex.y + rotationMatrix->row2.z * vertex.z) >> 14) + destPos.y);
		destPoints->z = (int16)(((rotationMatrix->row3.x * vertex.x + rotationMatrix->row3.y * vertex.y + rotationMatrix->row3.z * vertex.z) >> 14) + destPos.z);

		destPoints++;
	}
}

// RotateGroupe
void Renderer::processRotatedElement(IMatrix3x3 *targetMatrix, const Common::Array<BodyVertex> &vertices, int32 alpha, int32 beta, int32 gamma, const BodyBone &bone, ModelData *modelData) {
	const int32 firstPoint = bone.firstVertex;
	const int32 numOfPoints = bone.numVertices;
	const IVec3 renderAngle(alpha, beta, gamma);

	const IMatrix3x3 *currentMatrix;
	IVec3 destPos;
	// if its the first point
	if (bone.isRoot()) {
		currentMatrix = &_matrixWorld;
	} else {
		const int32 pointIdx = bone.vertex;
		const int32 matrixIndex = bone.parent;
		assert(matrixIndex >= 0 && matrixIndex < ARRAYSIZE(_matricesTable));
		currentMatrix = &_matricesTable[matrixIndex];

		destPos = modelData->computedPoints[pointIdx];
	}

	rotMatIndex2(targetMatrix, currentMatrix, renderAngle);

	if (!numOfPoints) {
		warning("RENDER WARNING: No points in this model!");
	}

	rotList(vertices, firstPoint, numOfPoints, &modelData->computedPoints[firstPoint], targetMatrix, destPos);
}

void Renderer::transRotList(const Common::Array<BodyVertex> &vertices, int32 firstPoint, int32 numPoints, I16Vec3 *destPoints, const IMatrix3x3 *translationMatrix, const IVec3 &angleVec, const IVec3 &destPos) {
	for (int32 i = 0; i < numPoints; ++i) {
		const BodyVertex &vertex = vertices[i + firstPoint];
		const int16 tmpX = (int16)(vertex.x + angleVec.x);
		const int16 tmpY = (int16)(vertex.y + angleVec.y);
		const int16 tmpZ = (int16)(vertex.z + angleVec.z);

		destPoints->x = ((translationMatrix->row1.x * tmpX + translationMatrix->row1.y * tmpY + translationMatrix->row1.z * tmpZ) >> 14) + destPos.x;
		destPoints->y = ((translationMatrix->row2.x * tmpX + translationMatrix->row2.y * tmpY + translationMatrix->row2.z * tmpZ) >> 14) + destPos.y;
		destPoints->z = ((translationMatrix->row3.x * tmpX + translationMatrix->row3.y * tmpY + translationMatrix->row3.z * tmpZ) >> 14) + destPos.z;

		destPoints++;
	}
}

// TranslateGroupe
void Renderer::translateGroup(IMatrix3x3 *targetMatrix, const Common::Array<BodyVertex> &vertices, int32 rotX, int32 rotY, int32 rotZ, const BodyBone &bone, ModelData *modelData) {
	IVec3 renderAngle;
	renderAngle.x = rotX;
	renderAngle.y = rotY;
	renderAngle.z = rotZ;

	IVec3 destPos;

	if (bone.isRoot()) { // base point
		*targetMatrix = _matrixWorld;
	} else { // dependent
		const int32 pointsIdx = bone.vertex;
		destPos = modelData->computedPoints[pointsIdx];

		const int32 matrixIndex = bone.parent;
		assert(matrixIndex >= 0 && matrixIndex < ARRAYSIZE(_matricesTable));
		*targetMatrix = _matricesTable[matrixIndex];
	}

	transRotList(vertices, bone.firstVertex, bone.numVertices, &modelData->computedPoints[bone.firstVertex], targetMatrix, renderAngle, destPos);
}

void Renderer::setLightVector(int32 angleX, int32 angleY, int32 angleZ) {
	const int32 normalUnit = 64;
	const IVec3 renderAngle(angleX, angleY, angleZ);
	IMatrix3x3 rotationMatrix;
	rotMatIndex2(&rotationMatrix, &_matrixWorld, renderAngle);
	_normalLight = rot(rotationMatrix, 0, 0, normalUnit - 5);
}

uint8 *Renderer::prepareSpheres(const Common::Array<BodySphere> &spheres, int32 &numOfPrimitives, RenderCommand **renderCmds, uint8 *renderBufferPtr, ModelData *modelData) {
	for (const BodySphere &sphere : spheres) {
		const IVec3 &center = modelData->flattenPoints[sphere.vertex];
		if (_nearClip && center.x == -32768) {
			continue;
		}
		CmdRenderSphere *cmd = (CmdRenderSphere *)(void*)renderBufferPtr;
		cmd->color = sphere.color;
		cmd->polyRenderType = sphere.fillType;
		cmd->radius = sphere.radius;
		cmd->x = center.x;
		cmd->y = center.y;

		(*renderCmds)->depth = center.z;
		(*renderCmds)->renderType = RENDERTYPE_DRAWSPHERE;
		(*renderCmds)->dataPtr = renderBufferPtr;
		(*renderCmds)++;
		++numOfPrimitives;

		renderBufferPtr += sizeof(CmdRenderSphere);
	}
	return renderBufferPtr;
}

uint8 *Renderer::prepareLines(const Common::Array<BodyLine> &lines, int32 &numOfPrimitives, RenderCommand **renderCmds, uint8 *renderBufferPtr, ModelData *modelData) {
	for (const BodyLine &line : lines) {
		const int32 point1Index = line.vertex1;
		const int32 point2Index = line.vertex2;
		if (_nearClip && (modelData->flattenPoints[point1Index].x == -32768 || modelData->flattenPoints[point2Index].x == -32768)) {
			continue;
		}
		CmdRenderLine *cmd = (CmdRenderLine *)(void*)renderBufferPtr;
		cmd->colorIndex = line.color;
		cmd->x1 = modelData->flattenPoints[point1Index].x;
		cmd->y1 = modelData->flattenPoints[point1Index].y;
		cmd->x2 = modelData->flattenPoints[point2Index].x;
		cmd->y2 = modelData->flattenPoints[point2Index].y;
		cmd->z1 = CLIP<int32>(modelData->flattenPoints[point1Index].z, 0, 65535);
		cmd->z2 = CLIP<int32>(modelData->flattenPoints[point2Index].z, 0, 65535);
		(*renderCmds)->depth = MAX(modelData->flattenPoints[point1Index].z, modelData->flattenPoints[point2Index].z);
		(*renderCmds)->renderType = RENDERTYPE_DRAWLINE;
		(*renderCmds)->dataPtr = renderBufferPtr;
		(*renderCmds)++;
		++numOfPrimitives;

		renderBufferPtr += sizeof(CmdRenderLine);
	}
	return renderBufferPtr;
}

uint8 *Renderer::preparePolygons(const BodyData &bodyData, int32 &numOfPrimitives, RenderCommand **renderCmds, uint8 *renderBufferPtr, ModelData *modelData, bool canUseBodyTex, const byte *fogClut, int32 fogShade) {
	const Common::Array<BodyPolygon> &polygons = bodyData.getPolygons();
	const Common::Array<uint32> &textures = bodyData.getTextures();
	const bool retailLba2 = _engine->isLBA2() && !bodyData.isEarlyLBA2();
	const byte *solidClut = fogClut ? fogClut + 256 * fogShade : nullptr;

	for (const BodyPolygon &polygon : polygons) {
		const uint8 materialType = polygon.materialType;
		uint8 numVertices = polygon.indices.size();
		assert(numVertices <= 16);
		if (_nearClip) {
			// Skip polys with any near-/range-clipped vertex. Truncating to a prefix
			// (old behavior) left textured roof/bridge quads as wrong triangles.
			bool clipped = false;
			for (uint8 n = 0; n < numVertices; ++n) {
				if (modelData->flattenPoints[polygon.indices[n]].x == -32768) {
					clipped = true;
					break;
				}
			}
			if (clipped) {
				continue;
			}
		}

		const uint8 baseType = polygon.polyType & 0xFF;
		const bool isEnv = (polygon.polyType & 0x4000) != 0;
		const bool isTextured = canUseBodyTex && !isEnv && baseType >= 8;

		int32 zMax = -32000;

		if (isTextured) {
			CmdRenderTexturedPolygon *destTex = (CmdRenderTexturedPolygon *)(void *)renderBufferPtr;
			renderBufferPtr += sizeof(CmdRenderTexturedPolygon);
			ComputedVertex *const vertices = (ComputedVertex *)(void *)renderBufferPtr;
			renderBufferPtr += numVertices * sizeof(ComputedVertex);

			const uint8 sub = baseType & 3;
			destTex->renderType = (sub == 0) ? kTexturedSolid : ((sub == 1) ? kTexturedFlat : kTexturedGouraud);
			destTex->chromaKey = (baseType & 4) != 0 ? 1 : 0;
			destTex->numVertices = numVertices;

			const uint32 texInfo = polygon.textureHandle < textures.size() ? textures[polygon.textureHandle] : 0xFFFF0000u;
			destTex->texOffset = (uint16)(texInfo & 0xFFFF);
			destTex->repMask = (uint16)((texInfo >> 16) & 0xFFFF);

			const uint16 flatIdx = polygon.normals.empty() ? 0 : polygon.normals[0];
			const int16 flatVal = flatIdx < ARRAYSIZE(modelData->normalTable) ? modelData->normalTable[flatIdx] : 0;
			destTex->flatIntensity = CLIP<int16>(flatVal, 0, 15);
			if (solidClut && destTex->renderType == kTexturedSolid) {
				destTex->renderType = kTexturedFlat;
				destTex->flatIntensity = _engine->_screens->_exteriorPaletteLevel;
			}

			for (int16 idx = 0; idx < numVertices; ++idx) {
				const uint16 vertexIndex = polygon.indices[idx];
				const IVec3 *point = &modelData->flattenPoints[vertexIndex];
				ComputedVertex &v = vertices[idx];
				v.x = point->x;
				v.y = point->y;
				v.depth = CLIP<int32>(point->z, 0, 65535);
				if (idx < 4) {
					v.u = polygon.uv[idx][0];
					v.v = polygon.uv[idx][1];
				} else {
					v.u = 0;
					v.v = 0;
				}
				if (destTex->renderType == kTexturedGouraud) {
					const uint16 shadeEntry = idx < (int16)polygon.normals.size() ? polygon.normals[idx] : 0;
					const int16 normalVal = shadeEntry < ARRAYSIZE(modelData->normalTable) ? modelData->normalTable[shadeEntry] : 0;
					v.intensity = CLIP<int16>(normalVal, 0, 15);
				} else {
					v.intensity = destTex->flatIntensity;
				}
				zMax = MAX(zMax, point->z);
			}

			if (!isPolygonVisible(vertices)) {
				renderBufferPtr = (uint8 *)destTex;
				continue;
			}

			numOfPrimitives++;
			(*renderCmds)->depth = zMax;
			(*renderCmds)->renderType = RENDERTYPE_DRAWTEXTUREDPOLYGON;
			(*renderCmds)->dataPtr = (uint8 *)destTex;
			(*renderCmds)++;
			continue;
		}

		CmdRenderPolygon *destinationPolygon = (CmdRenderPolygon *)(void*)renderBufferPtr;
		destinationPolygon->numVertices = numVertices;

		renderBufferPtr += sizeof(CmdRenderPolygon);

		ComputedVertex *const vertices = (ComputedVertex *)(void*)renderBufferPtr;

		renderBufferPtr += destinationPolygon->numVertices * sizeof(ComputedVertex);

		ComputedVertex *vertex = vertices;

		if (materialType >= MAT_GOURAUD) {
			destinationPolygon->renderType = polygon.materialType - (MAT_GOURAUD - MAT_FLAT);
			destinationPolygon->colorIndex = polygon.intensity;

			for (int16 idx = 0; idx < numVertices; ++idx) {
				const uint16 shadeEntry = polygon.normals[idx];
				const int16 normalVal = shadeEntry < ARRAYSIZE(modelData->normalTable) ? modelData->normalTable[shadeEntry] : 0;
				const int16 shadeValue = retailLba2 ? CLIP<int16>(polygon.intensity + normalVal, 0, 255) : (polygon.intensity + normalVal);
				const uint16 vertexIndex = polygon.indices[idx];
				const IVec3 *point = &modelData->flattenPoints[vertexIndex];

				vertex->intensity = shadeValue;
				vertex->x = point->x;
				vertex->y = point->y;
				vertex->depth = CLIP<int32>(point->z, 0, 65535);
				zMax = MAX(zMax, point->z);
				++vertex;
			}
		} else {
			if (materialType >= MAT_FLAT) {
				// only 1 shade value is used
				destinationPolygon->renderType = materialType - MAT_FLAT;
				const uint16 normalIndex = polygon.normals[0];
				const int16 normalVal = normalIndex < ARRAYSIZE(modelData->normalTable) ? modelData->normalTable[normalIndex] : 0;
				const int16 shadeValue = retailLba2 ? CLIP<int16>(polygon.intensity + normalVal, 0, 255) : (polygon.intensity + normalVal);
				destinationPolygon->colorIndex = shadeValue;
			} else {
				// no shade is used
				destinationPolygon->renderType = materialType;
				destinationPolygon->colorIndex = polygon.intensity;
			}
			if (solidClut) {
				destinationPolygon->colorIndex = solidClut[(byte)destinationPolygon->colorIndex];
			}

			for (int16 idx = 0; idx < numVertices; ++idx) {
				const uint16 vertexIndex = polygon.indices[idx];
				const IVec3 *point = &modelData->flattenPoints[vertexIndex];

				vertex->intensity = destinationPolygon->colorIndex;
				vertex->x = point->x;
				vertex->y = point->y;
				vertex->depth = CLIP<int32>(point->z, 0, 65535);
				zMax = MAX(zMax, point->z);
				++vertex;
			}
		}

		if (!isPolygonVisible(vertices)) {
			renderBufferPtr = (uint8 *)destinationPolygon;
			continue;
		}

		numOfPrimitives++;

		(*renderCmds)->depth = zMax;
		(*renderCmds)->renderType = RENDERTYPE_DRAWPOLYGON;
		(*renderCmds)->dataPtr = (uint8 *)destinationPolygon;
		(*renderCmds)++;
	}

	return renderBufferPtr;
}

const Renderer::RenderCommand *Renderer::depthSortRenderCommands(int32 numOfPrimitives) {
	Common::sort(&_renderCmds[0], &_renderCmds[numOfPrimitives], [](const RenderCommand &lhs, const RenderCommand &rhs) { return lhs.depth > rhs.depth; });
	return _renderCmds;
}

bool Renderer::renderObjectIso(const BodyData &bodyData, RenderCommand **renderCmds, ModelData *modelData, Common::Rect &modelRect, const byte *textureAtlas, const byte *fogClut, RendererInterface &rasterizer, int32 fogShade) {
	const uint32 atlasSize = fogClut ? (textureAtlas ? 65536 : 0) : _engine->_resources->_bodyTextureAtlasSize;
	const byte *atlas = fogClut ? textureAtlas : _engine->_resources->_bodyTextureAtlas;
	const bool canUseBodyTex = _engine->isLBA2() && atlas && atlasSize >= 65536;
	int32 numOfPrimitives = 0;
	uint8 *renderBufferPtr = _renderCoordinatesBuffer;
	renderBufferPtr = preparePolygons(bodyData, numOfPrimitives, renderCmds, renderBufferPtr, modelData, canUseBodyTex, fogClut, fogShade);
	renderBufferPtr = prepareLines(bodyData.getLines(), numOfPrimitives, renderCmds, renderBufferPtr, modelData);
	prepareSpheres(bodyData.getSpheres(), numOfPrimitives, renderCmds, renderBufferPtr, modelData);

	if (numOfPrimitives == 0) {
		return false;
	}
	const RenderCommand *cmds = depthSortRenderCommands(numOfPrimitives);

	if (canUseBodyTex) {
		const byte *clut = fogClut ? fogClut : _engine->_screens->getClutGouraud();
		const uintptr offset = reinterpret_cast<uintptr>(fogClut) - reinterpret_cast<uintptr>(_engine->_screens->_exteriorFogClut);
		const uint32 page = offset < sizeof(_engine->_screens->_exteriorFogClut) ? 1 + offset / (16 * 256) : 0;
		const uint32 atlasGeneration = fogClut ? 0 : _engine->_resources->getBodyTextureGeneration();
		rasterizer.setBodyTexture(atlas, atlasSize, atlasGeneration, clut, sizeof(_engine->_screens->_clutGouraud), (_engine->_screens->getClutGeneration() << 5) | page);
	}

	rasterizer.begin(_engine->_interface->_clip);
	const int details = _engine->_cfgfile.PolygonDetails;
	int32 primitiveCounter = numOfPrimitives;

	do {
		int16 type = cmds->renderType;
		uint8 *pointer = cmds->dataPtr;

		switch (type) {
		case RENDERTYPE_DRAWLINE: {
			const CmdRenderLine *lineCoords = (const CmdRenderLine *)(const void*)pointer;
			const int32 x1 = lineCoords->x1;
			const int32 y1 = lineCoords->y1;
			const int32 x2 = lineCoords->x2;
			const int32 y2 = lineCoords->y2;
			rasterizer.setPrimitiveDepth(lineCoords->z1, lineCoords->z2);
			rasterizer.drawLine(x1, y1, x2, y2, lineCoords->colorIndex);
			break;
		}
		case RENDERTYPE_DRAWPOLYGON: {
			const CmdRenderPolygon *header = (const CmdRenderPolygon *)(const void*)pointer;
			const ComputedVertex *vertices = (const ComputedVertex *)(const void *)(pointer + sizeof(CmdRenderPolygon));
			rasterizer.drawPolygon(*header, vertices, details);
			break;
		}
		case RENDERTYPE_DRAWTEXTUREDPOLYGON: {
			const CmdRenderTexturedPolygon *header = (const CmdRenderTexturedPolygon *)(const void *)pointer;
			const ComputedVertex *vertices = (const ComputedVertex *)(const void *)(pointer + sizeof(CmdRenderTexturedPolygon));
			rasterizer.drawTexturedPolygon(*header, vertices);
			break;
		}
		case RENDERTYPE_DRAWSPHERE: {
			const CmdRenderSphere *sphere = (const CmdRenderSphere *)(const void*)pointer;
			int32 radius = sphere->radius;

			if (_typeProj == TYPE_ISO) {
				// * sqrt(sx+sy) / 512 (isometric scale)
				radius = (radius * 34) / ISO_SCALE;
			} else {
				const int32 delta = _kFactor + cmds->depth;
				if (delta <= 0) {
					break;
				}
				radius = (sphere->radius * _lFactorX) / delta;
			}

			if (sphere->x + radius > modelRect.right) {
				modelRect.right = sphere->x + radius;
			}

			if (sphere->x - radius < modelRect.left) {
				modelRect.left = sphere->x - radius;
			}

			if (sphere->y + radius > modelRect.bottom) {
				modelRect.bottom = sphere->y + radius;
			}

			if (sphere->y - radius < modelRect.top) {
				modelRect.top = sphere->y - radius;
			}

			rasterizer.setPrimitiveDepth(cmds->depth, cmds->depth);
			rasterizer.drawSphere(sphere->x, sphere->y, radius, sphere->polyRenderType, sphere->color, details);
			break;
		}
		default:
			break;
		}

		cmds++;
	} while (--primitiveCounter);
	rasterizer.end();
	return true;
}

void Renderer::animModel(ModelData *modelData, const BodyData &bodyData, RenderCommand *renderCmds, const IVec3 &angleVec, const IVec3 &poswr, Common::Rect &modelRect, bool staticModel) {
	const int32 numVertices = bodyData.getNumVertices();
	const int32 numBones = staticModel ? 0 : bodyData.getNumBones();

	const Common::Array<BodyVertex> &vertices = bodyData.getVertices();

	IMatrix3x3 *modelMatrix = &_matricesTable[0];

	if (staticModel) {
		IMatrix3x3 rotation;
		rotMatIndex2(&rotation, &_matrixWorld, IVec3(0, angleVec.y, angleVec.z));
		rotMatIndex2(modelMatrix, &rotation, IVec3(angleVec.x, 0, 0));
		rotList(vertices, 0, numVertices, modelData->computedPoints, modelMatrix, IVec3());
	} else {
		const BodyBone &firstBone = bodyData.getBone(0);
		processRotatedElement(modelMatrix, vertices, angleVec.x, angleVec.y, angleVec.z, firstBone, modelData);
	}

	int32 numOfPrimitives = 0;

	if (numBones > 1) {
		numOfPrimitives = numBones - 1;
		int boneIdx = 1;
		modelMatrix = &_matricesTable[boneIdx];

		do {
			const BodyBone &bone = bodyData.getBone(boneIdx);
			const BoneFrame *boneData = bodyData.getBoneState(boneIdx);

			if (boneData->type == BoneType::TYPE_ROTATE) {
				processRotatedElement(modelMatrix, vertices, boneData->x, boneData->y, boneData->z, bone, modelData);
			} else if (boneData->type == BoneType::TYPE_TRANSLATE) {
				translateGroup(modelMatrix, vertices, boneData->x, boneData->y, boneData->z, bone, modelData);
			} else if (boneData->type == BoneType::TYPE_ZOOM) {
				// unsupported type
			}

			++modelMatrix;
			++boneIdx;
		} while (--numOfPrimitives);
	}

	numOfPrimitives = numVertices;

	const I16Vec3 *pointPtr = &modelData->computedPoints[0];
	IVec3 *pointPtrDest = &modelData->flattenPoints[0];

	if (_typeProj == TYPE_ISO) {
		do {
			const int32 coX = pointPtr->x + poswr.x;
			const int32 coY = pointPtr->y + poswr.y;
			const int32 coZ = -(pointPtr->z + poswr.z);

			pointPtrDest->x = (int16)((coX + coZ) * 24 / ISO_SCALE + _projectionCenter.x);
			pointPtrDest->y = (int16)((((coX - coZ) * 12) - coY * 30) / ISO_SCALE + _projectionCenter.y);
			pointPtrDest->z = (int16)(coZ - coX - coY);

			if (pointPtrDest->x < modelRect.left) {
				modelRect.left = pointPtrDest->x;
			}
			if (pointPtrDest->x > modelRect.right) {
				modelRect.right = pointPtrDest->x;
			}

			if (pointPtrDest->y < modelRect.top) {
				modelRect.top = pointPtrDest->y;
			}
			if (pointPtrDest->y > modelRect.bottom) {
				modelRect.bottom = pointPtrDest->y;
			}

			pointPtr++;
			pointPtrDest++;
		} while (--numOfPrimitives);
	} else {
		do {
			int32 coZ = _kFactor - (pointPtr->z + poswr.z);
			if (_nearClip && coZ < _nearClip) {
				pointPtrDest->x = -32768;
				pointPtrDest->y = -32768;
				pointPtrDest->z = 0;
				++pointPtrDest;
				++pointPtr;
				continue;
			}
			if (coZ <= 0) {
				coZ = 0x7FFFFFFF;
			}

			int32 coX = (((pointPtr->x + poswr.x) * _lFactorX) / coZ) + _projectionCenter.x;
			int32 coY = _projectionCenter.y - (((pointPtr->y + poswr.y) * _lFactorY) / coZ);
			// Without a poly clipper, out-of-range projections become screen-spanning spikes
			// (int16 cast of values past ±32767 wraps). Mark them like near-clipped verts.
			if (_nearClip && (coX < -32767 || coX > 32767 || coY < -32767 || coY > 32767)) {
				pointPtrDest->x = -32768;
				pointPtrDest->y = -32768;
				pointPtrDest->z = 0;
				++pointPtrDest;
				++pointPtr;
				continue;
			}
			coX = CLIP<int32>(coX, -32767, 32767);
			coY = CLIP<int32>(coY, -32767, 32767);
			pointPtrDest->x = (int16)coX;
			if (pointPtrDest->x < modelRect.left) {
				modelRect.left = pointPtrDest->x;
			}
			if (pointPtrDest->x > modelRect.right) {
				modelRect.right = pointPtrDest->x;
			}

			pointPtrDest->y = (int16)coY;
			if (pointPtrDest->y < modelRect.top) {
				modelRect.top = pointPtrDest->y;
			}
			if (pointPtrDest->y > modelRect.bottom) {
				modelRect.bottom = pointPtrDest->y;
			}

			if (coZ > 0xFFFF) {
				coZ = 0x7FFF;
			}
			pointPtrDest->z = _nearClip ? coZ : (int16)coZ;

			pointPtr++;
			pointPtrDest++;

		} while (--numOfPrimitives);
	}

	int32 numNormals = (int32)bodyData.getNormals().size();

	if (numNormals) { // process normal data
		if (_engine->isLBA2() && !bodyData.isEarlyLBA2()) {
			const Common::Array<BodyNormal> &allNormals = bodyData.getNormals();
			uint32 vIdx = 0;
			uint32 fIdx = bodyData.getNumVertexNormals();
			for (int32 boneIdx = 0; boneIdx < MAX<int32>(numBones, 1); ++boneIdx) {
				const IMatrix3x3 *lightMatrix = &_matricesTable[boneIdx];
				const int64 lx = (int64)lightMatrix->row1.x * _normalLight.x + (int64)lightMatrix->row2.x * _normalLight.y + (int64)lightMatrix->row3.x * _normalLight.z;
				const int64 ly = (int64)lightMatrix->row1.y * _normalLight.x + (int64)lightMatrix->row2.y * _normalLight.y + (int64)lightMatrix->row3.y * _normalLight.z;
				const int64 lz = (int64)lightMatrix->row1.z * _normalLight.x + (int64)lightMatrix->row2.z * _normalLight.y + (int64)lightMatrix->row3.z * _normalLight.z;

				const int32 vertexNormals = staticModel ? fIdx : bodyData.getBone(boneIdx).numVertices;
				const int32 faceNormals = staticModel ? numNormals - fIdx : bodyData.getBone(boneIdx).numNormals;
				for (int32 i = 0; i < vertexNormals && vIdx < bodyData.getNumVertexNormals(); ++i, ++vIdx) {
					if (vIdx < allNormals.size() && vIdx < ARRAYSIZE(modelData->normalTable)) {
						const BodyNormal &n = allNormals[vIdx];
						const int64 dot = lx * n.x + ly * n.y + lz * n.z;
						modelData->normalTable[vIdx] = dot > 0 ? (int16)CLIP<int32>((int32)((dot + (1LL << 29)) >> 30), 0, 15) : 0;
					}
				}
				for (int32 i = 0; i < faceNormals; ++i, ++fIdx) {
					if (fIdx < allNormals.size() && fIdx < ARRAYSIZE(modelData->normalTable)) {
						const BodyNormal &n = allNormals[fIdx];
						const int64 dot = lx * n.x + ly * n.y + lz * n.z;
						modelData->normalTable[fIdx] = dot > 0 ? (int16)CLIP<int32>((int32)((dot + (1LL << 29)) >> 30), 0, 15) : 0;
					}
				}
			}
		} else if (!staticModel) {
			uint16 *currentShadeDestination = (uint16 *)modelData->normalTable;
			IMatrix3x3 *lightMatrix = &_matricesTable[0];

			numOfPrimitives = numBones;

			int16 shadeIndex = 0;
			int16 boneIdx = 0;
			do { // for each element
				numNormals = bodyData.getBone(boneIdx).numNormals;

				if (numNormals) {
					const IMatrix3x3 matrix = *lightMatrix * _normalLight;

					for (int32 i = 0; i < numNormals; ++i) { // for each normal
						const BodyNormal &normalPtr = bodyData.getNormal(shadeIndex);

						const int32 x = (int32)normalPtr.x;
						const int32 y = (int32)normalPtr.y;
						const int32 z = (int32)normalPtr.z;

						int32 intensity = 0;
						intensity += matrix.row1.x * x + matrix.row1.y * y + matrix.row1.z * z;
						intensity += matrix.row2.x * x + matrix.row2.y * y + matrix.row2.z * z;
						intensity += matrix.row3.x * x + matrix.row3.y * y + matrix.row3.z * z;

						if (intensity > 0) {
							intensity >>= 14;
							intensity /= normalPtr.prenormalizedRange;
						} else {
							intensity = 0;
						}

						*currentShadeDestination++ = (uint16)intensity;
						++shadeIndex;
					};
				}

				++boneIdx;
				++lightMatrix;
			} while (--numOfPrimitives);
		}
	}
}

bool Renderer::affObjetIso(int32 x, int32 y, int32 z, int32 alpha, int32 beta, int32 gamma, const BodyData &bodyData, Common::Rect &modelRect, const byte *textureAtlas, const byte *fogClut, RendererInterface *rasterizer, int32 fogShade, bool staticModel) {
	IVec3 renderAngle;
	renderAngle.x = alpha;
	renderAngle.y = beta;
	renderAngle.z = gamma;

	// model render size reset
	modelRect.left = SCENE_SIZE_MAX;
	modelRect.top = SCENE_SIZE_MAX;
	modelRect.right = SCENE_SIZE_MIN;
	modelRect.bottom = SCENE_SIZE_MIN;

	IVec3 poswr; // PosXWr, PosYWr, PosZWr
	if (_typeProj == TYPE_3D) {
		poswr = longWorldRot(x, y, z) - _cameraRot;
	} else {
		poswr.x = x;
		poswr.y = y;
		poswr.z = z;
	}

	if (_engine->isLBA2()) {
		if (!bodyData.getNumVertices() || bodyData.getNumVertices() > ARRAYSIZE(_modelData.computedPoints)) {
			return false;
		}
		staticModel |= !bodyData.getNumBones();
	} else if (!bodyData.isAnimated()) {
		error("Unsupported unanimated model render for model index %i!", bodyData.hqrIndex());
	}
	// restart at the beginning of the renderTable
	RenderCommand *renderCmds = _renderCmds;
	animModel(&_modelData, bodyData, renderCmds, renderAngle, poswr, modelRect, staticModel);
	if (fogShade < 0) {
		fogShade = _engine->_screens->_exteriorPaletteLevel;
	}
	if (!renderObjectIso(bodyData, &renderCmds, &_modelData, modelRect, textureAtlas, fogClut, rasterizer ? *rasterizer : *_rasterizer, fogShade)) {
		modelRect.right = -1;
		modelRect.bottom = -1;
		modelRect.left = -1;
		modelRect.top = -1;
		return false;
	}
	return true;
}

void Renderer::drawObj3D(const Common::Rect &rect, int32 y, int32 angle, const BodyData &bodyData, RealValue &move) {
	int32 boxLeft = rect.left;
	int32 boxTop = rect.top;
	int32 boxRight = rect.right;
	int32 boxBottom = rect.bottom;
	const int32 ypos = (boxBottom + boxTop) / 2;
	const int32 xpos = (boxRight + boxLeft) / 2;

	setIsoProjection(xpos, ypos, 0);
	_engine->_interface->setClip(rect);

	Common::Rect dummy;
	if (angle == -1) {
		angle = move.getRealAngle(_engine->timerRef);
		if (move.timeValue == 0) {
			const int32 rotDuration = _engine->isLBA2() ? _engine->toSeconds(1) : LBAAngles::ANGLE_17;
			_engine->_movements->initRealAngle(angle, angle - LBAAngles::ANGLE_90, rotDuration, &move);
		}
	}
	affObjetIso(0, y, 0, LBAAngles::ANGLE_0, angle, LBAAngles::ANGLE_0, bodyData, dummy);
}

void Renderer::draw3dObject(int32 x, int32 y, const BodyData &bodyData, int32 angle, int32 cameraZoom) {
	setProjection(x, y, 128, 200, 200);
	setFollowCamera(0, 0, 0, _engine->isLBA1() ? 60 : 240, 0, 0, cameraZoom);

	Common::Rect dummy;
	affObjetIso(0, 0, 0, LBAAngles::ANGLE_0, angle, LBAAngles::ANGLE_0, bodyData, dummy);
}

void Renderer::beginHolomap(const uint8 *holomapImage, uint32 holomapImageSize) {
	_rasterizer->beginHolomap(holomapImage, holomapImageSize);
}

void Renderer::drawHolomapTriangle(const ComputedVertex *vertices, const ComputedVertex *texCoords) {
	_rasterizer->drawHolomapTriangle(vertices, texCoords);
}

void Renderer::endHolomap() {
	_rasterizer->endHolomap();
}

} // namespace TwinE
