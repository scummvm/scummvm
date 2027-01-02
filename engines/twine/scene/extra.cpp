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

#include "twine/scene/extra.h"
#include "common/array.h"
#include "common/endian.h"
#include "common/util.h"
#include <cmath>
#include "twine/audio/sound.h"
#include "twine/input.h"
#include "twine/menu/interface.h"
#include "twine/renderer/redraw.h"
#include "twine/renderer/renderer.h"
#include "twine/resources/resources.h"
#include "twine/scene/actor.h"
#include "twine/scene/collision.h"
#include "twine/scene/dart.h"
#include "twine/scene/gamestate.h"
#include "twine/scene/grid.h"
#include "twine/scene/movements.h"
#include "twine/scene/scene.h"
#include "twine/shared.h"
#include "twine/twine.h"

namespace TwinE {

constexpr int kLightningSprite = 21;
constexpr uint32 kLightningStages = ExtraType::LIGHTNING_ORBIT | ExtraType::LIGHTNING_GATHER | ExtraType::LIGHTNING_RISE;

/** Hit Stars shape info */
static const ShapeData hitStarsData[]{
	{4, -6},
	{19, -6},
	{7, 2},
	{12, 16},
	{0, 7},
	{-12, 16},
	{-7, 2},
	{-19, -6},
	{-4, -6}};

/** Explode Cloud shape info */
static const ShapeData explodeCloudData[]{
	{0, -20},
	{6, -16},
	{8, -10},
	{14, -12},
	{20, -4},
	{18, 4},
	{12, 4},
	{16, 8},
	{8, 16},
	{2, 12},
	{-4, 18},
	{-10, 16},
	{-12, 8},
	{-16, 10},
	{-20, 4},
	{-12, -8},
	{-6, -6},
	{-10, -12}};

const ExtraShape hitStarsShape { ARRAYSIZE(hitStarsData), hitStarsData };
const ExtraShape explodeCloudShape { ARRAYSIZE(explodeCloudData), explodeCloudData };

Extra::Extra(TwinEEngine *engine) : _engine(engine) {}

int32 Extra::extraSearch(int32 actorIdx, int32 x, int32 y, int32 z, int32 spriteIdx, int32 targetActor, int32 maxSpeed, int32 strengthOfHit) { // ExtraSearch
	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; i++) {
		ExtraListStruct *extra = &_extraList[i];
		if (extra->sprite != -1) {
			continue;
		}
		extra->sprite = spriteIdx;
		extra->type = ExtraType::SEARCH_OBJ;
		extra->scale = -1;
		extra->info1 = 0;
		extra->pos.x = x;
		extra->pos.y = y;
		extra->pos.z = z;
		extra->payload.actorIdx = actorIdx;
		extra->spawnTime = targetActor;
		extra->destPos.z = maxSpeed;
		extra->strengthOfHit = strengthOfHit;

		_engine->_movements->initRealValue(LBAAngles::ANGLE_0, maxSpeed, LBAAngles::ANGLE_17, &extra->trackActorMove);
		const ActorStruct *actor = _engine->_scene->getActor(targetActor);
		extra->angle = _engine->_movements->getAngle(extra->pos, actor->posObj());
		return i;
	}
	return -1;
}

int32 Extra::addExtraExplode(int32 x, int32 y, int32 z) {
	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; i++) {
		ExtraListStruct *extra = &_extraList[i];
		if (extra->sprite != -1) {
			continue;
		}
		extra->sprite = SPRITEHQR_EXPLOSION_FIRST_FRAME;
		extra->type = ExtraType::TIME_OUT | ExtraType::EXPLOSION;
		extra->scale = -1;
		extra->info1 = 0;
		extra->pos.x = x;
		extra->pos.y = y;
		extra->pos.z = z;
		extra->payload.lifeTime = 40;
		extra->spawnTime = _engine->timerRef;
		extra->strengthOfHit = 0;
		return i;
	}
	return -1;
}

void Extra::clearExtra() {
	_pixelFlows.clear();
	_nextProtectionDrain = 0;
	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; i++) {
		ExtraListStruct *extra = &_extraList[i];
		extra->sprite = -1;
		extra->type = 0;
		extra->info1 = 1;
		extra->body = -1;
		extra->scale = -1;
		extra->scaleEnd = 0;
		extra->scaleDuration = 0;
		extra->rotationPeriod = 0;
		extra->impactAngle = 0;
	}
}

void Extra::createPixelFlow(const IVec3 &position, int32 beta, uint8 index) {
	if (_pixelFlows.size() >= PixelFlowLimits::kFlows || index >= _engine->_resources->_flowSize / kLba2FlowRecordSize) {
		return;
	}
	const byte *record = _engine->_resources->_flowPtr + index * kLba2FlowRecordSize;
	const int32 count = CLIP<int32>(READ_LE_INT16(record + 26), 0, PixelFlowLimits::kDots);
	if (!count) {
		return;
	}
	PixelFlow flow;
	flow.origin = position;
	flow.bounds.mins = IVec3(READ_LE_INT16(record + 8), READ_LE_INT16(record + 10), READ_LE_INT16(record + 12));
	flow.bounds.maxs = IVec3(READ_LE_INT16(record + 14), READ_LE_INT16(record + 16), READ_LE_INT16(record + 18));
	flow.startTime = _engine->timerRef;
	const int32 delay = READ_LE_INT16(record + 20);
	// FLOW.HQR stores the early demo's delay in ticks.
	const int32 delayUnit = _engine->isLBA2Demo1996() ? _engine->timerTick() : 1;
	const int32 speed = READ_LE_INT16(record + 22);
	const int32 weight = READ_LE_INT16(record + 24);
	const int32 bank = READ_LE_INT16(record + 28);
	const int32 alpha = READ_LE_INT16(record);
	const int32 spreadAlpha = MAX<int32>(0, READ_LE_INT16(record + 4));
	const int32 spreadBeta = MAX<int32>(0, READ_LE_INT16(record + 6));
	beta += READ_LE_INT16(record + 2);

	flow.dots.resize(count);
	for (PixelFlowDot &dot : flow.dots) {
		dot.pos = position;
		const int32 velocity = speed + _engine->getRandomNumber(MAX<int32>(1, speed / 2));
		dot.weight = weight + _engine->getRandomNumber(MAX<int32>(1, weight / 2));
		const IVec2 pitch = _engine->_renderer->rotate(velocity, 0, alpha + _engine->getRandomNumber(spreadAlpha) - spreadAlpha / 2);
		const IVec2 heading = _engine->_renderer->rotate(0, pitch.x, beta + _engine->getRandomNumber(spreadBeta) - spreadBeta / 2);
		dot.velocity = IVec3(heading.x, -pitch.y, heading.y);
		dot.delay = delay > 0 ? _engine->getRandomNumber(delay) * delayUnit : 0;
		dot.color = CLIP<int32>(16 * bank + record[30] + _engine->getRandomNumber(record[31]), 0, 255);
	}
	_pixelFlows.push_back(flow);
}

void Extra::updatePixelFlows() {
	for (uint i = 0; i < _pixelFlows.size();) {
		PixelFlow &flow = _pixelFlows[i];
		const int64 time = int64(_engine->timerRef) - flow.startTime;
		bool alive = false;
		for (PixelFlowDot &dot : flow.dots) {
			if (dot.mode == 0) {
				continue;
			}
			if (time < dot.delay) {
				alive = true;
				continue;
			}
			const int64 ticks = (time - dot.delay) / 20;
			const int64 dx = int64(dot.velocity.x) * ticks;
			const int64 dz = int64(dot.velocity.z) * ticks;
			const double dy = double(dot.velocity.y) * ticks - std::trunc(double(dot.weight) * ticks * ticks / 20);
			const BoundingBox &bounds = flow.bounds;
			if (dx < bounds.mins.x || dx > bounds.maxs.x || dy < bounds.mins.y || dy > bounds.maxs.y || dz < bounds.mins.z || dz > bounds.maxs.z) {
				dot.mode = 0;
			} else {
				dot.pos = flow.origin + IVec3(dx, dy, dz);
				dot.mode = 1;
				alive = true;
			}
		}
		if (alive) {
			++i;
		} else {
			_pixelFlows.remove_at(i);
		}
	}
}

