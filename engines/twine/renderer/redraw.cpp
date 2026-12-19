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

#include "twine/renderer/redraw.h"
#include "common/memstream.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "graphics/primitives.h"
#include "graphics/surface.h"
#include "twine/audio/sound.h"
#include "twine/debugger/debug_state.h"
#include "twine/input.h"
#include "twine/menu/interface.h"
#include "twine/menu/menu.h"
#include "twine/parser/body.h"
#include "twine/parser/sprite.h"
#include "twine/renderer/renderer.h"
#include "twine/renderer/screens.h"
#include "twine/resources/hqr.h"
#include "twine/resources/resources.h"
#include "twine/scene/actor.h"
#include "twine/scene/animations.h"
#include "twine/scene/collision.h"
#include "twine/scene/extra.h"
#include "twine/scene/dart.h"
#include "twine/scene/buggy.h"
#include "twine/scene/wagon.h"
#include "twine/scene/grid.h"
#include "twine/scene/movements.h"
#include "twine/scene/rain.h"
#include "twine/scene/scene.h"
#include "twine/shared.h"
#include "twine/text.h"

namespace TwinE {

static int32 depthMargin(const BoundingBox &box) {
	return MAX(box.maxs.x - box.mins.x, box.maxs.z - box.mins.z) / 2;
}

Redraw::Redraw(TwinEEngine *engine) : _engine(engine), _bubbleSpriteIndex(engine->isLBA2() ? SPRITEHQR_LBA2_DIAG_BUBBLE_RIGHT : SPRITEHQR_DIAG_BUBBLE_LEFT) {}

void Redraw::addRedrawCurrentArea(const Common::Rect &redrawArea) {
	const int32 area = (redrawArea.right - redrawArea.left) * (redrawArea.bottom - redrawArea.top);

	for (int32 i = 0; i < _nbOptPhysBox; ++i) {
		Common::Rect &rect = _currentRedrawList[i];
		const int32 leftValue = MIN<int32>(redrawArea.left, rect.left);
		const int32 rightValue = MAX<int32>(redrawArea.right, rect.right);
		const int32 topValue = MIN<int32>(redrawArea.top, rect.top);
		const int32 bottomValue = MAX<int32>(redrawArea.bottom, rect.bottom);

		const int32 areaValue = (rightValue - leftValue) * (bottomValue - topValue);
		const int32 areaValueDiff = ((rect.right - rect.left) * (rect.bottom - rect.top) + area);
		if (areaValue < areaValueDiff) {
			rect.left = leftValue;
			rect.top = topValue;
			rect.right = rightValue;
			rect.bottom = MIN<int32>((_engine->height() - 1), bottomValue);

			assert(rect.left <= rect.right);
			assert(rect.top <= rect.bottom);
			return;
		}
	}

	if (_nbOptPhysBox == ARRAYSIZE(_currentRedrawList)) {
		_currentRedrawList[0] = Common::Rect(_engine->width() - 1, _engine->height() - 1);
		_nbOptPhysBox = 1;
		return;
	}

	Common::Rect &rect = _currentRedrawList[_nbOptPhysBox];
	rect.left = redrawArea.left;
	rect.top = redrawArea.top;
	rect.right = redrawArea.right;
	rect.bottom = MIN<int32>((_engine->height() - 1), redrawArea.bottom);

	assert(rect.left <= rect.right);
	assert(rect.top <= rect.bottom);

	_nbOptPhysBox++;
}

void Redraw::addPhysBox(const Common::Rect &rect) {
	if (!rect.isValidRect()) {
		return;
	}
	addRedrawArea(rect.left, rect.top, rect.right, rect.bottom);
}

void Redraw::addRedrawArea(int32 left, int32 top, int32 right, int32 bottom) {
	if (left < 0) {
		left = 0;
	}
	if (top < 0) {
		top = 0;
	}
	if (right >= _engine->width()) {
		right = (_engine->width() - 1);
	}
	if (bottom >= _engine->height()) {
		bottom = (_engine->height() - 1);
	}

	if (left > right || top > bottom) {
		return;
	}

	if (_nbPhysBox == ARRAYSIZE(_nextRedrawList)) {
		_nextRedrawList[0] = Common::Rect(_engine->width() - 1, _engine->height() - 1);
		_nbPhysBox = 1;
		addRedrawCurrentArea(_nextRedrawList[0]);
		return;
	}

	Common::Rect &rect = _nextRedrawList[_nbPhysBox];
	rect.left = left;
	rect.top = top;
	rect.right = right;
	rect.bottom = bottom;

	_nbPhysBox++;

	addRedrawCurrentArea(rect);
}

void Redraw::moveNextAreas() {
	_nbOptPhysBox = 0;

	for (int32 i = 0; i < _nbPhysBox; i++) {
		addRedrawCurrentArea(_nextRedrawList[i]);
	}
}

void Redraw::flipBoxes() {
	for (int32 i = 0; i < _nbOptPhysBox; i++) { // redraw areas on screen
		_engine->copyBlockPhys(_currentRedrawList[i]);
	}

	moveNextAreas();
}

void Redraw::clsBoxes() {
	for (int32 i = 0; i < _nbOptPhysBox; i++) {
		_engine->blitWorkToFront(_currentRedrawList[i]);
	}
}

void Redraw::sortDrawingList(DrawListStruct *list, int32 listSize) const { // SmallSort
	DrawListStruct* pNext;
	DrawListStruct* pSmallest;
	int32 n;

	for (listSize--; listSize > 0; listSize--) {
		pSmallest = list;
		pNext = list + 1;

		for (n = listSize; n > 0; n--) {
			if (pNext->z < pSmallest->z) {
				pSmallest = pNext;
			}
			pNext++;
		}

		if (pSmallest != list) {
			DrawListStruct tmp = *pSmallest;
			*pSmallest = *list;
			*list = tmp;
		}

		list++;
	}
}

void Redraw::posObjIncrust(OverlayListStruct *ptrdisp, int32 num) {
	// in case we have several 3D objects rotating at the same time!
	int32 x = 10;
	OverlayType type = ptrdisp->type;

	if (type == OverlayType::koInventory || type == OverlayType::koInventoryItem) {
		for (int32 n = 0; n < ARRAYSIZE(overlayList); n++) {
			OverlayListStruct *overlay = &overlayList[n];
			if (n != num && overlay->num != -1) {
				if (overlay->type == OverlayType::koInventory || overlay->type == OverlayType::koInventoryItem) {
					x += 70;
				}
			}
		}

		ptrdisp->y = 10;
		ptrdisp->x = (int16)x;
	}
}

void Redraw::clearOverlays() {
	for (OverlayListStruct &overlay : overlayList) {
		if (overlay.num != -1 && overlay.type == OverlayType::koFlash && overlay.info) {
			_engine->setPalette(_engine->_screens->_ptrPal);
		}
		overlay.num = -1;
	}
}

int32 Redraw::addOverlay(OverlayType type, int16 info0, int16 x, int16 y, int16 info1, OverlayPosType posType, int16 lifeTime) { // InitIncrustDisp
	if (type == OverlayType::koFlash) {
		// A repeated strike shares the active palette and must retain its restore flag.
		for (int i = 0; i < ARRAYSIZE(overlayList); ++i) {
			OverlayListStruct &overlay = overlayList[i];
			if (overlay.num != -1 && overlay.type == type) {
				overlay.timerEnd = _engine->timerRef + _engine->toSeconds(lifeTime);
				return i;
			}
		}
	}
	if (type == OverlayType::koSysText) {
		for (OverlayListStruct &overlay : overlayList) {
			if (overlay.type == OverlayType::koSysText) {
				overlay.num = -1;
			}
		}
	}
	for (int32 i = 0; i < ARRAYSIZE(overlayList); i++) {
		OverlayListStruct *overlay = &overlayList[i];
		if (_engine->isLBA1()) {
			if (overlay->num == -1) {
				overlay->type = type;
				overlay->num = info0;
				overlay->x = x;
				overlay->y = y;
				overlay->info = info1;
				overlay->move = posType;
				overlay->timerEnd = _engine->timerRef + _engine->toSeconds(lifeTime);
				return i;
			}
		} else {
			if (overlay->num == -1 || (overlay->num == info0 && overlay->type == type)) {
				if (overlay->num == -1 || overlay->type != type) {
					overlay->x = x;
					overlay->y = y;
				}
				if ((OverlayType)((uint8)type) == OverlayType::koNumberRange) {
					// ATTENTION: Big Trickery: counters are always displayed
					// at y=20, this allows using the Y to store the
					// current value of the counter (see FlagAnimWhoSpeak)
					overlay->y = info0;
				}
				overlay->type = type;
				overlay->num = info0;
				overlay->info = info1;
				overlay->move = posType;
				overlay->timerEnd = _engine->timerRef + _engine->toSeconds(lifeTime);
				posObjIncrust(overlay, i);
				return i;
			}
		}
	}
	return -1;
}

void Redraw::updateOverlayTypePosition(int16 x1, int16 y1, int16 x2, int16 y2) {
	const int16 newX = x2 - x1;
	const int16 newY = y2 - y1;

	for (int32 i = 0; i < ARRAYSIZE(overlayList); i++) {
		OverlayListStruct *overlay = &overlayList[i];
		if (overlay->move == OverlayPosType::koFollowActor) {
			overlay->x = newX;
			overlay->y = newY;
		}
	}
}

int32 Redraw::fillActorDrawingList(DrawListStruct *drawList, bool flagflip) {
	int32 drawListPos = 0;
	for (int32 n = 0; n < _engine->_scene->_nbObjets; n++) {
		ActorStruct *actor = _engine->_scene->getActor(n);
		actor->_workFlags.bWasDrawn = 0; // reset visible state
		actor->_workFlags.bIsTargetable = 0;

		if (_engine->_grid->_zoneGrm != -1 && actor->_posObj.y > _engine->_scene->_sceneZones[_engine->_grid->_indexGrm].maxs.y) {
			continue;
		}
		// no redraw required
		if (actor->_flags.bIsBackgrounded && !flagflip) {
			// get actor position on screen
			const IVec3 &projPos = _engine->_renderer->projectScenePoint(actor->posObj());
			// check if actor is visible on screen, otherwise don't display it
			if (projPos.x > VIEW_X0 && projPos.x < VIEW_X1(_engine) && projPos.y > VIEW_Y0 && projPos.y < VIEW_Y1(_engine)) {
				actor->_workFlags.bWasDrawn = 1;
			}
			continue;
		}
		// if the actor isn't set as hidden
		if (actor->_body == -1 || actor->_flags.bIsInvisible) {
			continue;
		}
		// get actor position on screen
		const IVec3 &projPos = _engine->_renderer->projectScenePoint(actor->posObj());

		if ((actor->_flags.bSpriteClip && projPos.x > -112 && projPos.x < _engine->width() + 112 && projPos.y > VIEW_X0 && projPos.y < _engine->height() + 171) ||
		    ((!actor->_flags.bSpriteClip) && projPos.x > VIEW_X0 && projPos.x < VIEW_X1(_engine) && projPos.y > VIEW_Y0 && projPos.y < VIEW_Y1(_engine))) {

			int32 ztri = actor->_posObj.x - _engine->_grid->_worldCube.x + actor->_posObj.z - _engine->_grid->_worldCube.z;

			// if actor is above another actor (not an exterior decor - CARRY_BY_DECORS)
			if (actor->_carryBy != -1 && !(actor->_carryBy & CARRY_BY_DECORS)) {
				const ActorStruct *standOnActor = _engine->_scene->getActor(actor->_carryBy);
				ztri = standOnActor->_posObj.x - _engine->_grid->_worldCube.x + standOnActor->_posObj.z - _engine->_grid->_worldCube.z + 2;
			}

			if (actor->_flags.bSprite3D) {
				drawList[drawListPos].type = DrawListType::DrawActorSprites;
				drawList[drawListPos].numObj = n;
				if (actor->_flags.bSpriteClip) {
					ztri = actor->_animStep.x - _engine->_grid->_worldCube.x + actor->_animStep.z - _engine->_grid->_worldCube.z;
				}
			} else {
				drawList[drawListPos].type = DrawListType::DrawObject3D;
				drawList[drawListPos].numObj = n;
			}

			if (_engine->_scene->isOutsideScene()) {
				ztri = -projPos.z;
			}
			drawList[drawListPos].z = ztri;

			drawListPos++;

			// if use shadows
			if (_engine->_cfgfile.ShadowMode != 0 && !(actor->_flags.bNoShadow)) {
				IVec3 shadowCoord = actor->posObj();
				if (actor->_carryBy != -1) {
					--shadowCoord.y;
				} else if (!_engine->isLBA2() || (actor->_brickSound >> 4) != kLba2ShallowWater) {
					shadowCoord = _engine->_movements->getShadow(actor->posObj());
				}
				drawList[drawListPos].xw = shadowCoord.x;
				drawList[drawListPos].yw = shadowCoord.y;
				drawList[drawListPos].zw = shadowCoord.z;

				drawList[drawListPos].z = ztri - 1; // save the shadow entry in the _drawList
				drawList[drawListPos].type = DrawListType::DrawShadows;
				drawList[drawListPos].numObj = _engine->isLBA2() ? n : 0;
				drawList[drawListPos].num = 1;
				drawListPos++;
			}
			if (_flagMCGA && n == _engine->_scene->_numObjFollow) {
				_sceneryViewX = projPos.x;
				_sceneryViewY = projPos.y;
			}
		}
	}
	return drawListPos;
}

int32 Redraw::fillExtraDrawingList(DrawListStruct *drawList, int32 drawListPos) { // part of AffScene
	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; i++) {
		ExtraListStruct *extra = &_engine->_extra->_extraList[i];
		if (extra->sprite == -1) {
			continue;
		}
		if (extra->type & ExtraType::TIME_IN) {
			if (_engine->timerRef - extra->spawnTime > 35) {
				extra->spawnTime = _engine->timerRef;
				extra->type &= ~ExtraType::TIME_IN;
				_engine->_sound->mixSample3D(Samples::ItemPopup, 0x1000, 1, extra->pos, -1);
			}
			continue;
		}
		if (extra->type & ExtraType::DELAYED) {
			if (_engine->timerRef > extra->spawnTime) {
				extra->type &= ~ExtraType::DELAYED;
				extra->spawnTime = _engine->timerRef;
			}
			continue;
		}
		if (extra->type & ExtraType::WAIT_MODEL_POINT) {
			continue;
		}
		if ((extra->type & ExtraType::PROTECTION) && _engine->_gameState->_magicPoint <= 15 && (_engine->timerRef & 255) < 100) {
			continue;
		}
		if (extra->type & ExtraType::ANIMATED_SPRITE) {
			const int32 elapsed = _engine->timerRef - extra->spawnTime;
			if (elapsed >= extra->scaleDuration) {
				extra->sprite = -1;
				continue;
			}
			extra->sprite = boundRuleThree(extra->body, extra->info1, extra->scaleDuration, elapsed);
		}
		if ((extra->type & ExtraType::TIME_OUT) && (extra->type & ExtraType::FLASH)) {
			if (_engine->timerRef >= extra->spawnTime + extra->payload.lifeTime - _engine->toSeconds(3)) {
				if ((_engine->timerRef + extra->spawnTime) & 8) {
					continue;
				}
			}
		}
		const IVec3 &projPos = _engine->_renderer->projectScenePoint(extra->pos);

		if (projPos.x > VIEW_X0 && projPos.x < VIEW_X1(_engine) && projPos.y > VIEW_Y0 && projPos.y < VIEW_Y1(_engine)) {
			const int32 zVal = _engine->_scene->isOutsideScene() ? -projPos.z : extra->pos.x - _engine->_grid->_worldCube.x + extra->pos.z - _engine->_grid->_worldCube.z;
			drawList[drawListPos].z = zVal;
			drawList[drawListPos].numObj = i;
			drawList[drawListPos].type = DrawListType::DrawExtras;
			drawListPos++;

			if (_engine->isLBA2() && (_engine->_cfgfile.PolygonDetails == 0 || !(extra->type & ExtraType::FLY) ||
					(extra->type & ExtraType::WAIT_NO_COL))) {
				continue;
			}
			if (_engine->_cfgfile.ShadowMode == 2 &&
				(!(extra->sprite & EXTRA_SPECIAL_MASK) || extra->sprite == kExtraModelSprite) &&
				!(extra->type & (ExtraType::DART_PROJECTILE | ExtraType::NO_EXTRA_SHADOW))) {
				const IVec3 &shadowCoord = _engine->_movements->getShadow(extra->pos);
				if (_engine->isLBA2() && shadowCoord.y == extra->pos.y) {
					continue;
				}

				drawList[drawListPos].z = zVal - 1;
				drawList[drawListPos].numObj = _engine->isLBA2() ? i : 0;
				drawList[drawListPos].type = DrawListType::DrawShadows;
				drawList[drawListPos].xw = shadowCoord.x;
				drawList[drawListPos].yw = shadowCoord.y;
				drawList[drawListPos].zw = shadowCoord.z;
				drawList[drawListPos].num = 0;
				drawListPos++;
			}
		}
	}
	return drawListPos;
}

