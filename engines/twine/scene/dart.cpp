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

#include "twine/scene/dart.h"
#include "twine/audio/sound.h"
#include "twine/renderer/redraw.h"
#include "twine/resources/resources.h"
#include "twine/scene/extra.h"
#include "twine/scene/gamestate.h"
#include "twine/scene/scene.h"

namespace TwinE {

const BodyData *Dart::model() const {
	const auto &models = _engine->_resources->_objFixTable;
	if (models.size() <= BODY_3D_DART || !models[BODY_3D_DART].getNumVertices()) {
		return nullptr;
	}
	return &models[BODY_3D_DART];
}

void Dart::InitDarts() {
	const BodyData *body = model();
	for (T_DART &dart : ListDart) {
		dart = T_DART();
		dart.Body = BODY_3D_DART;
		dart.NumCube = -1;
		if (body) {
			const IVec3 size = body->bbox.maxs - body->bbox.mins;
			const int32 radius = (size.x + size.z) / 4;
			dart.XMin = dart.ZMin = -radius;
			dart.XMax = dart.ZMax = radius;
			dart.YMin = body->bbox.mins.y;
			dart.YMax = body->bbox.maxs.y;
		}
	}
}

int32 Dart::GetDart() {
	for (int i = 0; i < MAX_DARTS; ++i) {
		if (ListDart[i].Flags & DART_TAKEN) {
			return i;
		}
	}
	return -1;
}

void Dart::TakeAllDarts() {
	for (T_DART &dart : ListDart) {
		dart.Flags |= DART_TAKEN;
	}
	_engine->_gameState->setDarts(MAX_DARTS);
}

void Dart::throwDart(const IVec3 &position, int alpha, int beta, int speed, uint8 weight) {
	GameState &game = *_engine->_gameState;
	const int count = game.hasGameFlag(kiDart);
	if (count <= 0 || !model()) {
		return;
	}

	constexpr int hitStrength = 8;
	const int slot = _engine->_extra->throwExtra(OWN_ACTOR_SCENE_INDEX, position.x, position.y, position.z,
		BODY_3D_DART, alpha, beta, speed, weight, hitStrength);
	if (slot >= 0) {
		ExtraListStruct &dart = _engine->_extra->_extraList[slot];
		dart.type = (dart.type | ExtraType::DART_PROJECTILE) & ~ExtraType::WAIT_NO_COL;
		dart.modelAlpha = alpha;
		dart.modelBeta = beta;
		game.setDarts(count - 1);
	}
}

void Dart::landDart(const IVec3 &position, int alpha, int beta) {
	const int slot = GetDart();
	if (slot < 0) {
		return;
	}
	T_DART &dart = ListDart[slot];
	dart.Flags &= ~DART_TAKEN;
	dart.NumCube = _engine->_scene->_numCube;
	dart.PosX = position.x;
	dart.PosY = position.y;
	dart.PosZ = position.z;
	dart.Alpha = alpha;
	dart.Beta = beta;
}

void Dart::CheckDartCol(ActorStruct *ptrobj) {
	int32 n;
	T_DART *ptrd;
	int32 x0, y0, z0, x1, y1, z1;
	int32 xt0, yt0, zt0, xt1, yt1, zt1;

	if (ptrobj->_flags.bIsInvisible)
		return;

	x0 = ptrobj->_posObj.x + ptrobj->_boundingBox.mins.x;
	x1 = ptrobj->_posObj.x + ptrobj->_boundingBox.maxs.x;
	y0 = ptrobj->_posObj.y + ptrobj->_boundingBox.mins.y;
	y1 = ptrobj->_posObj.y + ptrobj->_boundingBox.maxs.y;
	z0 = ptrobj->_posObj.z + ptrobj->_boundingBox.mins.z;
	z1 = ptrobj->_posObj.z + ptrobj->_boundingBox.maxs.z;

	ptrd = ListDart;

	for (n = 0; n < MAX_DARTS; n++, ptrd++) {
		if (ptrd->NumCube == _engine->_scene->_numCube && !(ptrd->Flags & DART_TAKEN)) {
			xt0 = ptrd->PosX + ptrd->XMin;
			xt1 = ptrd->PosX + ptrd->XMax;
			yt0 = ptrd->PosY + ptrd->YMin;
			yt1 = ptrd->PosY + ptrd->YMax;
			zt0 = ptrd->PosZ + ptrd->ZMin;
			zt1 = ptrd->PosZ + ptrd->ZMax;

			if (x0 < xt1 && x1 > xt0 && y0 < yt1 && y1 > yt0 && z0 < zt1 && z1 > zt0) {
				ptrd->Flags |= DART_TAKEN;

				_engine->_gameState->addDart();

				_engine->_sound->mixSample3D(Samples::Lba2ItemFound, 0x1000, 1, IVec3(ptrd->PosX, ptrd->PosY, ptrd->PosZ), -1);
				constexpr int dartSprite = 2;
				_engine->_redraw->addOverlay(OverlayType::koSprite, dartSprite, 15, 30, 0, OverlayPosType::koNormal, 2);
			}
		}
	}
}

} // namespace TwinE
