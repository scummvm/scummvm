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

#ifndef TWINE_SCENE_EXTRA_H
#define TWINE_SCENE_EXTRA_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/rect.h"
#include "twine/scene/actor.h"

namespace TwinE {

#define EXTRA_MAX_ENTRIES 50

#define EXTRA_SPECIAL_MASK 0x8000
constexpr int16 kExtraModelSprite = (int16)(EXTRA_SPECIAL_MASK | 3);

struct ShapeData {
	int16 x;
	int16 z;
};

struct ExtraShape {
	int n;
	const ShapeData *data;
};

enum ExtraType {
	TIME_OUT = 1 << 0,        // 0x0001
	FLY = 1 << 1,             // 0x0002
	END_OBJ = 1 << 2,         // 0x0004
	END_COL = 1 << 3,         // 0x0008
	STOP_COL = 1 << 4,        // 0x0010
	TAKABLE = 1 << 5,         // 0x0020
	FLASH = 1 << 6,           // 0x0040
	SEARCH_OBJ = 1 << 7,      // 0x0080
	IMPACT = 1 << 8,          // 0x0100
	MAGIC_BALL_KEY = 1 << 9,  // 0x0200
	TIME_IN = 1 << 10,        // 0x0400
	ONE_FRAME = 1 << 11,      // 0x0800
	EXPLOSION = 1 << 12,      // 0x1000 EXTRA_EXPLO
	WAIT_NO_COL = 1 << 13,    // 0x2000 EXTRA_WAIT_NO_COL
	WAIT_SOME_TIME = 1 << 14, // 0x4000
	COMPUTE_TRAJ = 1 << 15,   // 0x8000 used in dotemu enhanced to render the magic ball trajectories
	DART_PROJECTILE = 1 << 16,
	DELAYED = 1 << 18,          // EXTRA_WAIT (LBA2)
	SCRIPTED_IMPACT = 1 << 20,  // EXTRA_NEW_IMPACT (LBA2)
	ANIMATED_SPRITE = 1 << 21,  // EXTRA_ANIM_SPRITE (LBA2)
	REFLECTABLE = 1 << 22,      // EXTRA_RENVOYABLE (LBA2)
	TRANSLUCENT = 1 << 23,      // EXTRA_TRANSPARENT (LBA2)
	HIT_OWNER = 1 << 24,        // EXTRA_HIT_ANY (LBA2)
	WAIT_CLEAR_OWNER = 1 << 25, // EXTRA_WAIT_NO_COL_OWNER (LBA2)
	PROTECTION = 1 << 26,
	LIGHTNING_ORBIT = 1 << 27,
	LIGHTNING_GATHER = 1 << 28,
	LIGHTNING_RISE = 1 << 29,
	WAIT_MODEL_POINT = 1 << 30,
	NO_EXTRA_SHADOW = 1U << 31 // EXTRA_NO_SHADOW (LBA2)
};

struct ExtraListStruct {
	int16 sprite = 0; /**< a value of -1 indicates that this instance is free to use */
	IVec3 pos;
	IVec3 lastPos;
	IVec3 destPos;

	RealValue trackActorMove;

	uint32 type = 0; /**< ExtraType bitmask */
	int16 angle = 0; // weight
	int32 spawnTime = 0; // memo timer 50hz
	union payload { // field_ 1C
		int16 lifeTime;
		int16 actorIdx;
		int16 extraIdx;
		int16 unknown;
	} payload{0};
	int16 strengthOfHit = 0; // apply damage if != 0
	int16 info1 = 0;         // various - number for zone giver
	int16 modelAlpha = 0;
	int16 modelBeta = 0;

	/** LBA2 POF extras (AffSpecial case 0): Body / Scale / Beta / Divers / duree */
	int16 body = -1;
	int32 scale = -1;
	int32 scaleEnd = 0;
	int32 scaleDuration = 0;
	int16 rotationPeriod = 0;
	int16 impactAngle = 0;
	int16 impact = 0; // DoImpact index when SCRIPTED_IMPACT is set
	int16 reflectedStrength = 0;
};

enum class ExtraFlowType { Model, Sprite, Pof };

class TwinEEngine;

namespace PixelFlowLimits {
constexpr int kFlows = 10;
constexpr int kDots = 100;
}

struct PixelFlowDot {
	IVec3 pos;
	IVec3 velocity;
	int32 delay = 0;
	int32 weight = 0;
	int32 color = 0;
	int32 mode = 2;
};

struct PixelFlow {
	int32 flags = 0;
	int32 owner = 0;
	int32 point = 0;
	IVec3 origin;
	BoundingBox bounds;
	int32 startTime = 0;
	Common::Array<PixelFlowDot> dots;
};

class Extra {
private:
	TwinEEngine *_engine;