class ShadowMask final : public Graphics::Primitives {
	Graphics::ManagedSurface &_target;
	const byte *_shade;
	const Exterior *_exterior;
	int32 _depth;

public:
	ShadowMask(Graphics::ManagedSurface &target, const byte *shade, const Exterior *exterior, int32 depth)
		: _target(target), _shade(shade), _exterior(exterior), _depth(depth) {}

	void drawPoint(int x, int y, uint32 color, void *data) override {
		if (_exterior && _exterior->depthAt(x, y, _target.w) < _depth) {
			return;
		}
		byte *pixel = (byte *)_target.getBasePtr(x, y);
		*pixel = _shade[*pixel];
	}
};

int32 Redraw::shadowHeight(int32 x, int32 z, int32 ground, int32 ceiling) const {
	if (_engine->_scene->isOutsideScene()) {
		ground = _engine->_grid->exterior().shadowHeight(_engine, x, z, ground, ceiling);
	}
	for (int i = 0; i < _engine->_scene->_nbObjets; ++i) {
		const ActorStruct *actor = _engine->_scene->getActor(i);
		if (actor->_body == -1 || actor->_flags.bIsInvisible) {
			continue;
		}
		const IVec3 mins = actor->posObj() + actor->_boundingBox.mins;
		const IVec3 maxs = actor->posObj() + actor->_boundingBox.maxs;
		if (mins.y >= ground && maxs.y <= ceiling && x >= mins.x && x <= maxs.x && z >= mins.z && z <= maxs.z) {
			ground = maxs.y;
		}
	}
	return ground;
}