void Extra::drawPixelFlow(uint16 index, Common::Rect &damage) {
	const bool outside = _engine->_scene->isOutsideScene();
	Graphics::ManagedSurface &target = _engine->_frontVideoBuffer;
	RendererInterface *renderer = _engine->_renderer->rasterizer();
	Common::Array<ComputedVertex> points;
	for (const PixelFlowDot &dot : _pixelFlows[index].dots) {
		if (dot.mode != 1) {
			continue;
		}
		const IVec3 pos = _engine->_renderer->projectScenePoint(dot.pos);
		if (pos.x < 0 || pos.x >= target.w - 1 || pos.y < 0 || pos.y >= target.h - 1 ||
		    (outside && (!pos.z || pos.z > _engine->_grid->exterior().depthAt(pos.x, pos.y, target.w)))) {
			continue;
		}
		const Common::Rect rect(pos.x, pos.y, pos.x + 2, pos.y + 2);
		if (renderer->inScene()) {
			ComputedVertex point;
			point.intensity = dot.color;
			for (point.y = rect.top; point.y < rect.bottom; ++point.y)
				for (point.x = rect.left; point.x < rect.right; ++point.x)
					points.push_back(point);
		} else {
			target.fillRect(rect, dot.color);
		}
		if (damage.isEmpty()) {
			damage = rect;
		} else {
			damage.extend(rect);
		}
	}
	if (!points.empty())
		renderer->drawPoints(points, damage);
}

void Extra::initFly(ExtraListStruct *extra, int32 xAngle, int32 yAngle, int32 x, int32 extraAngle) {
	extra->type |= ExtraType::FLY;

	extra->lastPos = extra->pos;

	IVec2 destPos = _engine->_renderer->rotate(x, 0, xAngle);

	extra->destPos.y = -destPos.y;

	destPos = _engine->_renderer->rotate(0, destPos.x, yAngle);

	extra->destPos.x = destPos.x;
	extra->destPos.z = destPos.y;

	extra->angle = extraAngle;
	extra->spawnTime = _engine->timerRef;
}

int32 Extra::initSpecial(int32 x, int32 y, int32 z, ExtraSpecialType type) {
	const int16 flag = EXTRA_SPECIAL_MASK + (int16)type;

	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; i++) {
		ExtraListStruct *extra = &_extraList[i];
		if (extra->sprite != -1) {
			continue;
		}
		extra->sprite = flag;
		extra->info1 = 0;

		if (type == ExtraSpecialType::kHitStars) {
			extra->type = ExtraType::TIME_OUT | ExtraType::END_COL;

			extra->pos.x = x;
			extra->pos.y = y;
			extra->pos.z = z;

			initFly(extra, _engine->getRandomNumber(LBAAngles::ANGLE_90) + LBAAngles::ANGLE_45, _engine->getRandomNumber(LBAAngles::ANGLE_360), 50, 20);

			extra->strengthOfHit = 0;
			extra->payload.lifeTime = 100;
		} else if (type == ExtraSpecialType::kExplodeCloud) {
			extra->type = ExtraType::TIME_OUT;

			extra->pos.x = x;
			extra->pos.y = y;
			extra->pos.z = z;

			extra->strengthOfHit = 0;
			extra->spawnTime = _engine->timerRef;
			extra->payload.lifeTime = 5;
		}
		return i;
	}
	return -1;
}

int Extra::getBonusSprite(BonusParameter bonusParameter) const {
	int numBonus = 0;
	int8 bonusSprites[5];
	if (bonusParameter.kashes) {
		const int32 money = _engine->_scene->_planet >= 2 ? SPRITEHQR_LBA2_ZLITOS : SPRITEHQR_LBA2_KASHES;
		bonusSprites[numBonus++] = _engine->isLBA2() ? money : SPRITEHQR_KASHES;
	}
	if (bonusParameter.lifepoints) {
		bonusSprites[numBonus++] = SPRITEHQR_LIFEPOINTS;
	}
	if (bonusParameter.magicpoints) {
		bonusSprites[numBonus++] = SPRITEHQR_MAGICPOINTS;
	}
	if (bonusParameter.key) {
		bonusSprites[numBonus++] = SPRITEHQR_KEY;
	}
	if (bonusParameter.cloverleaf) {
		bonusSprites[numBonus++] = SPRITEHQR_CLOVERLEAF;
	}

	if (numBonus == 0) {
		return -1;
	}

	const int bonusIndex = _engine->getRandomNumber(numBonus);
	assert(bonusIndex >= 0);
	assert(bonusIndex < numBonus);
	int8 bonusSprite = bonusSprites[bonusIndex];
	// if bonus is magic and no magic level yet, then give life points
	if (!_engine->_gameState->_magicLevelIdx && bonusSprite == SPRITEHQR_MAGICPOINTS) {
		bonusSprite = SPRITEHQR_LIFEPOINTS;
	}

	return bonusSprite;
}

int32 Extra::addExtraBonus(int32 x, int32 y, int32 z, int32 xAngle, int32 yAngle, int32 type, int32 bonusAmount) {
	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; i++) {
		ExtraListStruct *extra = &_extraList[i];
		if (extra->sprite != -1) {
			continue;
		}
		extra->sprite = type;
		extra->type = ExtraType::STOP_COL | ExtraType::TAKABLE | ExtraType::WAIT_SOME_TIME;
		extra->scale = -1;

		if (type != SPRITEHQR_KEY) {
			extra->type |= ExtraType::TIME_OUT | ExtraType::FLASH;
		}

		extra->pos.x = x;
		extra->pos.y = y;
		extra->pos.z = z;

		initFly(extra, xAngle, yAngle, 40, ToAngle(15));

		extra->strengthOfHit = 0;
		extra->payload.lifeTime = _engine->toSeconds(20);
		extra->info1 = _engine->isLBA2() && bonusAmount == 0 ? 1 : bonusAmount;
		return i;
	}

	return -1;
}

int32 Extra::throwExtra(int32 actorIdx, int32 x, int32 y, int32 z, int32 spriteIdx, int32 xAngle, int32 yAngle, int32 xRotPoint, int32 extraAngle, int32 strengthOfHit) {
	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; i++) {
		ExtraListStruct *extra = &_extraList[i];
		if (extra->sprite != -1) {
			continue;
		}
		extra->sprite = spriteIdx;
		extra->scale = -1;
		extra->type = ExtraType::END_OBJ | ExtraType::END_COL | ExtraType::IMPACT | ExtraType::WAIT_NO_COL;
		extra->pos.x = x;
		extra->pos.y = y;
		extra->pos.z = z;

		initFly(extra, xAngle, yAngle, xRotPoint, extraAngle);

		extra->strengthOfHit = strengthOfHit;
		extra->spawnTime = _engine->timerRef;
		extra->payload.actorIdx = actorIdx;
		extra->info1 = 0;

		return i;
	}

	return -1;
}

int32 Extra::throwExtraModel(int32 owner, const IVec3 &position, int16 model, int32 alpha, int32 beta, int32 speed, int16 rotation, uint8 weight, uint8 strength) {
	const BodyData *body = _engine->_resources->getObjectModel(model);
	if (!body || !body->getNumVertices()) {
		return -1;
	}
	const int32 index = throwExtra(owner, position.x, position.y, position.z, kExtraModelSprite, alpha, beta, speed, weight, strength);
	if (index != -1) {
		ExtraListStruct &extra = _extraList[index];
		extra.body = model;
		extra.scale = 0;
		extra.modelBeta = ClampAngle(beta);
		extra.rotationPeriod = rotation > 0 ? rotation / 20 : rotation;
		extra.type &= ~ExtraType::WAIT_NO_COL;
	}
	return index;
}