	void initFly(ExtraListStruct *extra, int32 xAngle, int32 yAngle, int32 x, int32 extraAngle);
	void bounceExtra(ExtraListStruct *extra, int32 x, int32 y, int32 z);
	void updateLightning(ExtraListStruct &extra);
	void updateProtection(ExtraListStruct &extra);
	int32 _nextProtectionDrain = 0;
	int32 searchBonusKey() const;
	int32 extraSearchKey(int32 actorIdx, int32 x, int32 y, int32 z, int32 spriteIdx, int32 extraIdx);
	void aff2DShape(const ExtraShape &shapeTable, int32 x, int32 y, int32 color, int32 angle, int32 zoom, Common::Rect &renderRect);

public:
	Extra(TwinEEngine *engine);
	ExtraListStruct _extraList[EXTRA_MAX_ENTRIES];
	Common::Array<PixelFlow> _pixelFlows;

	void createPixelFlow(const IVec3 &position, int32 beta, uint8 index);
	void updatePixelFlows();
	void drawPixelFlow(uint16 index, Common::Rect &damage);
	int32 extraSearch(int32 actorIdx, int32 x, int32 y, int32 z, int32 spriteIdx, int32 targetActor, int32 maxSpeed, int32 strengthOfHit);

	/**
	 * Add extra explosion
	 * @param x Explosion X coordinate
	 * @param y Explosion Y coordinate
	 * @param z Explosion Z coordinate
	 */
	int32 addExtraExplode(int32 x, int32 y, int32 z);

	inline int32 extraExplo(const IVec3 &pos) {
		return addExtraExplode(pos.x, pos.y, pos.z);
	}

	/** Reset all used extras */
	void clearExtra();

	int32 initSpecial(int32 x, int32 y, int32 z, ExtraSpecialType type);
	int32 addExtraBonus(int32 x, int32 y, int32 z, int32 xAngle, int32 yAngle, int32 type, int32 bonusAmount);

	inline int32 addExtraBonus(const IVec3 &pos, int32 xAngle, int32 yAngle, int32 type, int32 bonusAmount) {
		return addExtraBonus(pos.x, pos.y, pos.z, xAngle, yAngle, type, bonusAmount);
	}

	int32 throwExtra(int32 actorIdx, int32 x, int32 y, int32 z, int32 spriteIdx, int32 xAngle, int32 yAngle, int32 xRotPoint, int32 extraAngle, int32 strengthOfHit);
	int32 throwExtraModel(int32 owner, const IVec3 &position, int16 model, int32 alpha, int32 beta, int32 speed, int16 rotation, uint8 weight, uint8 strength);
	int32 initExtraAnimSprite(int32 owner, const IVec3 &position, int16 first, int16 last, int32 duration, int32 scale, bool translucent, uint8 strength);
	int32 addExtraAiming(int32 actorIdx, int32 x, int32 y, int32 z, int32 spriteIdx, int32 targetActorIdx, int32 finalAngle, int32 strengthOfHit);
	void addExtraThrowMagicball(int32 x, int32 y, int32 z, int32 xAngle, int32 yAngle, int32 xRotPoint, int32 extraAngle);
	int32 lba2MagicStrength() const;
	void throwLightning(int32 owner);
	void toggleProtection();
	bool protectionActive() const { return _nextProtectionDrain != 0; }

	/** LBA2 InitExtraPof - flying wireframe shape (kiss hearts = pof 4) */
	int32 initExtraPof(int32 x, int32 y, int32 z, int16 pofIndex, int32 alpha, int32 beta, int32 speed, int32 weight,
	                   int32 scaleDeb, int32 scaleFin, int32 duree, int32 rotation, int32 timeout);

	/** LBA2 CreateExtraParticleFlow - for FLOW_EXTRA_POF */
	bool createExtraParticleFlow(ExtraFlowType type, int32 owner, const IVec3 &position, int32 beta, int32 flowIndex,
	                             int16 body, int16 frameEndOrRotation, int32 scale, int32 endScaleOrTranslucency,
	                             int32 duration, uint8 strength);

	/** LBA2 ThrowConque - spawn life-heart bonuses from the conch */
	void throwConque(ActorStruct *actor, int32 x, int32 y, int32 z, int16 nb);

	void affSpecial(int32 extraIdx, int32 x, int32 y, Common::Rect &renderRect);
	bool affPof(int32 extraIdx, Common::Rect &renderRect);

	int getBonusSprite(BonusParameter bonusParameter) const;

	/** Process extras */
	void gereExtras();
};

} // namespace TwinE

#endif