void Redraw::drawLba2Shadow(const DrawListStruct &cmd) {
	const byte *clut = _engine->_screens->getClutGouraud();
	if (!clut) {
		return;
	}
	const BoundingBox *box;
	int32 beta = 0;
	int32 ceiling;
	if (cmd.num == 1) {
		const ActorStruct *actor = _engine->_scene->getActor(cmd.numObj);
		box = &actor->_boundingBox;
		beta = actor->_beta;
		ceiling = actor->posObj().y;
	} else {
		const ExtraListStruct &extra = _engine->_extra->_extraList[cmd.numObj];
		const BodyData *body = extra.sprite == kExtraModelSprite ? _engine->_resources->getObjectModel(extra.body) : nullptr;
		box = body ? &body->bbox : _engine->_resources->getSpriteBounds(extra.sprite).bbox(extra.sprite);
		if (!box) {
			return;
		}
		ceiling = extra.pos.y;
	}

	const bool outside = _engine->_scene->isOutsideScene();
	const int32 base = shadowHeight(cmd.xw, cmd.zw, cmd.yw, ceiling);
	const int32 mx = (box->mins.x + box->maxs.x) / 2;
	const int32 mz = (box->mins.z + box->maxs.z) / 2;
	const IVec2 edges[] = {{mx, box->mins.z}, {box->mins.x, mz}, {mx, box->maxs.z}, {box->maxs.x, mz}};
	IVec3 points[4];
	int32 depth = INT32_MAX;
	for (int i = 0; i < 4; ++i) {
		const IVec2 offset = _engine->_renderer->rotate(edges[i].x, edges[i].y, beta);
		const int32 x = cmd.xw + offset.x;
		const int32 z = cmd.zw + offset.y;
		const int32 ground = outside ? _engine->_grid->exterior().altitude(x, z, -1) :
			_engine->_movements->getShadow(IVec3(x, base + SIZE_BRICK_Y, z)).y;
		const int32 y = CLIP(shadowHeight(x, z, ground, base), base - 200, base + 200);
		points[i] = _engine->_renderer->projectScenePoint(IVec3(x, y, z));
		if ((outside && points[i].z <= 0) || points[i].x < INT16_MIN || points[i].x > INT16_MAX ||
				points[i].y < INT16_MIN || points[i].y > INT16_MAX) {
			return;
		}
		depth = MIN(depth, points[i].z);
	}

	// DrawOmbre joins the projected edge midpoints with four quadratic Bezier arcs.
	int px[16], py[16];
	int left = _engine->width(), top = _engine->height(), right = -1, bottom = -1;
	for (int i = 0; i < 4; ++i) {
		const IVec3 &a = points[(i + 3) % 4];
		const IVec3 &b = points[i];
		const IVec3 &c = points[(i + 1) % 4];
		for (int t = 0; t < 4; ++t) {
			const int u = (4 - t) * (4 - t);
			const int v = t * t;
			const int w = 32 - u - v;
			const int k = i * 4 + t;
			px[k] = (u * a.x + w * b.x + v * c.x) >> 5;
			py[k] = (u * a.y + w * b.y + v * c.y) >> 5;
			left = MIN(left, px[k]);
			right = MAX(right, px[k]);
			top = MIN(top, py[k]);
			bottom = MAX(bottom, py[k]);
		}
	}
	left = MAX(0, left);
	top = MAX(0, top);
	right = MIN(_engine->width() - 1, right);
	bottom = MIN(_engine->height() - 1, bottom);
	if (left >= right || top >= bottom) {
		return;
	}
	const int level = MAX(0, 15 - _engine->_scene->_shadowLevel);
	ShadowMask mask(_engine->_frontVideoBuffer, clut + level * 256, outside ? &_engine->_grid->exterior() : nullptr, depth);
	mask.drawPolygonScan(px, py, 16, Common::Rect(left, top, right, bottom + 1), 0, nullptr);
	const Common::Rect bounds(left, top, right, bottom);
	if (!outside && _engine->_interface->setClip(bounds)) {
		_engine->_grid->drawOverBrick(cmd.xw / SIZE_BRICK_XZ, base / SIZE_BRICK_Y, cmd.zw / SIZE_BRICK_XZ);
		_engine->_interface->unsetClip();
	}
	addPhysBox(bounds);
}