int32 Extra::lba2MagicStrength() const {
	static const int32 strength[] = {10, 10, 20, 30, 40};
	return strength[CLIP<int32>(_engine->_gameState->_magicLevelIdx, 0, ARRAYSIZE(strength) - 1)];
}

void Extra::throwLightning(int32 owner) {
	const IVec3 &origin = _engine->_scene->getActor(owner)->posObj();
	int32 index = 0;
	for (ExtraListStruct &extra : _extraList) {
		if (extra.sprite != -1) {
			continue;
		}
		const int32 offset = index % 8 * 40;
		const int32 angle = offset * 8 + (index >= 8 ? LBAAngles::ANGLE_180 : 0);
		const IVec2 radius = _engine->_renderer->rotate(0, 600 - offset / 2, angle);
		extra.sprite = kLightningSprite;
		extra.info1 = index;
		extra.type = ExtraType::LIGHTNING_ORBIT | ExtraType::TRANSLUCENT;
		extra.pos = origin + IVec3(radius.x, 1000 + offset, radius.y);
		extra.payload.actorIdx = owner;
		extra.scale = 106 - 7 * (index % 8);
		extra.spawnTime = _engine->timerRef - offset;
		if (++index == 16) {
			return;
		}
	}
}

void Extra::updateLightning(ExtraListStruct &extra) {
	const int32 owner = extra.payload.actorIdx;
	const IVec3 &origin = _engine->_scene->getActor(owner)->posObj();
	const int32 elapsed = _engine->timerRef - extra.spawnTime;
	if (extra.type & ExtraType::LIGHTNING_ORBIT) {
		if (elapsed > 1000) {
			extra.spawnTime = _engine->timerRef - 320 + (extra.info1 % 8) * 40;
			extra.type = ExtraType::LIGHTNING_GATHER | ExtraType::TRANSLUCENT;
		} else {
			const int32 angle = elapsed * 8 + (extra.info1 >= 8 ? LBAAngles::ANGLE_180 : 0);
			const IVec2 radius = _engine->_renderer->rotate(0, 600 - elapsed / 2, angle);
			extra.pos = origin + IVec3(radius.x, 1000 + elapsed, radius.y);
		}
		return;
	}
	if (extra.type & ExtraType::LIGHTNING_GATHER) {
		if (elapsed > 500) {
			extra.spawnTime = _engine->timerRef;
			extra.type = ExtraType::LIGHTNING_RISE | ExtraType::TRANSLUCENT;
			if (extra.info1 == 0) {
				_engine->_sound->_parmSampleDecalage = 500;
				_engine->_sound->mixSample3D(102, 0x1000, 1, extra.pos, owner);
			}
		} else {
			extra.pos = origin + IVec3(_engine->getRandomNumber(300) - 150, 2000, _engine->getRandomNumber(300) - 150);
		}
		return;
	}
	if (elapsed <= 500) {
		extra.pos = origin + IVec3(0, 2000 + elapsed * 15 + (extra.info1 % 8) * 100, 0);
		return;
	}
	extra.sprite = -1;
	if (extra.info1 != 0) {
		return;
	}
	const IVec3 strike = extra.pos;
	for (ExtraListStruct &other : _extraList) {
		if (other.type & kLightningStages) {
			other.sprite = -1;
			other.type = 0;
		}
	}
	_engine->_sound->_parmSampleDecalage = 500;
	_engine->_sound->mixSample3D(100, 0x1000, 1, IVec3(strike.x, origin.y + 1000, strike.z), owner);
	const int32 overlay = _engine->_redraw->addOverlay(OverlayType::koFlash, 0, 0, 0, 0, OverlayPosType::koNormal, 1);
	if (overlay != -1) {
		_engine->_redraw->overlayList[overlay].timerEnd = _engine->timerRef + 500;
	}
	const int32 strength = lba2MagicStrength();
	for (int32 i = 0; i < _engine->_scene->_nbObjets; ++i) {
		ActorStruct &target = *_engine->_scene->getActor(i);
		if (i == owner || !target._workFlags.bWasDrawn || target._body == -1 || target._armor >= 51 || target._flags.bIsInvisible) {
			continue;
		}
		int32 damage = strength;
		if (target._armor <= strength) {
			damage = 255;
			if (target._lifePoint > 255 - target._armor) {
				target.addLife(-(255 - target._armor));
			}
		}
		const int32 index = addExtraAiming(owner, target.posObj().x, strike.y, target.posObj().z, kLightningSprite, i, 15000, damage);
		if (index != -1) {
			_extraList[index].type |= ExtraType::TRANSLUCENT;
		}
	}
}

void Extra::toggleProtection() {
	ActorStruct &hero = *_engine->_scene->_sceneHero;
	const bool active = _nextProtectionDrain != 0;
	if (active) {
		_nextProtectionDrain = 0;
		hero._flags.bNoElectricShock = 0;
		_engine->_sound->stopSample(90);
		_engine->_sound->stopSample(91);
		for (ExtraListStruct &extra : _extraList) {
			if (extra.type & ExtraType::PROTECTION) {
				extra.sprite = -1;
				extra.type = 0;
			}
		}
		return;
	}
	int32 i = 0;
	for (ExtraListStruct &extra : _extraList) {
		if (extra.sprite != -1) {
			continue;
		}
		extra.sprite = 30;
		extra.info1 = i;
		extra.spawnTime = _engine->timerRef + 40 * (i % 8);
		extra.pos = hero.posObj();
		extra.payload.actorIdx = OWN_ACTOR_SCENE_INDEX;
		extra.scale = 70 + 7 * (i % 8);
		extra.type = ExtraType::PROTECTION | ExtraType::TRANSLUCENT;
		if (++i == 16) {
			break;
		}
	}
	if (i) {
		hero._flags.bNoElectricShock = 1;
		_nextProtectionDrain = _engine->timerRef + 500;
	}
}

void Extra::updateProtection(ExtraListStruct &extra) {
	ActorStruct &hero = *_engine->_scene->_sceneHero;
	if (extra.info1 == 0) {
		if (_engine->timerRef >= _nextProtectionDrain) {
			const int32 cost = (_engine->timerRef - _nextProtectionDrain) / 500 + 1;
			_engine->_gameState->_magicPoint = MAX<int32>(0, _engine->_gameState->_magicPoint - cost);
			_nextProtectionDrain += cost * 500;
		}
		if (_engine->_gameState->_magicPoint <= 0) {
			toggleProtection();
			return;
		}
		hero._flags.bNoElectricShock = 1;
		if (!_engine->_sound->isSamplePlaying(90)) {
			_engine->_sound->_parmSampleVolume = 50;
			_engine->_sound->mixSample3D(90, 0x1000, 0, hero.posObj(), OWN_ACTOR_SCENE_INDEX);
		}
		if (_engine->_gameState->_magicPoint <= 15) {
			if (!_engine->_sound->isSamplePlaying(91)) {
				_engine->_sound->_parmSampleVolume = 50;
				_engine->_sound->mixSample3D(91, 0x1000, 0, hero.posObj(), OWN_ACTOR_SCENE_INDEX);
			}
		} else {
			_engine->_sound->stopSample(91);
		}
	}
	const int32 elapsed = _engine->timerRef - extra.spawnTime;
	const bool lower = extra.info1 >= 8;
	const int32 y = (lower ? 400 : 900) + (LBAAngles::sinTab[ClampAngle(elapsed * 13)] >> 6);
	const IVec2 offset = _engine->_renderer->rotate(0, 500, elapsed * (lower ? -5 : 5));
	extra.pos = hero.posObj() + IVec3(offset.x, y, offset.y);
}

