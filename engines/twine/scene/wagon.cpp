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

#include "twine/scene/wagon.h"
#include "twine/parser/body.h"
#include "twine/renderer/renderer.h"
#include "twine/scene/gamestate.h"
#include "twine/scene/grid.h"
#include "twine/scene/scene.h"

namespace TwinE {

enum Rail {
	kSouthEast = 50, kNorthWest, kNorthEast, kSouthWest, kEastWest, kNorthSouth,
	kNorthNorthWest, kNorthNorthEast, kSouthSouthEast, kSouthSouthWest,
	kWestWestSouth, kWestWestNorth, kEastEastSouth, kEastEastNorth,
	kUpNorth, kUpWest, kUpSouth, kUpEast
};

struct Curve {
	int turn;
	int x;
	int z;
};

constexpr Curve kNorthToEast = {-1, 1024, 511};
constexpr Curve kEastToNorth = {1, 511, 1024};
constexpr Curve kNorthToWest = {-1, 1, 1024};
constexpr Curve kWestToNorth = {1, -513, 511};
constexpr Curve kSouthToEast = {1, 1024, 1};
constexpr Curve kEastToSouth = {-1, 511, -513};
constexpr Curve kSouthToWest = {-1, -513, 1};
constexpr Curve kWestToSouth = {1, 1, -513};

struct Junction {
	int straightHeading;
	int switchedHeading;
	Curve switchedCurve;
	Curve branchCurve;
};

// The order is the retail Twinsun block order, 56 through 63.
constexpr Junction kJunctions[] = {
	{0,    2048, kWestToNorth, kNorthToWest},
	{0,    2048, kNorthToEast, kEastToNorth},
	{2048,    0, kSouthToEast, kEastToSouth},
	{2048,    0, kSouthToWest, kWestToSouth},
	{1024, 3072, kEastToNorth, kNorthToEast},
	{1024, 3072, kEastToSouth, kSouthToEast},
	{3072, 1024, kNorthToWest, kWestToNorth},
	{3072, 1024, kWestToSouth, kSouthToWest}
};
static_assert(ARRAYSIZE(kJunctions) == kEastEastNorth - kNorthNorthWest + 1, "Missing rail junction");

int Wagon::railAt(int x, int y, int z) const {
	const int block = _engine->_grid->getBlockIndex(x, y, z);
	if (_engine->_gameState->hasGameFlag(254)) { // FLAG_PLANETE_ESMER
		constexpr int zeelichBlocks[] = {20, 19, 17, 18, 16, 15, 68, 67, 51, 61, 22, 21, 63, 65, 59, 58, 60, 53};
		static_assert(ARRAYSIZE(zeelichBlocks) == kUpEast - kSouthEast + 1, "Missing Zeelich rail");
		for (uint i = 0; i < ARRAYSIZE(zeelichBlocks); ++i) {
			if (zeelichBlocks[i] == block) {
				return kSouthEast + i;
			}
		}
	}
	return block;
}

void Wagon::updateDirection(ActorStruct &actor) const {
	const int rail = railAt(actor._posObj.x, actor._posObj.y - 1, actor._posObj.z);
	const int blockX = actor._posObj.x / SIZE_BRICK_XZ * SIZE_BRICK_XZ;
	const int blockZ = actor._posObj.z / SIZE_BRICK_XZ * SIZE_BRICK_XZ;
	auto straight = [&](bool northSouth) {
		actor._cropLeft = 0;
		actor._cropRight = 0;
		if (northSouth) {
			actor._posObj.x = blockX + DEMI_BRICK_XZ + 1;
		} else {
			actor._posObj.z = blockZ + DEMI_BRICK_XZ + 1;
		}
	};
	auto curve = [&](const Curve &path) {
		actor._cropLeft = path.turn;
		actor._cropRight = blockX + path.x;
		actor._cropBottom = blockZ + path.z;
	};

	if (rail >= kNorthNorthWest && rail <= kEastEastNorth) {
		const Junction &junction = kJunctions[rail - kNorthNorthWest];
		// Sprite stores the chosen route until the wagon leaves the switch.
		if (!actor._sprite) {
			const bool switched = actor._railZone >= 0 &&
				_engine->_scene->_sceneZones[actor._railZone].infoData.generic.info1;
			if (actor._beta == junction.straightHeading) {
				actor._sprite = 1;
			} else if (actor._beta == junction.switchedHeading) {
				actor._sprite = switched ? 2 : 3;
			} else {
				actor._sprite = 4;
			}
		}
		if (actor._sprite == 1 || actor._sprite == 3) {
			straight(rail <= kSouthSouthWest);
		} else if ((actor._sprite == 2 || actor._sprite == 4) && actor._cropTop != 1) {
			curve(actor._sprite == 2 ? junction.switchedCurve : junction.branchCurve);
		}
	} else if (rail >= kSouthEast && rail <= kSouthWest) {
		if (actor._cropTop != 1) {
			actor._beta = actor._beta / 1024 * 1024;
			switch (rail) {
			case kSouthEast: curve(actor._beta < 2048 ? kSouthToEast : kEastToSouth); break;
			case kNorthWest: curve(actor._beta <= 1024 ? kNorthToWest : kWestToNorth); break;
			case kNorthEast: curve(actor._beta <= 2048 ? kNorthToEast : kEastToNorth); break;
			case kSouthWest: curve(actor._beta >= 1024 && actor._beta <= 2048 ? kWestToSouth : kSouthToWest); break;
			}
			actor._sprite = 0;
		}
	} else if (rail == kNorthSouth || rail == kEastWest || (rail >= kUpNorth && rail <= kUpEast)) {
		actor._sprite = 0;
		straight(rail == kNorthSouth || rail == kUpNorth || rail == kUpSouth);
	}
	actor.SizeSHit = rail;
}

int Wagon::axleHeight(const ActorStruct &actor, bool front) const {
	const IVec2 offset = _engine->_renderer->rotate(0, front ? 400 : -400, actor._beta);
	const int x = actor._posObj.x + offset.x;
	const int z = actor._posObj.z + offset.y;
	const int y = actor._posObj.y;
	int rail = railAt(x, front ? y - 1 : y, z);
	const bool lower = rail == 0;
	if (lower) {
		rail = railAt(x, y - SIZE_BRICK_Y - 1, z);
	}
	const int below = actor.SizeSHit;
	const bool axleOnSlope = rail >= kUpNorth && rail <= kUpEast;
	const bool wagonOnSlope = below >= kUpNorth && below <= kUpEast;
	const int previous = front ? actor._wagon.frontAxle : actor._wagon.rearAxle;
	const int uphillAngles[] = {2048, 3072, 0, 1024};
	const int residual = y & (SIZE_BRICK_Y - 1);
	if (!axleOnSlope && (front || !wagonOnSlope)) {
		return front && previous < 0 ? -residual : 0;
	}
	if (!front && wagonOnSlope && below != rail) {
		return actor._beta == uphillAngles[below - kUpNorth] ? -residual : 30;
	}
	if (!front && !wagonOnSlope && previous >= 0) {
		return previous;
	}
	if ((front && (actor._beta == uphillAngles[rail - kUpNorth] || (rail == kUpWest && below == kNorthWest))) ||
		(!front && wagonOnSlope && actor._beta == ClampAngle(uphillAngles[rail - kUpNorth] + 2048))) {
		return 30;
	}
	const int along = ((rail == kUpNorth || rail == kUpSouth) ? z : x) & (SIZE_BRICK_XZ - 1);
	const int slopeY = (rail == kUpNorth || rail == kUpWest) ? SIZE_BRICK_Y - along / 2 : along / 2;
	const bool atLowerBrick = lower || (!front && !wagonOnSlope) || (front && below != rail);
	const int axleY = residual + (atLowerBrick ? SIZE_BRICK_Y : 0) - 50;
	return -ABS(slopeY - axleY);
}

void Wagon::updateAxles(ActorStruct &actor) const {
	actor._wagon.frontAxle = axleHeight(actor, true);
	actor._wagon.rearAxle = axleHeight(actor, false);
}

void Wagon::applyBodyPose(const ActorStruct &actor, BodyData &body) const {
	if (body.getNumBones() < 4) {
		return;
	}
	body.getBoneState(0)->type = BoneType::TYPE_TRANSLATE;
	body.getBoneState(0)->y = actor._wagon.frontAxle;
	body.getBoneState(1)->type = BoneType::TYPE_TRANSLATE;
	body.getBoneState(1)->y = actor._wagon.rearAxle;
	if (actor._srot) {
		const int angle = int32((uint32)_engine->timerRef * (actor._srot / 300)) & 4095;
		body.getBoneState(2)->x = angle;
		body.getBoneState(3)->x = angle;
	}
}

void Wagon::move(ActorStruct &actor, IVec3 &position) const {
	updateAxles(actor);
	if (!actor._srot) {
		return;
	}

	ActorStruct::WagonMovement &m = actor._wagon;
	const int turn = actor._cropLeft;
	const int now = _engine->timerRef;
	if ((turn == 0 && actor._cropTop != 0) || (turn != 0 && actor._cropTop != 1)) {
		m.lastTime = now;
		m.remainder = 500;
		m.angle = actor._beta;
		m.end = ClampAngle(actor._beta + turn * 1024);
		m.speed = turn ? turn * ((51200 * actor._srot) / 60319) : actor._srot;
		actor._cropTop = turn ? 1 : 0;
	}
	const int64 travelled = (int64)(now - m.lastTime) * m.speed + m.remainder;
	m.lastTime = now;
	m.remainder = travelled % 1000;
	const int delta = travelled / 1000;
	if (!turn) {
		const IVec2 step = _engine->_renderer->rotate(0, delta, actor._beta);
		position.x = actor._posObj.x + step.x;
		position.z = actor._posObj.z + step.y;
		return;
	}

	const int remaining = ClampAngle((m.end - m.angle) * turn);
	if (ABS(delta) >= remaining) {
		m.angle = m.end;
		m.speed = 0;
		actor._cropTop = -1;
	} else {
		m.angle = ClampAngle(m.angle + delta);
	}
	const IVec2 step = _engine->_renderer->rotate(768 * turn, 0, m.angle);
	position.x = actor._cropRight - step.x;
	position.z = actor._cropBottom - step.y;
	actor._beta = m.angle;
}

} // namespace TwinE