void Redraw::processDrawListShadows(const DrawListStruct &drawCmd) {
	if (_engine->isLBA2()) {
		drawLba2Shadow(drawCmd);
		return;
	}
	if ((int)drawCmd.num >= _engine->_resources->_spriteShadowPtr.sprites()) {
		return;
	}
	// get actor position on screen
	const IVec3 &projPos = _engine->_renderer->projectScenePoint(IVec3(drawCmd.xw, drawCmd.yw, drawCmd.zw));

	int32 spriteWidth = _engine->_resources->_spriteShadowPtr.surface(drawCmd.num).w;
	int32 spriteHeight = _engine->_resources->_spriteShadowPtr.surface(drawCmd.num).h;

	// calculate sprite size and position on screen
	Common::Rect renderRect;
	renderRect.left = projPos.x - (spriteWidth / 2);
	renderRect.top = projPos.y - (spriteHeight / 2);
	renderRect.right = projPos.x + (spriteWidth / 2);
	renderRect.bottom = projPos.y + (spriteHeight / 2);

	if (_engine->_interface->setClip(renderRect)) {
		_engine->_grid->drawSprite(renderRect.left, renderRect.top, _engine->_resources->_spriteShadowPtr, drawCmd.num);

		const int32 offset = _engine->isLBA2() ? 0 : DEMI_BRICK_XZ;
		const int32 tmpX = (drawCmd.xw + offset) / SIZE_BRICK_XZ;
		const int32 tmpY = drawCmd.yw / SIZE_BRICK_Y;
		const int32 tmpZ = (drawCmd.zw + offset) / SIZE_BRICK_XZ;

		if (_engine->_scene->isOutsideScene()) {
			_engine->_grid->exterior().recover(_engine, _engine->_interface->_clip, IVec3(drawCmd.xw, drawCmd.yw, drawCmd.zw), 0, DEMI_BRICK_XZ);
		} else {
			_engine->_grid->drawOverBrick(tmpX, tmpY, tmpZ);
		}

		addPhysBox(_engine->_interface->_clip);

		_engine->_debugState->drawClip(renderRect);
	}
	_engine->_interface->unsetClip();
}

void Redraw::processDrawListActors(const DrawListStruct &drawCmd, bool flagflip, int32 speakingActor) {
	const int32 actorIdx = drawCmd.numObj;
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	if (actor->_anim >= 0 && actorIdx != speakingActor) {
		const AnimData &animData = _engine->_resources->_animData[actor->_anim];
		BodyData &bodyData = actor->_entityDataPtr->getBody(actor->_body);
		_engine->_animations->setInterAnimObjet2(actor->_frame, animData, bodyData, &bodyData._animTimerData);
		if (_engine->isLBA2() && actor->_move == ControlMode::kBuggyManual) {
			_engine->_buggy->applyBodyPose(bodyData);
		} else if (_engine->isLBA2() && actor->_move == ControlMode::kWagon) {
			_engine->_wagon->applyBodyPose(*actor, bodyData);
		}
	}

	const IVec3 &delta = actor->posObj() - _engine->_grid->_worldCube;
	Common::Rect renderRect;
	const bool outside = _engine->_scene->isOutsideScene();

	if (!outside && actorIdx == OWN_ACTOR_SCENE_INDEX && _engine->_actor->_cropBottomScreen) {
		_engine->_interface->_clip.bottom = _engine->_actor->_cropBottomScreen;
	}

	const BodyData &body = actor->_entityDataPtr->getBody(actor->_body);
	const bool depthActor = outside && (actor->_flags.bHasZBuffer || actor->_flags.bHasZBufferInWater);
	const bool drawn = depthActor
		? _engine->_grid->exterior().drawDepthActor(_engine, actor->posObj(), actor->_beta, body, renderRect)
		: _engine->_renderer->renderIsoModel(delta, 0, actor->_beta, 0, body, renderRect);
	if (_engine->isLBA2() && actor->_workFlags.bWAIT_COORD) {
		actor->_workFlags.bWAIT_COORD = 0;
		if (actor->_pendingProjectile != -1) {
			ExtraListStruct &extra = _engine->_extra->_extraList[actor->_pendingProjectile];
			const int32 point = extra.pos.x;
			if (point >= 0 && point < (int32)body.getNumVertices()) {
				extra.pos = extra.lastPos = actor->posObj() + _engine->_renderer->modelPointInWorld(point);
				extra.spawnTime = _engine->timerRef;
				extra.type &= ~ExtraType::WAIT_MODEL_POINT;
			} else {
				extra.sprite = -1;
			}
			actor->_pendingProjectile = -1;
		}
	}
	if (!drawn) {
		return;
	}

	if (_engine->_interface->setClip(renderRect)) {
		actor->_workFlags.bWasDrawn = 1;

		if (outside && !depthActor) {
			_engine->_grid->exterior().recover(_engine, _engine->_interface->_clip, actor->posObj(),
				actor->_boundingBox.maxs.y, depthMargin(actor->_boundingBox));
		} else if (!outside) {
			const IVec3 &pos = actor->posObj();
			if (_engine->isLBA2()) {
				const bool cage = actor->_flags.bHasZBuffer || actor->_flags.bHasZBufferInWater;
				if (cage) {
					_engine->_grid->drawOverBrick3((pos.x + actor->_boundingBox.maxs.x) / SIZE_BRICK_XZ,
						pos.y / SIZE_BRICK_Y, (pos.z + actor->_boundingBox.maxs.z) / SIZE_BRICK_XZ, 0, true);
				} else {
					_engine->_grid->drawOverBrick(pos.x / SIZE_BRICK_XZ, pos.y / SIZE_BRICK_Y, pos.z / SIZE_BRICK_XZ);
				}
			} else {
				const int32 y = pos.y / SIZE_BRICK_Y + (actor->brickShape() != ShapeType::kNone);
				_engine->_grid->drawOverBrick((pos.x + DEMI_BRICK_XZ) / SIZE_BRICK_XZ, y, (pos.z + DEMI_BRICK_XZ) / SIZE_BRICK_XZ);
			}
		}

		addPhysBox(_engine->_interface->_clip);

		if (actor->_flags.bIsBackgrounded && flagflip) {
			_engine->copyBlock(_engine->_interface->_clip);
		}

		_engine->_debugState->drawClip(_engine->_interface->_clip);
	}
	_engine->_interface->unsetClip();
}

void Redraw::processDrawListActorSprites(const DrawListStruct &drawCmd, bool bgRedraw) {
	int32 actorIdx = drawCmd.numObj;
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	if (actor->_body < 0 || actor->_body >= NUM_SPRITES) {
		return;
	}
	const SpriteData &spriteData = _engine->_resources->_spriteData[actor->_body];
	const uint8 *spritePtr = _engine->_resources->_spriteTable[actor->_body];
	const SpriteDim *dim = _engine->_resources->getSpriteBounds(actor->_body).dim(actor->_body);
	if (!dim || !spriteData.sprites()) {
		return;
	}
	const bool rawSprite = _engine->_resources->isRawSprite(actor->_body);

	// get actor position on screen
	const IVec3 &projPos = _engine->_renderer->projectScenePoint(actor->posObj());

	const int32 dx = spriteData.surface().w;
	const int32 dy = spriteData.surface().h;

	// calculate sprite position on screen
	Common::Rect renderRect;
	renderRect.left = projPos.x + dim->x + (rawSprite ? spriteData.offsetX() : 0);
	renderRect.top = projPos.y + dim->y + (rawSprite ? spriteData.offsetY() : 0);
	renderRect.right = renderRect.left + dx;
	renderRect.bottom = renderRect.top + dy;

	bool validClip;
	if (actor->_flags.bSpriteClip) {
		const Common::Rect rect(_projPosScreen.x + actor->_cropLeft, _projPosScreen.y + actor->_cropTop, _projPosScreen.x + actor->_cropRight, _projPosScreen.y + actor->_cropBottom);
		validClip = _engine->_interface->setClip(rect);
	} else {
		validClip = _engine->_interface->setClip(renderRect);
	}

	if (validClip) {
		if (rawSprite) {
			_engine->_grid->drawSprite(projPos.x + dim->x, projPos.y + dim->y, spriteData);
		} else {
			// RLE actors use drawGraph for clipping (bug #12024).
			_engine->_grid->drawGraph(0, renderRect.left, renderRect.top, spritePtr);
		}

		actor->_workFlags.bWasDrawn = 1;

		if (_engine->_scene->isOutsideScene()) {
			IVec3 pos = actor->_flags.bSpriteClip ? actor->_animStep : actor->posObj();
			if (!actor->_flags.bSpriteClip) {
				pos.x += actor->_boundingBox.maxs.x;
				pos.z += actor->_boundingBox.maxs.z;
			}
			_engine->_grid->exterior().recover(_engine, _engine->_interface->_clip, pos, 0, depthMargin(actor->_boundingBox));
		} else {
			const bool lba2 = _engine->isLBA2();
			IVec3 pos = actor->_flags.bSpriteClip ? actor->_animStep : actor->posObj();
			int32 y = pos.y / SIZE_BRICK_Y;
			if (!actor->_flags.bSpriteClip) {
				pos.x += actor->_boundingBox.maxs.x;
				pos.z += actor->_boundingBox.maxs.z;
				if (!lba2 && actor->brickShape() != ShapeType::kNone) {
					++y;
				}
			}
			const int32 offset = lba2 ? 0 : DEMI_BRICK_XZ;
			const bool cage = lba2 && !actor->_flags.bSpriteClip && (actor->_flags.bHasZBuffer || actor->_flags.bHasZBufferInWater);
			_engine->_grid->drawOverBrick3((pos.x + offset) / SIZE_BRICK_XZ, y,
				(pos.z + offset) / SIZE_BRICK_XZ, (pos.y + actor->_boundingBox.maxs.y) / SIZE_BRICK_Y, cage);
		}

		addPhysBox(_engine->_interface->_clip);

		if (actor->_flags.bIsBackgrounded && bgRedraw) {
			_engine->copyBlock(_engine->_interface->_clip);
		}

		_engine->_debugState->drawClip(renderRect);
		_engine->_interface->unsetClip();
	}
}