int32 Extra::initExtraAnimSprite(int32 owner, const IVec3 &position, int16 first, int16 last, int32 duration, int32 scale, bool translucent, uint8 strength) {
	if (first < 0 || last < first || last >= NUM_SPRITES || duration <= 0) {
		return -1;
	}
	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; ++i) {
		ExtraListStruct &extra = _extraList[i];
		if (extra.sprite != -1) {
			continue;
		}
		extra.sprite = extra.body = first;
		extra.info1 = last + 1;
		extra.pos = position;
		extra.spawnTime = _engine->timerRef;
		extra.scale = scale;
		extra.scaleDuration = duration;
		extra.type = ExtraType::ANIMATED_SPRITE;
		if (translucent) {
			extra.type |= ExtraType::TRANSLUCENT;
		}
		if (strength) {
			extra.type |= ExtraType::END_OBJ | ExtraType::END_COL | ExtraType::WAIT_NO_COL | ExtraType::IMPACT;
		}
		extra.strengthOfHit = strength;
		extra.payload.actorIdx = owner;
		return i;
	}
	return -1;
}

int32 Extra::addExtraAiming(int32 actorIdx, int32 x, int32 y, int32 z, int32 spriteIdx, int32 targetActorIdx, int32 finalAngle, int32 strengthOfHit) {
	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; i++) {
		ExtraListStruct *extra = &_extraList[i];
		if (extra->sprite != -1) {
			continue;
		}
		extra->sprite = spriteIdx;
		extra->scale = -1;
		extra->type = ExtraType::SEARCH_OBJ;
		extra->info1 = 0;
		extra->pos.x = x;
		extra->pos.y = y;
		extra->pos.z = z;
		extra->payload.actorIdx = actorIdx;
		extra->spawnTime = targetActorIdx;
		extra->destPos.z = finalAngle;
		extra->strengthOfHit = strengthOfHit;
		_engine->_movements->initRealValue(LBAAngles::ANGLE_0, finalAngle, LBAAngles::ANGLE_17, &extra->trackActorMove);
		const ActorStruct *actor = _engine->_scene->getActor(targetActorIdx);
		extra->angle = _engine->_movements->getAngle(extra->pos, actor->posObj());

		return i;
	}

	return -1;
}

int32 Extra::searchBonusKey() const {
	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; i++) {
		const ExtraListStruct *extra = &_extraList[i];
		if (extra->sprite == SPRITEHQR_KEY) {
			return i;
		}
	}

	return -1;
}

int32 Extra::extraSearchKey(int32 actorIdx, int32 x, int32 y, int32 z, int32 spriteIdx, int32 extraIdx) {
	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; i++) {
		ExtraListStruct *extra = &_extraList[i];
		if (extra->sprite != -1) {
			continue;
		}
		extra->sprite = spriteIdx;
		extra->type = ExtraType::MAGIC_BALL_KEY;
		extra->scale = -1;
		extra->info1 = 0;
		extra->pos.x = x;
		extra->pos.y = y;
		extra->pos.z = z;
		extra->payload.extraIdx = extraIdx;
		extra->destPos.z = 4000;
		extra->strengthOfHit = 0;
		_engine->_movements->initRealValue(LBAAngles::ANGLE_0, 4000, LBAAngles::ANGLE_17, &extra->trackActorMove);
		extra->angle = _engine->_movements->getAngle(extra->pos, _extraList[extraIdx].pos);

		return i;
	}

	return -1;
}

void Extra::addExtraThrowMagicball(int32 x, int32 y, int32 z, int32 xAngle, int32 yAngle, int32 xRotPoint, int32 extraAngle) {
	int32 ballSprite = -1;
	int32 ballStrength = 0;

	switch (_engine->_gameState->_magicLevelIdx) {
	case 0:
	case 1:
		ballSprite = SPRITEHQR_MAGICBALL_YELLOW;
		ballStrength = 4;
		break;
	case 2:
		ballSprite = SPRITEHQR_MAGICBALL_GREEN;
		ballStrength = 6;
		break;
	case 3:
		ballSprite = SPRITEHQR_MAGICBALL_RED;
		ballStrength = 8;
		break;
	case 4:
		ballSprite = SPRITEHQR_MAGICBALL_FIRE;
		ballStrength = 10;
		break;
	}

	_engine->_gameState->_magicBallType = ((_engine->_gameState->_magicPoint - 1) / 20) + 1;
	if (_engine->_gameState->_magicPoint == 0) {
		_engine->_gameState->_magicBallType = 0;
	}

	const int32 extraIdx = searchBonusKey();
	if (extraIdx != -1) { // there is a key to aim
		_engine->_gameState->_magicBallType = 5;
	}

	switch (_engine->_gameState->_magicBallType) {
	case 0:
		_engine->_gameState->_magicBall = throwExtra(OWN_ACTOR_SCENE_INDEX, x, y, z, ballSprite, xAngle, yAngle, xRotPoint, extraAngle, ballStrength);
		break;
	case 1:
		_engine->_gameState->_magicBallCount = 4;
		_engine->_gameState->_magicBall = throwExtra(OWN_ACTOR_SCENE_INDEX, x, y, z, ballSprite, xAngle, yAngle, xRotPoint, extraAngle, ballStrength);
		break;
	case 2:
	case 3:
	case 4:
		_engine->_gameState->_magicBallType = 1;
		_engine->_gameState->_magicBallCount = 4;
		_engine->_gameState->_magicBall = throwExtra(OWN_ACTOR_SCENE_INDEX, x, y, z, ballSprite, xAngle, yAngle, xRotPoint, extraAngle, ballStrength);
		break;
	case 5:
		assert(extraIdx != -1);
		_engine->_gameState->_magicBall = extraSearchKey(OWN_ACTOR_SCENE_INDEX, x, y, z, ballSprite, extraIdx);
		break;
	}

	if (_engine->_gameState->_magicPoint > 0) {
		_engine->_gameState->_magicPoint--;
	}
}

void Extra::aff2DShape(const ExtraShape &shapeTable, int32 x, int32 y, int32 color, int32 angle, int32 zoom, Common::Rect &renderRect) {
	int shapeDataIndex = 0;
	int16 shapeX = shapeTable.data[shapeDataIndex].x * zoom / 16;
	int16 shapeZ = shapeTable.data[shapeDataIndex].z * zoom / 16;

	++shapeDataIndex;

	_engine->clearScreenMinMax(renderRect);

	IVec2 destPos = _engine->_renderer->rotate(shapeX, shapeZ, angle);

	const int32 computedX = destPos.x + x;
	const int32 computedY = destPos.y + y;

	_engine->adjustScreenMax(renderRect, computedX, computedY);

	int32 currentX = computedX;
	int32 currentY = computedY;

	for (int32 numEntries = 1; numEntries < shapeTable.n; ++numEntries) {
		shapeX = shapeTable.data[shapeDataIndex].x * zoom / 16;
		shapeZ = shapeTable.data[shapeDataIndex].z * zoom / 16;
		++shapeDataIndex;

		const int32 oldComputedX = currentX;
		const int32 oldComputedY = currentY;

		destPos = _engine->_renderer->rotate(shapeX, shapeZ, angle);

		currentX = destPos.x + x;
		currentY = destPos.y + y;

		_engine->adjustScreenMax(renderRect, currentX, currentY);
		_engine->_interface->drawLine(oldComputedX, oldComputedY, currentX, currentY, color);
	}
	_engine->_interface->drawLine(currentX, currentY, computedX, computedY, color);
}

bool Extra::affPof(int32 extraIdx, Common::Rect &renderRect) {
	ExtraListStruct *extra = &_extraList[extraIdx];
	const uint8 *pofBlob = _engine->_resources->_pofPtr;
	const uint32 pofSize = _engine->_resources->_pofSize;
	if (!pofBlob || pofSize < 4 || extra->body < 0) {
		return false;
	}

	const uint32 firstOff = READ_LE_UINT32(pofBlob);
	const uint32 numPof = firstOff / 4;
	if ((uint32)extra->body >= numPof) {
		return false;
	}
	const uint32 pofOff = READ_LE_UINT32(pofBlob + extra->body * 4);
	if (pofOff + 2 > pofSize) {
		return false;
	}

	int32 angle = 0;
	if (extra->rotationPeriod != 0) {
		angle = (((_engine->timerRef - extra->spawnTime) * LBAAngles::ANGLE_360) / extra->rotationPeriod) & LBAAngles::ANGLE_360;
		extra->impactAngle = (int16)angle;
	}

	int32 scale = extra->scale;
	if (scale != extra->scaleEnd) {
		scale = boundRuleThree(extra->scale, extra->scaleEnd, extra->scaleDuration, _engine->timerRef - extra->spawnTime);
		if (scale == extra->scaleEnd) {
			extra->sprite = -1;
			return false;
		}
	}
	if (scale <= 0) {
		return false;
	}

	// Classic: LongWorldRotatePoint then LongProjectPoint(Y+1000) / LongProjectPoint(Y).
	// TwinE projectScenePoint takes world coordinates.
	const IVec3 projTop = _engine->_renderer->projectScenePoint(IVec3(extra->pos.x, extra->pos.y + 1000, extra->pos.z));
	const IVec3 proj = _engine->_renderer->projectScenePoint(extra->pos);

	// classic PofDisplay3DExt: scale3d = ((Yp - y0) * 65536 + scale/2) / scale
	// where y0 is the projection of Y+1000 and Yp is the projection of Y
	const int32 scale3d = ((proj.y - projTop.y) * 65536 + scale / 2) / scale;
	const int64 xpc = (int64)proj.x * 65536 + 32768;
	const int64 ypc = (int64)proj.y * 65536 + 32768;

	const uint8 *ptr = pofBlob + pofOff;
	const uint8 coul = *ptr++;
	const uint8 nPoints = *ptr++;

	Common::Array<IVec2> pts;
	pts.resize(nPoints);
	renderRect = Common::Rect(proj.x, proj.y, proj.x, proj.y);

	for (uint8 p = 0; p < nPoints; ++p) {
		int32 px = (int16)READ_LE_INT16(ptr);
		int32 py = (int16)READ_LE_INT16(ptr + 2);
		ptr += 4;
		if (angle != 0) {
			const IVec2 r = _engine->_renderer->rotate(px, py, angle);
			px = r.x;
			py = r.y;
		}
		const int32 sx = (int32)((xpc + (int64)px * scale3d) / 65536);
		const int32 sy = (int32)((ypc + (int64)py * scale3d) / 65536);
		pts[p].x = (int16)sx;
		pts[p].y = (int16)sy;
		_engine->adjustScreenMax(renderRect, (int16)sx, (int16)sy);
	}

	const uint8 nLines = *ptr++;
	for (uint8 n = 0; n < nLines; ++n) {
		const uint8 a = *ptr++;
		const uint8 b = *ptr++;
		if (a >= nPoints || b >= nPoints) {
			continue;
		}
		_engine->_interface->drawLine(pts[a].x, pts[a].y, pts[b].x, pts[b].y, coul);
	}
	return true;
}

void Extra::affSpecial(int32 extraIdx, int32 x, int32 y, Common::Rect &renderRect) {
	ExtraListStruct *extra = &_extraList[extraIdx];
	ExtraSpecialType specialType = (ExtraSpecialType)(extra->sprite & (EXTRA_SPECIAL_MASK - 1));

	switch (specialType) {
	case ExtraSpecialType::kHitStars:
		// LBA2: special 0 with body >= 0 is a POF (kiss hearts, hit stars from InitExtraPof)
		if (_engine->isLBA2() && extra->body >= 0) {
			affPof(extraIdx, renderRect);
		} else {
			aff2DShape(hitStarsShape, x, y, COLOR_WHITE, (_engine->timerRef * 32) & LBAAngles::ANGLE_270, 4, renderRect);
		}
		break;
	case ExtraSpecialType::kExplodeCloud: {
		int32 zoom = 1 + _engine->timerRef - extra->spawnTime;

		if (zoom > 32) {
			zoom = 32;
		}

		aff2DShape(explodeCloudShape, x, y, COLOR_WHITE, LBAAngles::ANGLE_0, zoom, renderRect);
		break;
	}
	case ExtraSpecialType::kFountain:
		break;
	}
}

int32 Extra::initExtraPof(int32 x, int32 y, int32 z, int16 pofIndex, int32 alpha, int32 beta, int32 speed, int32 weight,
                          int32 scaleDeb, int32 scaleFin, int32 duree, int32 rotation, int32 timeout) {
	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; i++) {
		ExtraListStruct *extra = &_extraList[i];
		if (extra->sprite != -1) {
			continue;
		}
		extra->sprite = (int16)EXTRA_SPECIAL_MASK; // AffSpecial case 0 = POF (-32768)
		extra->body = pofIndex;
		extra->rotationPeriod = (int16)rotation;
		extra->scale = scaleDeb;
		extra->info1 = (int16)scaleDeb;
		extra->scaleEnd = scaleFin;
		extra->scaleDuration = duree;
		extra->type = ExtraType::END_COL;
		extra->pos.x = x;
		extra->pos.y = y;
		extra->pos.z = z;
		initFly(extra, alpha, beta, speed, (int16)weight);
		extra->strengthOfHit = 0;
		extra->spawnTime = _engine->timerRef;
		if (timeout > 0) {
			extra->type |= ExtraType::TIME_OUT;
			extra->payload.lifeTime = (int16)timeout;
		}
		return i;
	}
	return -1;
}

bool Extra::createExtraParticleFlow(ExtraFlowType type, int32 owner, const IVec3 &position, int32 beta, int32 flowIndex,
		int16 body, int16 frameEndOrRotation, int32 scale, int32 endScaleOrTranslucency, int32 duration, uint8 strength) {
	const uint8 *flowPtr = _engine->_resources->_flowPtr;
	const uint32 flowSize = _engine->_resources->_flowSize;
	if (!flowPtr || flowSize < 36) {
		return false;
	}
	const uint32 numFlows = flowSize / 36;
	if ((uint32)flowIndex >= numFlows) {
		return false;
	}

	const uint8 *flow = flowPtr + flowIndex * 36;
	const int16 flowAlpha = (int16)READ_LE_INT16(flow + 0);
	const int16 flowBeta = (int16)READ_LE_INT16(flow + 2);
	const int16 ouvAlpha = (int16)READ_LE_INT16(flow + 4);
	const int16 ouvBeta = (int16)READ_LE_INT16(flow + 6);
	const int16 flowDelay = READ_LE_INT16(flow + 20);
	const int16 flowSpeed = (int16)READ_LE_INT16(flow + 22);
	const int16 flowWeight = (int16)READ_LE_INT16(flow + 24);
	int16 nbDot = (int16)READ_LE_INT16(flow + 26);
	if (nbDot > 10) { // MAX_FLOW_EXTRA_DOTS
		nbDot = 10;
	}

	int32 demiSpeed = flowSpeed >> 1;
	if (!demiSpeed) {
		demiSpeed = 1;
	}
	int32 demiWeight = flowWeight >> 1;
	if (!demiWeight) {
		demiWeight = 1;
	}
	const int32 demiOuvAlpha = ouvAlpha >> 1;
	const int32 demiOuvBeta = ouvBeta >> 1;
	beta += flowBeta;

	for (int32 n = 0; n < nbDot; ++n) {
		const int32 vitesse = _engine->getRandomNumber(demiSpeed) + flowSpeed;
		const int32 poids = _engine->getRandomNumber(demiWeight) + flowWeight;
		const int32 delay = flowDelay > 0 ? _engine->getRandomNumber(flowDelay) : 0;
		const int32 rndBeta = _engine->getRandomNumber(ouvBeta);
		const int32 rndAlpha = _engine->getRandomNumber(ouvAlpha);
		const int32 alpha = flowAlpha + rndAlpha - demiOuvAlpha;
		const int32 angle = beta + rndBeta - demiOuvBeta;
		int32 index = -1;
		switch (type) {
		case ExtraFlowType::Model:
			index = throwExtraModel(owner, position, body, alpha, angle, vitesse, -1, poids, strength);
			break;
		case ExtraFlowType::Sprite:
			if (body == frameEndOrRotation) {
				index = throwExtra(owner, position.x, position.y, position.z, body, alpha, angle, vitesse, (uint8)poids, strength);
				if (index != -1) {
					_extraList[index].scale = scale;
				}
			} else {
				index = initExtraAnimSprite(owner, position, body, frameEndOrRotation, duration, scale, endScaleOrTranslucency != 0, strength);
				if (index != -1) {
					initFly(&_extraList[index], alpha, angle, vitesse, (uint8)poids);
				}
			}
			break;
		case ExtraFlowType::Pof:
			const int32 rotation = frameEndOrRotation == -1 ? vitesse : frameEndOrRotation;
			index = initExtraPof(position.x, position.y, position.z, body, alpha, angle, vitesse, poids,
				scale, endScaleOrTranslucency, duration, rotation, 0);
			break;
		}
		if (index != -1) {
			ExtraListStruct &extra = _extraList[index];
			extra.payload.actorIdx = owner;
			extra.type |= ExtraType::HIT_OWNER | ExtraType::WAIT_CLEAR_OWNER;
			if (type == ExtraFlowType::Pof || _engine->_cfgfile.PolygonDetails < (type == ExtraFlowType::Model ? 1 : 2)) {
				extra.type |= ExtraType::NO_EXTRA_SHADOW;
			}
			if (delay) {
				extra.spawnTime += delay;
				extra.type |= ExtraType::DELAYED;
			}
		}
	}
	return true;
}