void Redraw::drawDart(const IVec3 &position, int alpha, int beta) {
	if (const BodyData *body = _engine->_dart->model()) {
		drawExtraModel(position, alpha, beta, *body);
	}
}

void Redraw::drawExtraModel(const IVec3 &position, int alpha, int beta, const BodyData &body) {
	const bool outside = _engine->_scene->isOutsideScene();
	const IVec3 location = outside ? position : position - _engine->_grid->_worldCube;
	Common::Rect bounds;
	if (!_engine->_renderer->affObjetIso(location.x, location.y, location.z, alpha, beta, 0, body, bounds,
		nullptr, nullptr, nullptr, -1, _engine->isLBA2()) ||
		!_engine->_interface->setClip(bounds)) {
		return;
	}
	if (outside) {
		_engine->_grid->exterior().recover(_engine, _engine->_interface->_clip, position,
			body.bbox.maxs.y, depthMargin(body.bbox));
	} else {
		IVec3 pos = position;
		if (_engine->_grid->worldColBrick(pos) > ShapeType::kSolid) {
			pos.y += SIZE_BRICK_Y;
		}
		_engine->_grid->drawOverBrick3(pos.x / SIZE_BRICK_XZ, pos.y / SIZE_BRICK_Y, pos.z / SIZE_BRICK_XZ,
			(pos.y + body.bbox.maxs.y) / SIZE_BRICK_Y);
	}
	addPhysBox(_engine->_interface->_clip);
}

void Redraw::processDrawListExtras(const DrawListStruct &drawCmd) {
	int32 extraIdx = drawCmd.numObj;
	ExtraListStruct *extra = &_engine->_extra->_extraList[extraIdx];
	if (extra->type & ExtraType::DART_PROJECTILE) {
		drawDart(extra->pos, extra->modelAlpha, extra->modelBeta);
		return;
	}
	if (extra->sprite == kExtraModelSprite) {
		if (const BodyData *body = _engine->_resources->getObjectModel(extra->body)) {
			drawExtraModel(extra->pos, extra->scale, extra->modelBeta, *body);
		}
		return;
	}

	const IVec3 &projPos = _engine->_renderer->projectScenePoint(extra->pos);

	Common::Rect renderRect;
	if (extra->sprite & EXTRA_SPECIAL_MASK) {
		_engine->_extra->affSpecial(extraIdx, projPos.x, projPos.y, renderRect);
	} else {
		if (extra->sprite < 0 || extra->sprite >= NUM_SPRITES) {
			return;
		}
		const SpriteData &spritePtr = _engine->_resources->_spriteData[extra->sprite];
		const SpriteDim *dim = _engine->_resources->getSpriteBounds(extra->sprite).dim(extra->sprite);
		if (!dim || !spritePtr.sprites()) {
			return;
		}
		const int32 dx = spritePtr.surface().w;
		const int32 dy = spritePtr.surface().h;
		const byte *translucency = (extra->type & ExtraType::TRANSLUCENT) ? _engine->_screens->translucencyTable() : nullptr;
		int32 scale = 65536;
		if (_engine->isLBA2() && (_engine->_scene->isOutsideScene() || extra->scale != -1)) {
			Renderer &renderer = *_engine->_renderer;
			const IVec3 above = _engine->_scene->isOutsideScene() ?
				renderer.projectPoint(renderer.longWorldRot(extra->pos.x, extra->pos.y, extra->pos.z) + IVec3(0, 1000, 0)) :
				renderer.projectScenePoint(extra->pos + IVec3(0, 1000, 0));
			const int32 size = extra->scale > 0 ? extra->scale : 70;
			scale = (int32)CLIP<int64>((int64)(projPos.y - above.y) * 65536 / size, 0, 65536 * 32);
		}

		const int32 left = projPos.x + ((int64)dim->x * scale >> 16);
		const int32 top = projPos.y + ((int64)dim->y * scale >> 16);
		const int32 width = (int64)dx * scale >> 16;
		const int32 height = (int64)dy * scale >> 16;
		if (!width || !height) {
			return;
		}
		renderRect = Common::Rect(left, top, left + width, top + height);

		if (scale == 65536 && !translucency) {
			_engine->_grid->drawSprite(left, top, spritePtr);
		} else if (!_engine->_renderer->rasterizer()->inScene() ||
		           !_engine->_renderer->rasterizer()->drawScaledSprite(spritePtr.surface(), renderRect, translucency, _engine->_screens->getClutGeneration())) {
			const Graphics::Surface &source = spritePtr.surface();
			Common::Rect clipped = renderRect;
			clipped.clip(_engine->rect());
			for (int32 y = clipped.top; y < clipped.bottom; ++y) {
				const byte *src = (const byte *)source.getBasePtr(0, (y - top) * dy / height);
				byte *dst = (byte *)_engine->frontBuffer().getBasePtr(clipped.left, y);
				for (int32 x = clipped.left; x < clipped.right; ++x, ++dst) {
					const byte color = src[(x - left) * dx / width];
					if (color) {
						*dst = translucency ? translucency[(color << 8) | *dst] : color;
					}
				}
			}
		}
	}

	if (_engine->_interface->setClip(renderRect)) {
		if (_engine->_scene->isOutsideScene()) {
			const BoundingBox *bounds = _engine->_resources->getSpriteBounds(extra->sprite).bbox(extra->sprite);
			_engine->_grid->exterior().recover(_engine, _engine->_interface->_clip, extra->pos, 0, bounds ? depthMargin(*bounds) : 0);
		} else if (_engine->isLBA2()) {
			IVec3 pos = extra->pos;
			if (_engine->_grid->worldColBrick(pos.x, pos.y, pos.z) > ShapeType::kSolid) {
				pos.y += SIZE_BRICK_Y;
			}
			const BoundingBox *bounds = _engine->_resources->getSpriteBounds(extra->sprite).bbox(extra->sprite);
			const int32 ymax = (pos.y + (bounds ? bounds->maxs.y : 0)) / SIZE_BRICK_Y;
			_engine->_grid->drawOverBrick3(pos.x / SIZE_BRICK_XZ, pos.y / SIZE_BRICK_Y, pos.z / SIZE_BRICK_XZ, ymax);
		} else {
			const int32 xm = (extra->pos.x + DEMI_BRICK_XZ) / SIZE_BRICK_XZ;
			const int32 ym = extra->pos.y / SIZE_BRICK_Y;
			const int32 zm = (extra->pos.z + DEMI_BRICK_XZ) / SIZE_BRICK_XZ;
			_engine->_grid->drawOverBrick(xm, ym, zm);
		}
		addPhysBox(_engine->_interface->_clip);

		// show clipping area
		//drawRectBorders(renderRect);
		_engine->_interface->unsetClip();
	}
}

void Redraw::correctZLevels(DrawListStruct *listTri, int32 drawListPos) {
	ActorStruct *ptrobj = _engine->_scene->getActor(OWN_ACTOR_SCENE_INDEX);
	if (ptrobj->_flags.bIsInvisible || ptrobj->_body == -1) {
		return;
	}

	IVec3 tmin = ptrobj->posObj() + ptrobj->_boundingBox.mins;
	IVec3 tmax = ptrobj->posObj() + ptrobj->_boundingBox.maxs;
	int32 twinsenpos = -1;
	int32 twinsenz = -1;
	for (int32 pos = 0; pos < drawListPos; ++pos) {
		DrawListStruct &drawCmd = listTri[pos];
		if (drawCmd.type == DrawListType::DrawObject3D && drawCmd.numObj == OWN_ACTOR_SCENE_INDEX) {
			twinsenpos = pos;
			twinsenz = drawCmd.z;
			break;
		}
	}

	if (twinsenpos == -1) {
		return;
	}

	for (int32 n = 0; n < drawListPos; ++n) {
		DrawListStruct &ptrtri = listTri[n];
		uint32 typeobj = ptrtri.type;
		int32 numobj = ptrtri.numObj;
		switch (typeobj) {
		default:
			break;
		case DrawListType::DrawActorSprites:
			ptrobj = _engine->_scene->getActor(numobj);
			if (ptrobj->_flags.bSpriteClip) {
				IVec3 pmin = ptrobj->_animStep + ptrobj->_boundingBox.mins;
				IVec3 pmax = ptrobj->_animStep + ptrobj->_boundingBox.maxs;

				if (pmax.x > tmin.x && pmin.x < tmax.x) {
					if (pmax.z <= tmin.z) {
						// twinsen after
						if (twinsenz < ptrtri.z) {
							// correct the error
							listTri[twinsenpos].z = ptrtri.z;
							listTri[twinsenpos].numObj = ptrtri.numObj;
							listTri[twinsenpos].type = ptrtri.type;

							ptrtri.numObj = OWN_ACTOR_SCENE_INDEX;
							ptrtri.type = DrawListType::DrawObject3D;
							ptrtri.z = (int16)twinsenz;

							twinsenpos = n;
							numobj = -1;
							break;
						}
					}
					if (pmin.z >= tmax.z) {
						// twinsen before
						if (twinsenz > ptrtri.z) {
							// correct the error
							listTri[twinsenpos].z = ptrtri.z;
							listTri[twinsenpos].numObj = ptrtri.numObj;
							listTri[twinsenpos].type = ptrtri.type;

							ptrtri.numObj = OWN_ACTOR_SCENE_INDEX;
							ptrtri.type = DrawListType::DrawObject3D;
							ptrtri.z = (int16)twinsenz;

							twinsenpos = n;
							numobj = -1;
							break;
						}
					}
					break;
				}

				if (pmax.z > tmin.z && pmin.z < tmax.z) {
					if (pmax.x <= tmin.x) {
						// twinsen after
						if (twinsenz < ptrtri.z) {
							// correct the error
							listTri[twinsenpos].z = ptrtri.z;
							listTri[twinsenpos].numObj = ptrtri.numObj;
							listTri[twinsenpos].type = ptrtri.type;

							ptrtri.numObj = OWN_ACTOR_SCENE_INDEX;
							ptrtri.type = DrawListType::DrawObject3D;
							ptrtri.z = (int16)twinsenz;

							twinsenpos = n;
							numobj = -1;
							break;
						}
					} else {
						// twinsen before
						if (twinsenz > ptrtri.z) {
							// correct the error
							listTri[twinsenpos].z = ptrtri.z;
							listTri[twinsenpos].numObj = ptrtri.numObj;
							listTri[twinsenpos].type = ptrtri.type;

							ptrtri.numObj = OWN_ACTOR_SCENE_INDEX;
							ptrtri.type = DrawListType::DrawObject3D;
							ptrtri.z = (int16)twinsenz;

							twinsenpos = n;
							numobj = -1;
							break;
						}
					}
				}
			}
			break;
		}
		if (numobj == -1) {
			break;
		}
	}
}

void Redraw::processDrawList(DrawListStruct *drawList, int32 drawListPos, bool bgRedraw, int32 speakingActor) {
	bool shadowtwinsen = false;
	for (int32 pos = 0; pos < drawListPos; ++pos) {
		const DrawListStruct &drawCmd = drawList[pos];
		const uint32 flags = drawCmd.type;
		if (flags == DrawListType::DrawObject3D) {
			// this is correcting a bug that came with correctZLevels() - original sources
			if (_engine->_cfgfile.ShadowMode != 0 && drawCmd.numObj == OWN_ACTOR_SCENE_INDEX && !shadowtwinsen) {
				for (int32 i = pos; i < drawListPos; i++) {
					if (drawList[i].numObj == OWN_ACTOR_SCENE_INDEX && drawList[i].type == DrawListType::DrawShadows &&
						(_engine->isLBA1() || drawList[i].num == 1)) {
						shadowtwinsen = true;
						processDrawListShadows(drawList[i]);
						drawList[i].type = (uint32)-1; // invalidate shadow entry
						break;
					}
				}
			}
			processDrawListActors(drawCmd, bgRedraw, speakingActor);
		} else if (flags == DrawListType::DrawShadows && !_engine->_actor->_cropBottomScreen) {
			if (drawCmd.numObj == OWN_ACTOR_SCENE_INDEX && (_engine->isLBA1() || drawCmd.num == 1)) {
				shadowtwinsen = true;
			}
			processDrawListShadows(drawCmd);
		} else if (flags == DrawListType::DrawActorSprites) {
			processDrawListActorSprites(drawCmd, bgRedraw);
		} else if (flags == DrawListType::DrawExtras) {
			processDrawListExtras(drawCmd);
		} else if (flags == DrawListType::DrawDart) {
			const Dart::T_DART &dart = _engine->_dart->ListDart[drawCmd.numObj];
			drawDart(IVec3(dart.PosX, dart.PosY, dart.PosZ), dart.Alpha, dart.Beta);
		} else if (flags == DrawListType::DrawFlow) {
			Common::Rect damage;
			_engine->_extra->drawPixelFlow(drawCmd.numObj, damage);
			if (!damage.isEmpty()) {
				addPhysBox(damage);
			}
		}

		_engine->_interface->unsetClip();
	}
}