void Extra::throwConque(ActorStruct *actor, int32 x, int32 y, int32 z, int16 nb) {
	if (!_engine->isLBA2() || !actor) {
		return;
	}
	int16 nbBonus = (int16)_engine->_gameState->_tabInv[LBA2_FLAG_CONQUE].ptMagie;
	if (nbBonus <= 0) {
		_engine->_sound->mixSample3D(10 /* SAMPLE_CONQUE_VIDE */, 0x1000, 1, IVec3(x, y, z), OWN_ACTOR_SCENE_INDEX);
		return;
	}
	if (nbBonus > nb) {
		nbBonus = nb;
	}
	// classic: alpha = 100 * MUL_ANGLE
	const int32 n = addExtraBonus(x, y, z, 100, actor->_beta, SPRITEHQR_LIFEPOINTS, nbBonus);
	if (n != -1) {
		initFly(&_extraList[n], 100, actor->_beta, 50, 16);
		_engine->_gameState->_tabInv[LBA2_FLAG_CONQUE].ptMagie -= nbBonus;
		_engine->_sound->mixSample3D(3 /* SAMPLE_BONUS */, 0x1000, 1, IVec3(x, y, z), OWN_ACTOR_SCENE_INDEX);
	}
}

void Extra::bounceExtra(ExtraListStruct *extra, int32 x, int32 y, int32 z) {
	if (_engine->_grid->worldColBrick(x, extra->pos.y, z) != ShapeType::kNone) {
		extra->destPos.y = -extra->destPos.y;
	}
	if (_engine->_grid->worldColBrick(extra->pos.x, y, z) != ShapeType::kNone) {
		extra->destPos.x = -extra->destPos.x;
	}
	if (_engine->_grid->worldColBrick(x, y, extra->pos.z) != ShapeType::kNone) {
		extra->destPos.z = -extra->destPos.z;
	}

	extra->pos.x = x;
	extra->lastPos.x = x;
	extra->pos.y = y;
	extra->lastPos.y = y;
	extra->pos.z = z;
	extra->lastPos.z = z;

	extra->spawnTime = _engine->timerRef;
}

void Extra::gereExtras() {
	int32 currentExtraX = 0;
	int32 currentExtraY = 0;
	int32 currentExtraZ = 0;

	for (int32 i = 0; i < EXTRA_MAX_ENTRIES; i++) {
		ExtraListStruct *extra = &_extraList[i];
		if (extra->sprite == -1) {
			continue;
		}
		if (extra->type & ExtraType::DELAYED) {
			continue;
		}
		if (extra->type & ExtraType::WAIT_MODEL_POINT) {
			continue;
		}
		if (extra->type & kLightningStages) {
			updateLightning(*extra);
			continue;
		}
		if (extra->type & ExtraType::PROTECTION) {
			updateProtection(*extra);
			continue;
		}
		// process extra life time
		if (extra->type & ExtraType::TIME_OUT) {
			if (extra->payload.lifeTime + extra->spawnTime <= _engine->timerRef) {
				extra->sprite = -1;
				continue;
			}
		}
		// reset extra
		if (extra->type & ExtraType::ONE_FRAME) {
			extra->sprite = -1;
			continue;
		}
		const IVec3 oldPos = extra->pos;
		const bool dart = (extra->type & ExtraType::DART_PROJECTILE) != 0;
		const bool model = extra->sprite == kExtraModelSprite;
		const bool pofExtra = (extra->sprite & EXTRA_SPECIAL_MASK) != 0 &&
		                      (extra->sprite & (EXTRA_SPECIAL_MASK - 1)) == 0 && extra->body >= 0;
		const int32 elapsed = _engine->timerRef - extra->spawnTime;
		// classic GereExtras: time = (TimerRefHR - Timer) / 20 for FLY (LBA2 ms timer)
		const int32 deltaT = (_engine->isLBA2() || dart) ? elapsed / 20 : elapsed;

		if (extra->type & ExtraType::EXPLOSION) {
			extra->sprite = boundRuleThree(SPRITEHQR_EXPLOSION_FIRST_FRAME, 100, 30, deltaT);
			continue;
		}
		// process extra moving
		if (extra->type & ExtraType::FLY) {
			currentExtraX = extra->pos.x;
			currentExtraY = extra->pos.y;
			currentExtraZ = extra->pos.z;

			const int32 currentExtraSpeedX = extra->destPos.x * deltaT;
			extra->pos.x = currentExtraSpeedX + extra->lastPos.x;

			const int32 currentExtraSpeedY = extra->destPos.y * deltaT;
			extra->pos.y = currentExtraSpeedY + extra->lastPos.y - ABS(extra->angle * deltaT * deltaT / 16);

			extra->pos.z = extra->destPos.z * deltaT + extra->lastPos.z;

			if (dart || (model && extra->rotationPeriod < 0)) {
				const int32 horizontal = getDistance2D(0, 0, extra->destPos.x * 5, extra->destPos.z * 5);
				const int32 vertical = -extra->destPos.y * 5 + (extra->angle * 10 * deltaT + 25) / 16;
				const int32 alpha = ClampAngle(LBAAngles::ANGLE_90 - _engine->_movements->getAngle(0, 0, horizontal, vertical));
				if (dart) {
					extra->modelAlpha = alpha;
				} else {
					extra->scale = alpha;
				}
			} else if (model) {
				extra->scale = extra->rotationPeriod > 0 ? ClampAngle((int64)LBAAngles::ANGLE_360 * deltaT / extra->rotationPeriod) : 0;
			}
			// classic: clamp all flying extras to one brick step per update
			if (dart || _engine->isLBA2()) {
				extra->pos.x = CLIP(extra->pos.x, currentExtraX - SIZE_BRICK_XZ + 1, currentExtraX + SIZE_BRICK_XZ - 1);
				extra->pos.y = CLIP(extra->pos.y, currentExtraY - SIZE_BRICK_Y + 1, currentExtraY + SIZE_BRICK_Y - 1);
				extra->pos.z = CLIP(extra->pos.z, currentExtraZ - SIZE_BRICK_XZ + 1, currentExtraZ + SIZE_BRICK_XZ - 1);
			}

			// check if extra is out of scene
			if (extra->pos.y < 0 || extra->pos.x < 0 || extra->pos.x > SCENE_SIZE_MAX || extra->pos.z < 0 || extra->pos.z > SCENE_SIZE_MAX) {
				// if extra is Magic Ball
				if (i == _engine->_gameState->_magicBall) {
					int32 spriteIdx = SPRITEHQR_MAGICBALL_YELLOW_TRANS;

					if (extra->sprite == SPRITEHQR_MAGICBALL_GREEN) {
						spriteIdx = SPRITEHQR_MAGICBALL_GREEN_TRANS;
					}
					if (extra->sprite == SPRITEHQR_MAGICBALL_RED) {
						spriteIdx = SPRITEHQR_MAGICBALL_RED_TRANS;
					}

					_engine->_gameState->_magicBall = extraSearch(-1, extra->pos.x, extra->pos.y, extra->pos.z,
							spriteIdx, OWN_ACTOR_SCENE_INDEX, 10000, 0);
				}

				// if can take extra on ground
				if (extra->type & ExtraType::TAKABLE) {
					extra->type &= ~(ExtraType::FLY | ExtraType::STOP_COL);
					continue;
				}
				// classic: POF (AffSpecial case 0) survives X/Z OOB while Y >= 0
				if (!(pofExtra && extra->pos.y >= 0)) {
					extra->sprite = -1;
					continue;
				}
			}
		}

		if (extra->type & ExtraType::WAIT_SOME_TIME) {
			if (_engine->timerRef - extra->spawnTime > 40) {
				extra->type &= ~ExtraType::WAIT_SOME_TIME;
			}
			continue;
		}
		// process actor target hit
		if (extra->type & ExtraType::SEARCH_OBJ) {
			int32 actorIdxAttacked = extra->spawnTime;
			int32 actorIdx = extra->payload.actorIdx;

			const ActorStruct *actor = _engine->_scene->getActor(actorIdxAttacked);
			currentExtraX = actor->_posObj.x;
			currentExtraY = actor->_posObj.y + 1000;
			currentExtraZ = actor->_posObj.z;

			const int32 tmpAngle = _engine->_movements->getAngle(extra->pos, actor->posObj());
			const int32 angle = ClampAngle(tmpAngle - extra->angle);

			if (angle > LBAAngles::ANGLE_140 && angle < LBAAngles::ANGLE_210) {
				if (extra->strengthOfHit) {
					_engine->_actor->hitObj(actorIdx, actorIdxAttacked, extra->strengthOfHit, -1);
				}

				if (i == _engine->_gameState->_magicBall) {
					_engine->_gameState->_magicBall = -1;
				}

				extra->sprite = -1;
				continue;
			}

			const int32 angle2 = _engine->_movements->getAngle(extra->pos.y, 0, currentExtraY, _engine->_movements->_targetActorDistance);
			int32 pos = extra->trackActorMove.getRealValueFromTime(_engine->timerRef);
			if (!pos) {
				pos = 1;
			}

			IVec2 destPos = _engine->_renderer->rotate(pos, 0, angle2);
			extra->pos.y -= destPos.y;

			destPos = _engine->_renderer->rotate(0, destPos.x, tmpAngle);
			extra->pos.x += destPos.x;
			extra->pos.z += destPos.y;

			_engine->_movements->initRealValue(LBAAngles::ANGLE_0, extra->destPos.z, LBAAngles::ANGLE_17, &extra->trackActorMove);

			if (actorIdxAttacked == _engine->_collision->extraCheckObjCol(extra, actorIdx)) {
				if (i == _engine->_gameState->_magicBall) {
					_engine->_gameState->_magicBall = -1;
				}

				extra->sprite = -1;
				continue;
			}
		}
		// process magic ball extra aiming for key
		if (extra->type & ExtraType::MAGIC_BALL_KEY) {
			ExtraListStruct *extraKey = &_extraList[extra->payload.extraIdx];
			const int32 extraIdx = extra->payload.extraIdx;

			const int32 tmpAngle = _engine->_movements->getAngle(extra->pos, extraKey->pos);
			const int32 angle = ClampAngle(tmpAngle - extra->angle);

			if (angle > LBAAngles::ANGLE_140 && angle < LBAAngles::ANGLE_210) {
				_engine->_sound->mixSample3D(Samples::ItemFound, 0x1000, 1, _engine->_scene->_sceneHero->posObj(), OWN_ACTOR_SCENE_INDEX);

				if (extraKey->info1 > 1) {
					const IVec3 &projPos = _engine->_renderer->projectPoint(extraKey->pos - _engine->_grid->_worldCube);
					_engine->_redraw->addOverlay(OverlayType::koNumber, extraKey->info1, projPos.x, projPos.y, COLOR_BLACK, OverlayPosType::koNormal, 2);
				}

				_engine->_redraw->addOverlay(OverlayType::koSprite, SPRITEHQR_KEY, 10, 30, 0, OverlayPosType::koNormal, 2);

				_engine->_gameState->addKeys(extraKey->info1);
				extraKey->sprite = -1;

				extra->sprite = -1;
				_engine->_gameState->_magicBall = extraSearch(-1, extra->pos.x, extra->pos.y, extra->pos.z, SPRITEHQR_KEY, 0, 8000, 0);
				continue;
			}
			const int32 angle2 = _engine->_movements->getAngle(extra->pos.y, 0, extraKey->pos.y, _engine->_movements->_targetActorDistance);
			int32 pos = extra->trackActorMove.getRealValueFromTime(_engine->timerRef);

			if (!pos) {
				pos = 1;
			}

			IVec2 destPos = _engine->_renderer->rotate(pos, 0, angle2);
			extra->pos.y -= destPos.y;

			destPos = _engine->_renderer->rotate(0, destPos.x, tmpAngle);
			extra->pos.x += destPos.x;
			extra->pos.z += destPos.y;

			_engine->_movements->initRealValue(LBAAngles::ANGLE_0, extra->destPos.z, LBAAngles::ANGLE_17, &extra->trackActorMove);

			if (extraIdx == _engine->_collision->extraCheckExtraCol(extra, _engine->_gameState->_magicBall)) {
				_engine->_sound->mixSample3D(Samples::ItemFound, 0x1000, 1, _engine->_scene->_sceneHero->posObj(), OWN_ACTOR_SCENE_INDEX);

				if (extraKey->info1 > 1) {
					const IVec3 &projPos = _engine->_renderer->projectPoint(extraKey->pos - _engine->_grid->_worldCube);
					_engine->_redraw->addOverlay(OverlayType::koNumber, extraKey->info1, projPos.x, projPos.y, COLOR_BLACK, OverlayPosType::koNormal, 2);
				}

				_engine->_redraw->addOverlay(OverlayType::koSprite, SPRITEHQR_KEY, 10, 30, 0, OverlayPosType::koNormal, 2);

				_engine->_gameState->addKeys(extraKey->info1);
				extraKey->sprite = -1;

				extra->sprite = -1;
				_engine->_gameState->_magicBall = extraSearch(-1, extra->pos.x, extra->pos.y, extra->pos.z, SPRITEHQR_KEY, 0, 8000, 0);
				continue;
			}
			if (extraKey->sprite == -1) {
				int32 spriteIdx = SPRITEHQR_MAGICBALL_YELLOW_TRANS;

				if (extra->sprite == SPRITEHQR_MAGICBALL_GREEN) {
					spriteIdx = SPRITEHQR_MAGICBALL_GREEN_TRANS;
				}
				if (extra->sprite == SPRITEHQR_MAGICBALL_RED) {
					spriteIdx = SPRITEHQR_MAGICBALL_RED_TRANS;
				}

				extra->sprite = -1;
				_engine->_gameState->_magicBall = extraSearch(-1, extra->pos.x, extra->pos.y, extra->pos.z,
						spriteIdx, 0, 8000, 0);
				continue;
			}
		}
		// process extra collision with actors
		if (extra->type & ExtraType::END_OBJ) {
			const int hit = _engine->_collision->extraCheckObjCol(extra, extra->payload.actorIdx);
			if (hit != -1 && dart) {
				if (!_engine->_scene->getActor(hit)->_flags.bIsInvisible) {
					extra->destPos.x = extra->destPos.z = 0;
					extra->angle *= 2;
					extra->type &= ~ExtraType::END_OBJ;
					extra->spawnTime = _engine->timerRef;
					extra->lastPos = extra->pos;
				}
			} else if (hit != -1) {
				if (extra->type & ExtraType::SCRIPTED_IMPACT) {
					_engine->_collision->doImpact(extra->impact, oldPos.x, oldPos.y, oldPos.z, extra->payload.actorIdx);
				}
				// if extra is Magic Ball
				if (i == _engine->_gameState->_magicBall) {
					int32 spriteIdx = SPRITEHQR_MAGICBALL_YELLOW_TRANS;

					if (extra->sprite == SPRITEHQR_MAGICBALL_GREEN) {
						spriteIdx = SPRITEHQR_MAGICBALL_GREEN_TRANS;
					}
					if (extra->sprite == SPRITEHQR_MAGICBALL_RED) {
						spriteIdx = SPRITEHQR_MAGICBALL_RED_TRANS;
					}

					_engine->_gameState->_magicBall = extraSearch(-1, extra->pos.x, extra->pos.y, extra->pos.z,
							spriteIdx, 0, 10000, 0);
				}

				extra->sprite = -1;
				continue;
			}
		}
		// process extra collision with scene ground
		if (extra->type & ExtraType::END_COL) {
			currentExtraX = oldPos.x;
			currentExtraY = oldPos.y;
			currentExtraZ = oldPos.z;
			bool flagcol = false;

			int32 terrain = -1;
			bool collision;
			if ((dart || model) && _engine->_scene->isOutsideScene()) {
				const Exterior &exterior = _engine->_grid->exterior();
				const int gameCode = _engine->_scene->_sceneHero->_brickSound >> 4;
				terrain = exterior.altitude(extra->pos.x, extra->pos.z, gameCode);
				collision = (terrain >= 0 && extra->pos.y <= terrain) ||
					exterior.collidesWithDecor(_engine, extra->pos, extra->pos);
			} else {
				collision = _engine->_collision->fullWorldColBrick(currentExtraX, currentExtraY, currentExtraZ, extra->pos);
			}
			if (collision) {
				// if not touch the ground
				if (!(extra->type & ExtraType::WAIT_NO_COL)) {
					flagcol = true;
				}
			} else {
				// if touch the ground
				if (extra->type & ExtraType::WAIT_NO_COL) {
					extra->type &= ~ExtraType::WAIT_NO_COL; // set flag out of ground
				}
			}

			if (flagcol && dart) {
				if (terrain >= 0 && extra->pos.y <= terrain) {
					extra->pos.y = terrain;
				} else if (_engine->_grid->worldColBrick(currentExtraX, extra->pos.y - 1, currentExtraZ) == ShapeType::kSolid) {
					extra->pos.y = (extra->pos.y / SIZE_BRICK_Y + 1) * SIZE_BRICK_Y;
				}
				_engine->_dart->landDart(extra->pos, extra->modelAlpha, extra->modelBeta);
				extra->sprite = -1;
				continue;
			}
			if (flagcol) {
				// show explode cloud
				if (extra->type & ExtraType::IMPACT) {
					if (extra->type & ExtraType::SCRIPTED_IMPACT) {
					_engine->_collision->doImpact(extra->impact, oldPos.x, oldPos.y, oldPos.z, extra->payload.actorIdx);
					} else {
						initSpecial(currentExtraX, currentExtraY, currentExtraZ, ExtraSpecialType::kExplodeCloud);
					}
				}
				// if extra is magic ball
				if (i == _engine->_gameState->_magicBall) {
					const uint16 pitchBend = 0x1000 + _engine->getRandomNumber(300) - 150;
					_engine->_sound->mixSample3D(Samples::Hit, pitchBend, 1, extra->pos, -1);

					// can't bounce with not magic points
					if (_engine->_gameState->_magicBallType <= 0) {
						int32 spriteIdx = SPRITEHQR_MAGICBALL_YELLOW_TRANS;

						if (extra->sprite == SPRITEHQR_MAGICBALL_GREEN) {
							spriteIdx = SPRITEHQR_MAGICBALL_GREEN_TRANS;
						}
						if (extra->sprite == SPRITEHQR_MAGICBALL_RED) {
							spriteIdx = SPRITEHQR_MAGICBALL_RED_TRANS;
						}

						_engine->_gameState->_magicBall = extraSearch(-1, extra->pos.x, extra->pos.y, extra->pos.z, spriteIdx, 0, 10000, 0);

						extra->sprite = -1;
						continue;
					}

					// if has magic points
					if (_engine->_gameState->_magicBallType == 1) {
						if (!_engine->_gameState->_magicBallCount--) {
							int32 spriteIdx = SPRITEHQR_MAGICBALL_YELLOW_TRANS;

							if (extra->sprite == SPRITEHQR_MAGICBALL_GREEN) {
								spriteIdx = SPRITEHQR_MAGICBALL_GREEN_TRANS;
							}
							if (extra->sprite == SPRITEHQR_MAGICBALL_RED) {
								spriteIdx = SPRITEHQR_MAGICBALL_RED_TRANS;
							}

							_engine->_gameState->_magicBall = extraSearch(-1, extra->pos.x, extra->pos.y, extra->pos.z, spriteIdx, 0, 10000, 0);

							extra->sprite = -1;
							continue;
						}
						bounceExtra(extra, currentExtraX, currentExtraY, currentExtraZ);
					}
				} else {
					extra->sprite = -1;
					continue;
				}
			}
		}
		// extra stop moving while collision with bricks
		if (extra->type & ExtraType::STOP_COL) {
			bool process = false;

			if (_engine->_collision->fullWorldColBrick(currentExtraX, currentExtraY, currentExtraZ, extra->pos)) {
				// if not touch the ground
				if (!(extra->type & ExtraType::WAIT_NO_COL)) {
					process = true;
				}
			} else {
				// if touch the ground
				if (extra->type & ExtraType::WAIT_NO_COL) {
					extra->type &= ~ExtraType::WAIT_NO_COL; // set flag out of ground
				}
			}

			if (process) {
				const BoundingBox *bbox = _engine->_resources->getSpriteBounds(extra->sprite).bbox(extra->sprite);
				extra->pos.y = (_engine->_collision->_collision.y * SIZE_BRICK_Y) + SIZE_BRICK_Y - (bbox ? bbox->mins.y : 0);
				extra->type &= ~(ExtraType::STOP_COL | ExtraType::FLY);
				continue;
			}
		}
		// get extras on ground
		if ((extra->type & ExtraType::TAKABLE) && !(extra->type & ExtraType::FLY)) {
			// if hero touch extra
			if (_engine->_collision->extraCheckObjCol(extra, -1) == 0) {
				_engine->_sound->mixSample3D(Samples::ItemFound, 0x1000, 1, extra->pos, -1);

				if (extra->info1 > 1) {
					const IVec3 &projPos = _engine->_renderer->projectPoint(extra->pos - _engine->_grid->_worldCube);
					const int16 fontColor = COLOR_158;
					_engine->_redraw->addOverlay(OverlayType::koNumber, extra->info1, projPos.x, projPos.y, fontColor, OverlayPosType::koNormal, 2);
				}

				_engine->_redraw->addOverlay(OverlayType::koSprite, extra->sprite, 10, 30, 0, OverlayPosType::koNormal, 2);

				if (extra->sprite == (_engine->isLBA2() ? SPRITEHQR_LBA2_KASHES : SPRITEHQR_KASHES)) {
					_engine->_gameState->addKashes(extra->info1);
				} else if (_engine->isLBA2() && extra->sprite == SPRITEHQR_LBA2_ZLITOS) {
					GameState &gameState = *_engine->_gameState;
					gameState.setZlitos(gameState._zlitosPieces + extra->info1);
				} else if (extra->sprite == SPRITEHQR_LIFEPOINTS) {
					_engine->_scene->_sceneHero->addLife(extra->info1);
				} else if (extra->sprite == SPRITEHQR_MAGICPOINTS && _engine->_gameState->_magicLevelIdx) {
					_engine->_gameState->addMagicPoints(extra->info1 * 2);
				} else if (extra->sprite == SPRITEHQR_KEY) {
					_engine->_gameState->addKeys(extra->info1);
				} else if (extra->sprite == SPRITEHQR_CLOVERLEAF) {
					_engine->_gameState->addLeafs(extra->info1);
				}

				extra->sprite = -1;
			}
		}
	}
}

} // namespace TwinE