void Redraw::renderOverlays() {
	for (int32 i = 0; i < OVERLAY_MAX_ENTRIES; i++) {
		OverlayListStruct *overlay = &overlayList[i];
		if (overlay->num == -1) {
			continue;
		}
		// process position overlay
		switch ((OverlayPosType)(uint8)overlay->move) {
		case OverlayPosType::koNormal: // wait number of seconds and die
			if (_engine->timerRef >= overlay->timerEnd) {
				overlay->num = -1;
				if (overlay->type == OverlayType::koRain) {
					_engine->_flagRain = false;
					for (const OverlayListStruct &other : overlayList) {
						if (other.num != -1 && other.type == OverlayType::koRain && other.timerEnd > _engine->timerRef) {
							_engine->_flagRain = true;
							break;
						}
					}
				} else if (overlay->type == OverlayType::koFlash && overlay->info) {
					_engine->setPalette(_engine->_screens->_ptrPal);
				}
				continue;
			}
			break;
		case OverlayPosType::koFollowActor: { // follow obj coordinates for number of seconds and die
			ActorStruct *actor2 = _engine->_scene->getActor(overlay->info);

			const IVec3 &projPos = _engine->_renderer->projectScenePoint(IVec3(actor2->_posObj.x, actor2->_posObj.y + actor2->_boundingBox.maxs.y, actor2->_posObj.z));

			overlay->x = projPos.x;
			overlay->y = projPos.y;

			if (_engine->timerRef >= overlay->timerEnd) {
				overlay->num = -1;
				continue;
			}
			break;
		}
		case OverlayPosType::koActorCountdown: {
			const int32 index = (uint16)overlay->move >> 8;
			if (index >= _engine->_scene->_nbObjets || _engine->_scene->getActor(index)->_body == -1) {
				overlay->num = -1;
				continue;
			}
			const ActorStruct &actor = *_engine->_scene->getActor(index);
			const IVec3 point = _engine->_renderer->projectScenePoint(actor.posObj() + IVec3(0, actor._boundingBox.maxs.y, 0));
			overlay->x = point.x;
			overlay->y = point.y;
			if (_engine->timerRef >= overlay->timerEnd) {
				--overlay->num;
				overlay->timerEnd += _engine->toSeconds(1);
				continue;
			}
			break;
		}
		}

		// process overlay type
		const int32 yOffset = ((int)overlay->type & INCRUST_YCLIP) ? _engine->_scene->_cinemaHeight : 0;
		switch ((OverlayType)(uint8)overlay->type) {
		case OverlayType::koSprite: {
			if (overlay->num < 0 || overlay->num >= NUM_SPRITES) {
				break;
			}
			const SpriteData &spritePtr = _engine->_resources->_spriteData[overlay->num];
			const SpriteDim *dim = _engine->_resources->getSpriteBounds(overlay->num).dim(overlay->num);
			if (!dim || !spritePtr.sprites()) {
				break;
			}
			const int32 spriteWidth = spritePtr.surface().w;
			const int32 spriteHeight = spritePtr.surface().h;

			Common::Rect renderRect;
			renderRect.left = dim->x + overlay->x;
			renderRect.top = dim->y + overlay->y + yOffset;
			renderRect.right = renderRect.left + spriteWidth;
			renderRect.bottom = renderRect.top + spriteHeight;

			_engine->_grid->drawSprite(renderRect.left, renderRect.top, spritePtr);

			addPhysBox(_engine->_interface->_clip);
			break;
		}
		case OverlayType::koNumber: {
			char text[10];
			snprintf(text, sizeof(text), "%d", overlay->num);

			const int32 textLength = _engine->_text->sizeFont(text);
			const int32 textHeight = 48;

			Common::Rect renderRect;
			renderRect.left = overlay->x - (textLength / 2);
			renderRect.top = overlay->y - 24;
			renderRect.right = overlay->x + (textLength / 2);
			renderRect.bottom = overlay->y + textHeight;

			_engine->_interface->setClip(renderRect);

			_engine->_text->setFontColor(overlay->info);

			_engine->_text->drawText(renderRect.left, renderRect.top, text);

			addPhysBox(_engine->_interface->_clip);

			_engine->_interface->unsetClip();
			break;
		}
		case OverlayType::koNumberRange: {
			const bool lba2 = _engine->isLBA2();
			const int32 duration = lba2 ? _engine->toSeconds(2) : 100;
			const int32 range = boundRuleThree(overlay->info, overlay->num, duration, overlay->timerEnd - _engine->timerRef - _engine->toSeconds(1));

			char text[10];
			Common::sprintf_s(text, "%d", range);

			const int32 textLength = _engine->_text->sizeFont(text);
			const int32 textHeight = 48;

			Common::Rect renderRect;
			renderRect.left = lba2 ? overlay->x : overlay->x - textLength / 2;
			renderRect.top = (lba2 ? 20 : overlay->y) - 24 + yOffset;
			renderRect.right = lba2 ? renderRect.left + textLength : overlay->x + textLength / 2;
			renderRect.bottom = lba2 ? renderRect.top + textHeight : overlay->y + textHeight;

			_engine->_interface->setClip(renderRect);

			_engine->_text->setFontColor(COLOR_GOLD);

			_engine->_text->drawText(renderRect.left, renderRect.top, text);

			addPhysBox(_engine->_interface->_clip);
			_engine->_interface->unsetClip();
			break;
		}
		case OverlayType::koInventory:
		case OverlayType::koInventoryItem: {
			const int32 item = overlay->num;
			const bool lba2 = _engine->isLBA2();
			const int x = lba2 ? overlay->x : 10;
			const int y = lba2 ? overlay->y + yOffset : 10;
			const int size = lba2 ? 60 : 69;
			const Common::Rect rect(x, y, x + size, y + size);

			_engine->_interface->box(rect, COLOR_BLACK);
			_engine->_interface->setClip(rect);

			const BodyData *bodyPtr = _engine->_resources->getInventoryModel(item);
			_overlayRotation += 1; // overlayRotation += 8;
			if (bodyPtr != nullptr && bodyPtr->getNumVertices() > 0) {
				if (lba2 && !_engine->_interface->_animateTexture) {
					_engine->_resources->animateBodyTexture();
				}
				_engine->_renderer->draw3dObject(x + 30, y + 30, *bodyPtr, _overlayRotation, 16000);
			}
			_engine->_menu->drawRectBorders(rect);
			addPhysBox(rect);
			_engine->_gameState->init3DGame();
			_engine->_interface->unsetClip();
			break;
		}
		case OverlayType::koText: {
			char text[256];
			_engine->_text->getMenuText((TextId)overlay->num, text, sizeof(text));

			const int32 textLength = _engine->_text->sizeFont(text);
			const int32 textHeight = 48;

			Common::Rect renderRect;
			renderRect.left = overlay->x - (textLength / 2);
			renderRect.top = overlay->y - (textHeight / 2);
			renderRect.right = overlay->x + (textLength / 2);
			renderRect.bottom = overlay->y + textHeight;

			renderRect.clip(_engine->rect());

			_engine->_interface->setClip(renderRect);

			_engine->_text->setFontColor(_engine->_scene->getActor(overlay->info)->_talkColor);

			_engine->_text->drawText(renderRect.left, renderRect.top, text);

			addPhysBox(_engine->_interface->_clip);
			_engine->_interface->unsetClip();
			break;
		}
		case OverlayType::koSysText: {
			if (overlay->num < 0 || overlay->num > (int)HeroBehaviourType::kDiscrete) {
				break;
			}
			const TextEntry *entry = _engine->_resources->getText(TextBankId::Options_and_menus, (TextId)(80 + overlay->num));
			if (!entry) {
				break;
			}
			const char *text = entry->string.c_str();
			const Common::Rect rect(overlay->x, overlay->y, overlay->x + _engine->_text->sizeFont(text) + 1, overlay->y + 48);
			if (_engine->_interface->setClip(rect)) {
				_engine->_text->setFontColor(COLOR_BLACK);
				_engine->_text->drawText(overlay->x + 2, overlay->y + 4, text);
				_engine->_text->setFontColor(overlay->info);
				_engine->_text->drawText(overlay->x, overlay->y, text);
				addPhysBox(_engine->_interface->_clip);
			}
			_engine->_interface->unsetClip();
			break;
		}
		case OverlayType::koFlash:
			if ((_engine->timerRef & 255) > 100 && !_engine->_screens->_flagFade) {
				if (overlay->info) {
					_engine->setPalette(_engine->_screens->_ptrPal);
					overlay->info = 0;
				} else {
					Graphics::Palette palette{0};
					if (_engine->_screens->loadLba2Palette(2, palette)) {
						_engine->setPalette(palette);
						overlay->info = 1;
					}
				}
			}
			break;
		case OverlayType::koRain:
		case OverlayType::koMax:
			break;
		}
	}
}

void Redraw::setRenderText(const Common::String &text) {
	_text = text;
	if (_text.empty()) {
		_textDisappearTime = -1;
	} else {
		_textDisappearTime = _engine->timerRef + _engine->toSeconds(1);
	}
}

void Redraw::renderText() {
	if (_text.empty()) {
		return;
	}

	if (_textDisappearTime != -1 && _engine->timerRef > _textDisappearTime) {
		_text.clear();
		_textDisappearTime = -1;
		return;
	}
	_engine->_text->setFontColor(COLOR_WHITE);

	const int padding = 10;
	const int x = padding;
	const int height = _engine->_text->lineHeight;
	const int y = _engine->height() - height - padding;
	const int width = _engine->_text->sizeFont(_text.c_str());
	_engine->_text->drawText(x, y, _text.c_str(), true);
	_engine->copyBlockPhys(x, y, x + width, y + height);
	const Common::Rect redraw(x, y, x + width, y + height);
	addPhysBox(redraw);
}

void Redraw::fillBackground(uint8 color) {
	_engine->_renderer->drawBox(_engine->rect(), color, _engine->rect());
}

void Redraw::drawScene(bool flagflip, bool rainFalls, int32 speakingActor) { // AffScene
	int32 tmp_projPosX = _projPosScreen.x;
	int32 tmp_projPosY = _projPosScreen.y;

	_engine->_interface->unsetClip();

	if (!flagflip) {
		_engine->_renderer->rasterizer()->beginScene(_engine->_workVideoBuffer, false);
		clsBoxes();
	} else {
		_engine->saveTimer(false);
		if (_engine->_scene->_newCube != SCENE_CEILING_GRID_FADE_1 && _engine->_scene->_newCube != SCENE_CEILING_GRID_FADE_2) {
			_engine->_screens->fadeToBlack(_engine->_screens->_ptrPal);
		}

		_engine->_grid->redrawGrid();

		updateOverlayTypePosition(tmp_projPosX, tmp_projPosY, _projPosScreen.x, _projPosScreen.y);

		_engine->saveFrontBuffer();

		if (_engine->_scene->_newCube != SCENE_CEILING_GRID_FADE_1 && _engine->_scene->_newCube != SCENE_CEILING_GRID_FADE_2) {
			_engine->_screens->fadeToPal(_engine->_screens->_ptrPal);
		}
	}

	if (_engine->isLBA2() && _engine->_interface->_animateTexture) {
		_engine->_resources->animateBodyTexture();
	}

	DrawListStruct drawList[2 * (NUM_MAX_ACTORS + EXTRA_MAX_ENTRIES) + MAX_DARTS + PixelFlowLimits::kFlows];
	int32 drawListPos = fillActorDrawingList(drawList, flagflip);
	drawListPos = fillExtraDrawingList(drawList, drawListPos);
	if (_engine->isLBA2()) {
		const Common::Array<PixelFlow> &flows = _engine->_extra->_pixelFlows;
		for (uint i = 0; i < flows.size(); ++i) {
			const IVec3 &position = flows[i].origin;
			DrawListStruct &entry = drawList[drawListPos++];
			entry.z = _engine->_scene->isOutsideScene() ? -_engine->_renderer->projectScenePoint(position).z :
				position.x - _engine->_grid->_worldCube.x + position.z - _engine->_grid->_worldCube.z;
			entry.type = DrawListType::DrawFlow;
			entry.numObj = i;
		}
		for (int i = 0; i < MAX_DARTS; ++i) {
			const Dart::T_DART &dart = _engine->_dart->ListDart[i];
			if ((dart.Flags & DART_TAKEN) || dart.NumCube != _engine->_scene->_numCube) {
				continue;
			}
			const IVec3 pos(dart.PosX, dart.PosY, dart.PosZ);
			const IVec3 projected = _engine->_renderer->projectScenePoint(pos);
			if (projected.x > VIEW_X0 && projected.x < VIEW_X1(_engine) &&
				projected.y > VIEW_Y0 && projected.y < VIEW_Y1(_engine)) {
				DrawListStruct &entry = drawList[drawListPos++];
				entry.z = _engine->_scene->isOutsideScene() ? -projected.z :
					pos.x - _engine->_grid->_worldCube.x + pos.z - _engine->_grid->_worldCube.z;
				entry.numObj = i;
				entry.type = DrawListType::DrawDart;
			}
		}
	}

	_nbPhysBox = 0;
	sortDrawingList(drawList, drawListPos);
	if (!_engine->_scene->isOutsideScene()) {
		correctZLevels(drawList, drawListPos);
	}
	processDrawList(drawList, drawListPos, flagflip, speakingActor);

	if (rainFalls) {
		_engine->_rain->AffRain();
	}
	_engine->_debugState->renderDebugView();

	if (_engine->isLBA2()) {
		Scene &scene = *_engine->_scene;
		const int32 elapsed = _engine->timerRef - scene._cinemaStartTime;
		scene._cinemaHeight = boundRuleThree(scene._cinemaStartHeight, scene._cinemaMode ? 40 : 0,
			scene._cinemaDuration, elapsed);
		const int32 height = scene._cinemaHeight;
		if (height > 0) {
			const Common::Rect top(0, 0, _engine->width(), height);
			const Common::Rect bottom(0, _engine->height() - height, _engine->width(), _engine->height());
			_engine->_interface->box(top, COLOR_BLACK);
			_engine->_interface->box(bottom, COLOR_BLACK);
			addPhysBox(top);
			addPhysBox(bottom);
		}
	}
	renderOverlays();
	renderText();

	_engine->_interface->unsetClip();

	// need to be here to fade after drawing all actors in scene
	if (_engine->_scene->_newCube == SCENE_CEILING_GRID_FADE_2) {
		_engine->_scene->_newCube = SCENE_CEILING_GRID_FADE_1;
	}

	if (flagflip) {
		moveNextAreas();
		_engine->restoreTimer();
	} else {
		flipBoxes();
	}

	if (_engine->_screens->_flagFade) {
		if (_engine->_screens->_flagPalettePcx) {
			_engine->_screens->fadeToPal(_engine->_screens->_palettePcx);
		} else {
			_engine->_screens->fadeToPal(_engine->_screens->_ptrPal);
		}
		_engine->_screens->_flagFade = false;
	}
}

void Redraw::drawBubble(int32 actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);

	// get actor position on screen
	const IVec3 &projPos = _engine->_renderer->projectScenePoint(IVec3(actor->_posObj.x, actor->_posObj.y + actor->_boundingBox.maxs.y, actor->_posObj.z));

	if (actorIdx != _bubbleActor) {
		_bubbleSpriteIndex ^= 1;
		_bubbleActor = actorIdx;
	}

	const SpriteData &spritePtr = _engine->_resources->_spriteData[_bubbleSpriteIndex];
	if (!spritePtr.sprites()) {
		return;
	}
	const int32 spriteWidth = spritePtr.surface().w;
	const int32 spriteHeight = spritePtr.surface().h;

	// calculate sprite position on screen
	Common::Rect renderRect;
	if (_bubbleSpriteIndex == (_engine->isLBA2() ? SPRITEHQR_LBA2_DIAG_BUBBLE_LEFT : SPRITEHQR_DIAG_BUBBLE_RIGHT)) {
		renderRect.left = projPos.x + 10;
	} else {
		renderRect.left = projPos.x - 10 - spriteWidth;
	}
	renderRect.top = projPos.y - 20;
	renderRect.right = spriteWidth + renderRect.left - 1;
	renderRect.bottom = spriteHeight + renderRect.top - 1;

	if (_engine->_interface->setClip(renderRect)) {
		_engine->_grid->drawSprite(renderRect.left, renderRect.top, spritePtr);
		_engine->_interface->unsetClip();
	}
}

} // namespace TwinE
