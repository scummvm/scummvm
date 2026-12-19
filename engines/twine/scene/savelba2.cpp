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

#include "twine/scene/savelba2.h"
#include "common/endian.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/serializer.h"
#include "common/textconsole.h"
#include "twine/audio/sound.h"
#include "twine/holomap_v2.h"
#include "twine/menu/interface.h"
#include "twine/menu/menuoptions.h"
#include "twine/renderer/screens.h"
#include "twine/renderer/redraw.h"
#include "twine/scene/animations.h"
#include "twine/scene/buggy.h"
#include "twine/scene/dart.h"
#include "twine/scene/extra.h"
#include "twine/scene/gamestate.h"
#include "twine/scene/grid.h"
#include "twine/scene/movements.h"
#include "twine/scene/scene.h"
#include "twine/resources/hqr.h"
#include "twine/resources/lzss.h"
#include "twine/resources/resources.h"
#include "twine/twine.h"

namespace TwinE {

namespace {

// SAVEGAME.CPP, SaveGame and SaveContexte. The retail engine writes the
// 32-bit layout even for records containing pointers.
constexpr byte kSaveVersion = 36;
constexpr byte kSaveCompressed = 0x80;
constexpr uint32 kMaxSavePayload = 640 * 480;
constexpr uint32 kMaxPlayerName = 100;
constexpr uint32 kMaxValidPosition = 50000;
constexpr uint32 kMaxPatches = 500;

void syncPosition(Common::Serializer &s, IVec3 &p) {
	s.syncAsSint32LE(p.x);
	s.syncAsSint32LE(p.y);
	s.syncAsSint32LE(p.z);
}

struct SavedInventoryItem {
	int32 magicPoints = 0;
	int32 flags = 0;
	int16 model = 0;
};

struct SavedGlobals {
	int16 gameFlags[NUM_GAME_FLAGS]{};
	byte cubeFlags[NUM_SCENES_FLAGS]{};
	byte behaviour = 0;
	int16 kashes = 0;
	int16 zlitos = 0;
	byte magicLevel = 0;
	byte magicPoints = 0;
	byte littleKeys = 0;
	int16 cloverBoxes = 0;
	IVec3 sceneStart;
	IVec3 startCube;
	byte weapon = 0;
	int32 timer = 0;
	byte followedActor = 0;
	byte savedBehaviour = 0;
	int8 savedBody = 0;
	byte holomapFlags[HOLO_MAX_ARROW]{};
	SavedInventoryItem inventory[MAX_INVENTORY_LBA2];
	uint32 checksum = 0;

	void sync(Common::Serializer &s) {
		for (int16 &flag : gameFlags) {
			s.syncAsSint16LE(flag);
		}
		s.syncBytes(cubeFlags, sizeof(cubeFlags));
		s.syncAsByte(behaviour);
		s.syncAsSint16LE(kashes);
		s.syncAsSint16LE(zlitos);
		s.syncAsByte(magicLevel);
		s.syncAsByte(magicPoints);
		s.syncAsByte(littleKeys);
		s.syncAsSint16LE(cloverBoxes);
		syncPosition(s, sceneStart);
		syncPosition(s, startCube);
		s.syncAsByte(weapon);
		s.syncAsSint32LE(timer);
		s.syncAsByte(followedActor);
		s.syncAsByte(savedBehaviour);
		s.syncAsSByte(savedBody);
		s.syncBytes(holomapFlags, sizeof(holomapFlags));
		for (SavedInventoryItem &item : inventory) {
			s.syncAsSint32LE(item.magicPoints);
			s.syncAsSint32LE(item.flags);
			s.syncAsSint16LE(item.model);
		}
		s.syncAsUint32LE(checksum);
	}
};

struct SavedActor {
	int8 body = -1;
	byte collision = 0;
	int16 animation = -1;
	int16 nextAnimation = 0;
	IVec3 oldPosition;
	int32 info[4]{};
	int32 coordinates[3]{};
	int16 sizeHit = 0;
	int8 hitBy = -1;
	byte hitForce = 0;
	int16 life = 0;
	uint16 optionFlags = 0;
	int16 sprite = -1;
	int16 offsetLabel = -1;
	int32 entity = -1;
	byte armour = 0;
	int16 bounds[6]{};
	int32 oldBeta = 0;
	int32 boundAngle[5]{}; // BOUND_MOVE
	int16 offsetTrack = -1;
	int16 speed = 0;
	int16 offsetLife = -1;
	int16 dialogueAnimation = 0;
	int16 carriedBy = -1;
	byte move = 0;
	int8 objCollision = -1;
	int16 zone = -1;
	int16 label = -1;
	int16 savedLabel = -1;
	int16 savedLife = -1;
	uint32 flags = 0;
	uint32 workFlags = 0;
	int16 doorWidth = 0;
	byte animationMode = 0;
	byte brickSound = 0;
	byte switchFunction = 0;
	byte switchType = 0;
	int16 switchValue = 0;
	int32 sample = 0;
	byte sampleVolume = 0;

	// T_OBJ_3D_WIRE32 (SAVEGAME_WIRE.H)
	IVec3 position;
	int32 alpha = 0;
	int32 beta = 0;
	int32 gamma = 0;
	int32 bodyNum = -1;
	int32 nextBodyNum = -1;
	int32 animNum = -1;
	uint32 texture = 0;
	uint32 nextTexture = 0;
	uint32 lastOffsetIsPointer = 0;
	int32 lastFrame = 0;
	uint32 lastOffset = 0;
	uint32 lastTimer = 0;
	uint32 lastGroups = 0;
	int32 nextFrame = 0;
	uint32 nextOffset = 0;
	uint32 nextTimer = 0;
	uint32 nextGroups = 0;
	int32 loopFrame = 0;
	uint32 loopOffset = 0;
	uint32 frames = 0;
	IVec3 lastStep;
	IVec3 lastRotationStep;
	uint32 interpolator = 0;
	uint32 time = 0;
	uint32 status = 0;
	uint32 master = 0;
	uint32 groups = 0;

	void sync(Common::Serializer &s) {
		s.syncAsSByte(body);
		s.syncAsByte(collision);
		s.syncAsSint16LE(animation);
		s.syncAsSint16LE(nextAnimation);
		syncPosition(s, oldPosition);
		for (int32 &value : info) {
			s.syncAsSint32LE(value);
		}
		for (int32 &value : coordinates) {
			s.syncAsSint32LE(value);
		}
		s.syncAsSint16LE(sizeHit);
		s.syncAsSByte(hitBy);
		s.syncAsByte(hitForce);
		s.syncAsSint16LE(life);
		s.syncAsUint16LE(optionFlags);
		s.syncAsSint16LE(sprite);
		s.syncAsSint16LE(offsetLabel);
		s.syncAsSint32LE(entity);
		s.syncAsByte(armour);
		for (int16 &value : bounds) {
			s.syncAsSint16LE(value);
		}
		s.syncAsSint32LE(oldBeta);
		for (int32 &value : boundAngle) {
			s.syncAsSint32LE(value);
		}
		s.syncAsSint16LE(offsetTrack);
		s.syncAsSint16LE(speed);
		s.syncAsSint16LE(offsetLife);
		s.syncAsSint16LE(dialogueAnimation);
		s.syncAsSint16LE(carriedBy);
		s.syncAsByte(move);
		s.syncAsSByte(objCollision);
		s.syncAsSint16LE(zone);
		s.syncAsSint16LE(label);
		s.syncAsSint16LE(savedLabel);
		s.syncAsSint16LE(savedLife);
		s.syncAsUint32LE(flags);
		s.syncAsUint32LE(workFlags);
		s.syncAsSint16LE(doorWidth);
		s.syncAsByte(animationMode);
		s.syncAsByte(brickSound);
		s.syncAsByte(switchFunction);
		s.syncAsByte(switchType);
		s.syncAsSint16LE(switchValue);
		s.syncAsSint32LE(sample);
		s.syncAsByte(sampleVolume);
		syncPosition(s, position);
		s.syncAsSint32LE(alpha);
		s.syncAsSint32LE(beta);
		s.syncAsSint32LE(gamma);
		s.syncAsSint32LE(bodyNum);
		s.syncAsSint32LE(nextBodyNum);
		s.syncAsSint32LE(animNum);
		s.syncAsUint32LE(texture);
		s.syncAsUint32LE(nextTexture);
		s.syncAsUint32LE(lastOffsetIsPointer);
		s.syncAsSint32LE(lastFrame);
		s.syncAsUint32LE(lastOffset);
		s.syncAsUint32LE(lastTimer);
		s.syncAsUint32LE(lastGroups);
		s.syncAsSint32LE(nextFrame);
		s.syncAsUint32LE(nextOffset);
		s.syncAsUint32LE(nextTimer);
		s.syncAsUint32LE(nextGroups);
		s.syncAsSint32LE(loopFrame);
		s.syncAsUint32LE(loopOffset);
		s.syncAsUint32LE(frames);
		syncPosition(s, lastStep);
		syncPosition(s, lastRotationStep);
		s.syncAsUint32LE(interpolator);
		s.syncAsUint32LE(time);
		s.syncAsUint32LE(status);
		s.syncAsUint32LE(master);
		s.syncAsUint32LE(groups);
	}
};

void syncDart(Common::Serializer &s, Dart::T_DART &dart) {
	s.syncAsSint32LE(dart.PosX);
	s.syncAsSint32LE(dart.PosY);
	s.syncAsSint32LE(dart.PosZ);
	s.syncAsSint32LE(dart.Alpha);
	s.syncAsSint32LE(dart.Beta);
	s.syncAsSint32LE(dart.NumCube);
	s.syncAsUint32LE(dart.Flags);
}

void syncBuggy(Common::Serializer &s, Buggy::S_BUGGY &b) {
	s.syncAsSint32LE(b.X);
	s.syncAsSint32LE(b.Y);
	s.syncAsSint32LE(b.Z);
	s.syncAsSint32LE(b.Cube);
	s.syncAsSint32LE(b.Beta);
	s.syncAsSint32LE(b.Alpha);
	s.syncAsSint32LE(b.Gamma);
	for (Buggy::S_ONE_WHEEL &wheel : b.Wheel) {
		s.syncAsSint32LE(wheel.Angle);
		s.syncAsSint32LE(wheel.X);
		s.syncAsSint32LE(wheel.Y);
		s.syncAsSint32LE(wheel.Z);
	}
	s.syncAsSint32LE(b.BetaWheel);
	s.syncAsSint32LE(b.SpeedInc);
	s.syncAsSint32LE(b.SpeedRot);
	s.syncAsSint32LE(b.Speed);
	s.syncAsSint32LE(b.LastTimer);
}

struct SavedScene {
	// LastMyFire through PtrZoneClimb (SAVEGAME.CPP).
	int32 lastFire = 0;
	int32 lastJoy = 0;
	int32 lastInput = 0;
	int32 lastJoyFlag = 0;
	byte bubble = 0;
	byte action = 0;
	int32 inventoryAction = -1;
	int32 magicBall = -1;
	byte magicBallType = 0;
	byte magicBallCount = 0;
	uint32 magicBallFlags = 0;
	byte climbing = 0;
	int32 startYFalling = 0;
	byte cameraZone = 0;
	int32 selectedInventory = 0;
	int32 extraConque = -1;
	byte penguinActive = 0;
	uint32 zoneClimb = 0;
	Dart::T_DART darts[MAX_DARTS];
	Common::Array<SavedActor> actors;
	uint32 patchCount = 0;
	Common::Array<byte> patches;
	Common::Array<byte> extras;
	Common::Array<int32> zones;
	Common::Array<byte> overlays;
	Common::Array<PixelFlow> flows;
	int32 camera[8]{};
	byte cinemaMode = 0;
	int32 cinema[6]{}; // TimerCinema through ClipWindowYMax
	byte animateTexture = 0;
	int32 sampleDecalage = 0;
	int32 sampleFrequency = 0;
	int32 sampleVolume = 0;
	byte buggyNumber = 0;
	Buggy::S_BUGGY buggies[MAX_BUGGYS];
	int8 slate[5]{-1, -1, -1, -1, -1};
	byte currentSlate = 0;
	byte slateCount = 0;
	int32 cameraView = 0;

	bool sync(Common::Serializer &s, Common::SeekableReadStream *input) {
		s.syncAsSint32LE(lastFire);
		s.syncAsSint32LE(lastJoy);
		s.syncAsSint32LE(lastInput);
		s.syncAsSint32LE(lastJoyFlag);
		s.syncAsByte(bubble);
		s.syncAsByte(action);
		s.syncAsSint32LE(inventoryAction);
		s.syncAsSint32LE(magicBall);
		s.syncAsByte(magicBallType);
		s.syncAsByte(magicBallCount);
		s.syncAsUint32LE(magicBallFlags);
		s.syncAsByte(climbing);
		s.syncAsSint32LE(startYFalling);
		s.syncAsByte(cameraZone);
		s.syncAsSint32LE(selectedInventory);
		s.syncAsSint32LE(extraConque);
		s.syncAsByte(penguinActive);
		s.syncAsUint32LE(zoneClimb);
		for (Dart::T_DART &dart : darts) {
			syncDart(s, dart);
		}

		uint32 actorCount = actors.size();
		s.syncAsUint32LE(actorCount);
		constexpr uint32 kActorSize = 140 + 136; // scalar prefix and T_OBJ_3D_WIRE32
		if (actorCount == 0 || actorCount > NUM_MAX_ACTORS ||
			(input && input->size() - input->pos() < actorCount * kActorSize)) {
			return false;
		}
		actors.resize(actorCount);
		for (SavedActor &actor : actors) {
			const uint before = s.bytesSynced();
			actor.sync(s);
			assert(s.bytesSynced() - before == kActorSize);
			if (actor.animationMode > 4 || actor.move > (int)ControlMode::kBuggyManual) {
				return false;
			}
		}
		s.syncAsUint32LE(patchCount);
		uint32 patchSize = patches.size();
		s.syncAsUint32LE(patchSize);
		if (patchCount > kMaxPatches || patchSize > kMaxSavePayload ||
			(input && input->size() - input->pos() < patchSize)) {
			return false;
		}
		patches.resize(patchSize);
		if (patchSize) {
			s.syncBytes(patches.data(), patchSize);
		}

		constexpr uint32 kExtraSize = 68; // T_EXTRA_WIRE32
		byte extraCount = extras.size() / kExtraSize;
		s.syncAsByte(extraCount);
		if (extraCount > EXTRA_MAX_ENTRIES) {
			return false;
		}
		extras.resize(extraCount * kExtraSize);
		if (extraCount) {
			s.syncBytes(extras.data(), extras.size());
		}
		uint32 zoneCount = zones.size() / 4;
		s.syncAsUint32LE(zoneCount);
		if (zoneCount > NUM_MAX_ZONES) {
			return false;
		}
		zones.resize(zoneCount * 4);
		for (int32 &value : zones) {
			s.syncAsSint32LE(value);
		}

		constexpr uint32 kOverlaySize = 16; // T_INCRUST_DISP
		byte overlayCount = overlays.size() / kOverlaySize;
		s.syncAsByte(overlayCount);
		if (overlayCount > OVERLAY_MAX_ENTRIES) {
			return false;
		}
		overlays.resize(overlayCount * kOverlaySize);
		if (overlayCount) {
			s.syncBytes(overlays.data(), overlays.size());
		}

		byte flowCount = flows.size();
		s.syncAsByte(flowCount);
		if (flowCount > PixelFlowLimits::kFlows) {
			return false;
		}
		flows.resize(flowCount);
		for (PixelFlow &flow : flows) {
			s.syncAsSint32LE(flow.flags);
			s.syncAsSint32LE(flow.owner);
			s.syncAsSint32LE(flow.point);
			int32 slotDotCount = flow.dots.size();
			s.syncAsSint32LE(slotDotCount);
			syncPosition(s, flow.origin);
			syncPosition(s, flow.bounds.mins);
			syncPosition(s, flow.bounds.maxs);
			s.syncAsSint32LE(flow.startTime);
			s.skip(4); // Native pointer to the flow's dots.
			byte dotCount = flow.dots.size();
			s.syncAsByte(dotCount);
			if (dotCount > PixelFlowLimits::kDots) {
				return false;
			}
			flow.dots.resize(dotCount);
			for (PixelFlowDot &dot : flow.dots) {
				syncPosition(s, dot.pos);
				syncPosition(s, dot.velocity);
				s.syncAsSint32LE(dot.delay);
				s.syncAsSint32LE(dot.weight);
				s.syncAsSint32LE(dot.color);
				s.syncAsSint32LE(dot.mode);
			}
		}

		for (int32 &value : camera) {
			s.syncAsSint32LE(value);
		}
		s.syncAsByte(cinemaMode);
		for (int32 &value : cinema) {
			s.syncAsSint32LE(value);
		}
		s.syncAsByte(animateTexture);
		s.syncAsSint32LE(sampleDecalage);
		s.syncAsSint32LE(sampleFrequency);
		s.syncAsSint32LE(sampleVolume);
		s.syncAsByte(buggyNumber);
		for (Buggy::S_BUGGY &buggy : buggies) {
			syncBuggy(s, buggy);
		}
		for (int8 &value : slate) {
			s.syncAsSByte(value);
		}
		s.syncAsByte(currentSlate);
		s.syncAsByte(slateCount);
		s.syncAsSint32LE(cameraView);
		return !s.err();
	}
};

uint32 packFlags(const StaticFlagsStruct &flags) {
	return (uint32(flags.bComputeCollisionWithObj) << 0) |
		(uint32(flags.bComputeCollisionWithBricks) << 1) |
		(uint32(flags.bCheckZone) << 2) |
		(uint32(flags.bSpriteClip) << 3) |
		(uint32(flags.bCanBePushed) << 4) |
		(uint32(flags.bComputeLowCollision) << 5) |
		(uint32(flags.bCanDrown) << 6) |
		(uint32(flags.bComputeCollisionWithFloor) << 7) |
		(uint32(flags.bUnk0100) << 8) |
		(uint32(flags.bIsInvisible) << 9) |
		(uint32(flags.bSprite3D) << 10) |
		(uint32(flags.bObjFallable) << 11) |
		(uint32(flags.bNoShadow) << 12) |
		(uint32(flags.bIsBackgrounded) << 13) |
		(uint32(flags.bIsCarrierActor) << 14) |
		(uint32(flags.bUseMiniZv) << 15) |
		(uint32(flags.bHasInvalidPosition) << 16) |
		(uint32(flags.bNoElectricShock) << 17) |
		(uint32(flags.bHasSpriteAnim3D) << 18) |
		(uint32(flags.bNoPreClipping) << 19) |
		(uint32(flags.bHasZBuffer) << 20) |
		(uint32(flags.bHasZBufferInWater) << 21);
}

uint32 packFlags(const DynamicFlagsStruct &flags) {
	return (uint32(flags.bWaitHitFrame) << 0) |
		(uint32(flags.bIsHitting) << 1) |
		(uint32(flags.bAnimEnded) << 2) |
		(uint32(flags.bAnimNewFrame) << 3) |
		(uint32(flags.bWasDrawn) << 4) |
		(uint32(flags.bIsDead) << 5) |
		(uint32(flags.bIsSpriteMoving) << 6) |
		(uint32(flags.bIsRotationByAnim) << 7) |
		(uint32(flags.bIsFalling) << 8) |
		(uint32(flags.bIsDoingSuperHit) << 9) |
		(uint32(flags.bIsBlinking) << 10) |
		(uint32(flags.bWasWalkingBeforeFalling) << 11) |
		(uint32(flags.bANIM_MASTER_GRAVITY) << 12) |
		(uint32(flags.bSKATING) << 13) |
		(uint32(flags.bOK_RENVOIE) << 14) |
		(uint32(flags.bLEFT_JUMP) << 15) |
		(uint32(flags.bRIGHT_JUMP) << 16) |
		(uint32(flags.bWAIT_SUPER_HIT) << 17) |
		(uint32(flags.bTRACK_MASTER_ROT) << 18) |
		(uint32(flags.bFLY_JETPACK) << 19) |
		(uint32(flags.bDONT_PICK_CODE_JEU) << 20) |
		(uint32(flags.bMANUAL_INTER_FRAME) << 21) |
		(uint32(flags.bWAIT_COORD) << 22) |
		(uint32(flags.bCHECK_FALLING) << 23);
}

uint32 packFlags(const BonusParameter &flags) {
	return (uint32(flags.givenNothing) << 0) |
		(uint32(flags.unk2) << 1) |
		(uint32(flags.unk3) << 2) |
		(uint32(flags.unk4) << 3) |
		(uint32(flags.kashes) << 4) |
		(uint32(flags.lifepoints) << 5) |
		(uint32(flags.magicpoints) << 6) |
		(uint32(flags.key) << 7) |
		(uint32(flags.cloverleaf) << 8);
}

void unpackFlags(DynamicFlagsStruct &flags, uint32 value) {
	flags.bWaitHitFrame = (value >> 0) & 1;
	flags.bIsHitting = (value >> 1) & 1;
	flags.bAnimEnded = (value >> 2) & 1;
	flags.bAnimNewFrame = (value >> 3) & 1;
	flags.bWasDrawn = (value >> 4) & 1;
	flags.bIsDead = (value >> 5) & 1;
	flags.bIsSpriteMoving = (value >> 6) & 1;
	flags.bIsRotationByAnim = (value >> 7) & 1;
	flags.bIsFalling = (value >> 8) & 1;
	flags.bIsDoingSuperHit = (value >> 9) & 1;
	flags.bIsBlinking = (value >> 10) & 1;
	flags.bWasWalkingBeforeFalling = (value >> 11) & 1;
	flags.bANIM_MASTER_GRAVITY = (value >> 12) & 1;
	flags.bSKATING = (value >> 13) & 1;
	flags.bOK_RENVOIE = (value >> 14) & 1;
	flags.bLEFT_JUMP = (value >> 15) & 1;
	flags.bRIGHT_JUMP = (value >> 16) & 1;
	flags.bWAIT_SUPER_HIT = (value >> 17) & 1;
	flags.bTRACK_MASTER_ROT = (value >> 18) & 1;
	flags.bFLY_JETPACK = (value >> 19) & 1;
	flags.bDONT_PICK_CODE_JEU = (value >> 20) & 1;
	flags.bMANUAL_INTER_FRAME = (value >> 21) & 1;
	flags.bWAIT_COORD = (value >> 22) & 1;
	flags.bCHECK_FALLING = (value >> 23) & 1;
}

void unpackFlags(BonusParameter &flags, uint32 value) {
	flags.givenNothing = (value >> 0) & 1;
	flags.unk2 = (value >> 1) & 1;
	flags.unk3 = (value >> 2) & 1;
	flags.unk4 = (value >> 3) & 1;
	flags.kashes = (value >> 4) & 1;
	flags.lifepoints = (value >> 5) & 1;
	flags.magicpoints = (value >> 6) & 1;
	flags.key = (value >> 7) & 1;
	flags.cloverleaf = (value >> 8) & 1;
}

bool readContext(Common::SeekableReadStream &stream, SavedGlobals &globals, SavedScene &scene) {
	const int64 start = stream.pos();
	Common::Serializer serializer(&stream, nullptr);
	globals.sync(serializer);
	assert(serializer.bytesSynced() == 1343);
	if (globals.sceneStart.x != -1 && !scene.sync(serializer, &stream)) {
		return false;
	}

	// ValidePos and LastValidePos, followed by the last valid scene context
	// when the hero was on an object that disallows saving its position.
	if (stream.pos() - start != serializer.bytesSynced() || stream.size() - stream.pos() < 8) {
		return false;
	}
	const int32 validPosition = stream.readSint32LE();
	stream.readSint32LE();
	if (!validPosition) {
		if (stream.size() - stream.pos() < 8) {
			return false;
		}
		stream.readSint32LE();
		const uint32 validSize = stream.readUint32LE();
		if (validSize > kMaxValidPosition || !stream.skip(validSize)) {
			return false;
		}
	}
	return !stream.err() && stream.pos() <= stream.size();
}

} // namespace

bool readLba2SaveHeader(Common::SeekableReadStream &file, Common::String &name, int32 &cube, bool &compressed) {
	const byte version = file.readByte();
	if ((version & ~kSaveCompressed) != kSaveVersion) {
		return false;
	}
	compressed = (version & kSaveCompressed) != 0;
	cube = file.readSint32LE();
	if (cube < 0 || cube >= HOLO_MAX_CUBE) {
		return false;
	}
	name.clear();
	for (uint32 i = 0; i <= kMaxPlayerName; ++i) {
		const byte ch = file.readByte();
		if (file.err() || file.eos()) {
			return false;
		}
		if (!ch) {
			break;
		}
		if (i == kMaxPlayerName) {
			return false;
		}
		name += ch;
	}
	return file.size() - file.pos() > (compressed ? 4 : kSaveThumbnailSize);
}

bool loadLba2SaveThumbnail(Common::SeekableReadStream &file, byte *out) {
	if (!out) {
		return false;
	}
	Common::String name;
	int32 cube;
	bool compressed;
	if (!readLba2SaveHeader(file, name, cube, compressed)) {
		return false;
	}

	Common::ScopedPtr<LzssReadStream> decompressed;
	Common::SeekableReadStream *payload = &file;
	if (compressed) {
		const uint32 size = file.readUint32LE();
		if (size <= kSaveThumbnailSize || size > kMaxSavePayload || file.err() || file.eos()) {
			return false;
		}
		const int64 remaining = file.size() - file.pos();
		if (remaining <= 0 || remaining > kMaxSavePayload + kMaxSavePayload / 8) {
			return false;
		}
		Common::SeekableReadStream *encoded = file.readStream(remaining);
		if (!encoded) {
			return false;
		}
		decompressed.reset(new LzssReadStream(encoded, 1, size));
		if (decompressed->err()) {
			return false;
		}
		payload = decompressed.get();
	}
	return payload->read(out, kSaveThumbnailSize) == kSaveThumbnailSize;
}

bool GameState::loadLba2Game(Common::SeekableReadStream &file) {
	Common::String name;
	int32 cube;
	bool compressed;
	if (!readLba2SaveHeader(file, name, cube, compressed) ||
		cube >= HQR::numEntries(Resources::HQR_SCENE_FILE) - 1 ||
		HQR::entrySize(Resources::HQR_SCENE_FILE, cube + 1) == 0) {
		return false;
	}

	Common::ScopedPtr<LzssReadStream> decompressed;
	Common::SeekableReadStream *payload = &file;
	if (compressed) {
		const uint32 size = file.readUint32LE();
		if (size <= kSaveThumbnailSize || size > kMaxSavePayload || file.err() || file.eos()) {
			return false;
		}
		const int64 remaining = file.size() - file.pos();
		if (remaining <= 0 || remaining > kMaxSavePayload + kMaxSavePayload / 8) {
			return false;
		}
		Common::SeekableReadStream *encoded = file.readStream(remaining);
		if (!encoded) {
			return false;
		}
		decompressed.reset(new LzssReadStream(encoded, 1, size));
		if (decompressed->err()) {
			return false;
		}
		payload = decompressed.get();
	}
	if (payload->size() - payload->pos() <= kSaveThumbnailSize || !payload->skip(kSaveThumbnailSize)) {
		return false;
	}
	const int64 contextStart = payload->pos();
	SavedGlobals globals;
	SavedScene scene;
	const auto supportedBehaviour = [](byte behaviour) {
		return behaviour <= (byte)HeroBehaviourType::kProtoPack || behaviour == (byte)HeroBehaviourType::kConch ||
			behaviour == (byte)HeroBehaviourType::kJetPack || behaviour == (byte)HeroBehaviourType::kBUGGY;
	};
	if (!readContext(*payload, globals, scene) || !supportedBehaviour(globals.behaviour) ||
		!supportedBehaviour(globals.savedBehaviour) ||
		globals.followedActor >= NUM_MAX_ACTORS || globals.weapon >= MAX_INVENTORY_LBA2 ||
		(scene.buggyNumber & ~BUGGY_PRESENT) >= NUM_MAX_ACTORS) {
		return false;
	}
	for (const SavedInventoryItem &item : globals.inventory) {
		if (item.model < 0 || item.model >= ARRAYSIZE(_tabInv[0].tabObj3D)) {
			return false;
		}
	}
	const uint32 contextSize = payload->pos() - contextStart;
	_lba2LoadedContext.resize(contextSize);
	if (!payload->seek(contextStart) || payload->read(_lba2LoadedContext.data(), contextSize) != contextSize) {
		_lba2LoadedContext.clear();
		return false;
	}

	initEngineVars();
	Common::strlcpy(_engine->_menuOptions->_saveGameName, name.c_str(), sizeof(_engine->_menuOptions->_saveGameName));
	memcpy(_listFlagGame, globals.gameFlags, sizeof(_listFlagGame));
	for (uint i = 0; i < ARRAYSIZE(_tabInv); ++i) {
		_tabInv[i].ptMagie = globals.inventory[i].magicPoints;
		_tabInv[i].flagInv = globals.inventory[i].flags;
		_tabInv[i].idObj3D = globals.inventory[i].model;
	}
	static_cast<HolomapV2 *>(_engine->_holomap)->loadSaveFlags(globals.holomapFlags);
	_goldPieces = globals.kashes;
	_zlitosPieces = globals.zlitos;
	_magicLevelIdx = globals.magicLevel;
	_magicPoint = globals.magicPoints;
	_inventoryNumLeafsBox = globals.cloverBoxes;
	_inventoryNumLeafs = _listFlagGame[LBA2_FLAG_CLOVER];
	_lba2Weapon = globals.weapon;

	Scene &target = *_engine->_scene;
	if (_engine->isLBA2Demo1997()) {
		_engine->_lba2DemoCheckpoint = cube == 125 ? 2 : (cube == 183 || cube == 184 ? 1 : 0);
	}
	target._newCube = cube;
	target._sceneStart = globals.sceneStart;
	target._flagChgCube = ScenePositionType::kReborn;
	_engine->_actor->_heroBehaviour = (HeroBehaviourType)globals.behaviour;
	_engine->_actor->_previousHeroBehaviour = _engine->_actor->_heroBehaviour;
	_engine->_actor->_saveHeroBehaviour = (HeroBehaviourType)globals.savedBehaviour;
	target._sceneHero->_saveGenBody = (BodyType)globals.savedBody;
	_engine->timerRef = globals.timer;
	if (!scene.actors.empty()) {
		const SavedActor &hero = scene.actors.front();
		target._sceneHero->_genBody = (BodyType)hero.body;
		_engine->_actor->_previousHeroAngle = ClampAngle(hero.beta);
	}
	return true;
}

bool GameState::restoreLba2Scene() {
	if (_lba2LoadedContext.empty()) {
		return false;
	}
	Common::MemoryReadStream context(_lba2LoadedContext.data(), _lba2LoadedContext.size());
	SavedGlobals globals;
	SavedScene saved;
	const bool ok = readContext(context, globals, saved);
	_lba2LoadedContext.clear();
	if (!ok) {
		return false;
	}
	Scene &scene = *_engine->_scene;
	memcpy(scene._listFlagCube, globals.cubeFlags, sizeof(scene._listFlagCube));
	_nbLittleKeys = globals.littleKeys;
	scene._numObjFollow = globals.followedActor < scene._nbObjets ? globals.followedActor : OWN_ACTOR_SCENE_INDEX;

	// LoadContexte takes the scene-start path for a different scenario checksum.
	if (globals.sceneStart.x == -1 || globals.checksum != scene._checksum) {
		scene._sceneStart = scene._sceneHeroPos;
		scene._sceneHero->_posObj = scene._sceneStart;
		scene._startYFalling = 0;
		return false;
	}
	uint32 patchBytes = 0;
	for (const Scene::ScenePatch &patch : scene._patches) {
		patchBytes += patch.size;
	}
	if (saved.actors.size() != (uint32)scene._nbObjets || saved.zones.size() != (uint32)scene._sceneNumZones * 4 ||
		saved.patchCount != scene._patches.size() || saved.patches.size() != patchBytes) {
		warning("LBA2 save does not match the scene data");
		return false;
	}
	uint32 offset = 0;
	for (const Scene::ScenePatch &patch : scene._patches) {
		memcpy(scene._currentScene + patch.offset, saved.patches.data() + offset, patch.size);
		offset += patch.size;
	}

	for (uint i = 0; i < saved.actors.size(); ++i) {
		const SavedActor &source = saved.actors[i];
		ActorStruct &actor = *scene.getActor(i);
		actor._flags = {};
		scene.setActorStaticFlags(&actor, source.flags);
		actor._genBody = (BodyType)source.body;
		actor._genAnim = (AnimationTypes)source.animation;
		actor._sprite = source.sprite;
		actor._posObj = source.position;
		actor._beta = ClampAngle(source.beta);
		actor._hitForce = source.hitForce;
		actor.SizeSHit = source.sizeHit;
		if (actor._flags.bHasSpriteAnim3D) {
			actor.A3DS.Num = source.coordinates[0];
		}
		DynamicFlagsStruct workFlags{};
		unpackFlags(workFlags, source.workFlags);
		// Removed actors can still have a generic body or sprite in the save.
		if (!IS_HERO(i) && (source.bodyNum == -1 || workFlags.bIsDead)) {
			actor._body = -1;
		} else if (actor._flags.bSprite3D || actor._entityDataPtr) {
			_engine->_actor->startInitObj(i);
		}
		if (actor._flags.bHasSpriteAnim3D) {
			actor.A3DS.Deb = source.coordinates[1];
			actor.A3DS.Fin = source.coordinates[2];
		}
		if (actor._anim >= 0 && actor._anim < NUM_ANIMS && actor._body >= 0 && !actor._flags.bSprite3D) {
			const AnimData &animation = _engine->_resources->_animData[actor._anim];
			const int32 lastFrame = source.lastOffsetIsPointer ? source.nextFrame : source.lastFrame;
			if (lastFrame >= 0 && lastFrame < (int32)animation.getNbFramesAnim() &&
				source.nextFrame >= 0 && source.nextFrame < (int32)animation.getNbFramesAnim()) {
				BodyData &body = actor._entityDataPtr->getBody(actor._body);
				_engine->_animations->setAnimObjet(lastFrame, animation, body, &body._animTimerData);
				body._animTimerData.time = source.lastTimer;
				actor._frame = source.nextFrame;
			}
		}
		actor._nextGenAnim = (AnimationTypes)source.nextAnimation;
		actor._flagAnim = (AnimType)source.animationMode;
		actor._animStep = source.lastStep;
		actor._animStepBeta = source.lastRotationStep.y;
		actor._delayInMillis = actor._cropLeft = source.info[0];
		actor._cropTop = source.info[1];
		actor._cropRight = source.info[2];
		actor._followedActor = actor._cropBottom = source.info[3];
		actor.setCollision((ShapeType)source.collision);
		unpackFlags(actor._bonusParameter, source.optionFlags);
		actor._workFlags = workFlags;
		if (actor._workFlags.bIsDoingSuperHit) {
			actor._superHitPosition = IVec3(source.coordinates[0], source.coordinates[1], source.coordinates[2]);
		}
		actor._boundingBox.mins = IVec3(source.bounds[0], source.bounds[2], source.bounds[4]);
		actor._boundingBox.maxs = IVec3(source.bounds[1], source.bounds[3], source.bounds[5]);
		actor._oldPos = source.oldPosition;
		actor._processActor = source.position;
		actor.setLife(source.life);
		actor._hitBy = source.hitBy;
		actor._armor = source.armour;
		actor._labelTrack = source.label;
		actor._offsetLabelTrack = source.offsetLabel;
		actor._memoLabelTrack = source.savedLabel;
		actor._saveOffsetLife = source.savedLife;
		actor._offsetTrack = source.offsetTrack < actor._moveScriptSize ? source.offsetTrack : -1;
		actor._offsetLife = source.offsetLife < actor._lifeScriptSize ? source.offsetLife : -1;
		actor._move = (ControlMode)source.move;
		const int32 speed = source.boundAngle[0];
		if (actor._move == ControlMode::kWagon) {
			actor._wagon.speed = speed;
			actor._wagon.remainder = source.boundAngle[1];
			actor._wagon.lastTime = source.boundAngle[2];
			actor._wagon.angle = ClampAngle(source.boundAngle[3]);
			actor._wagon.end = ClampAngle(source.boundAngle[4]);
			actor._wagon.frontAxle = source.coordinates[0];
			actor._wagon.rearAxle = source.coordinates[2];
		} else if (actor._flags.bSprite3D) {
			actor._spriteMoveSpeed = speed;
			actor._spriteMoveFraction = source.boundAngle[1];
			actor._spriteMoveTime = source.boundAngle[2];
		} else if (actor._move == ControlMode::kManual) {
			actor._manualTurnSpeed = speed;
			actor._manualTurnFraction = source.boundAngle[1];
			actor._manualTurnTime = source.boundAngle[2];
			actor._manualTurnEnd = ClampAngle(source.boundAngle[4]);
		} else if (speed) {
			int32 delta = ClampAngle(source.boundAngle[4] - actor._beta);
			if (speed < 0 && delta != 0) {
				delta -= LBAAngles::ANGLE_360;
			}
			const int32 millis = CLIP<int64>(int64(delta) * 1000 / speed, 0, LBAAngles::ANGLE_360 - 1);
			_engine->_movements->initRealAngle(actor._beta, source.boundAngle[4], millis, &actor.realAngle);
		}
		actor._srot = source.speed;
		actor._animDial = (AnimationTypes)source.dialogueAnimation;
		actor._exeSwitchFunction = source.switchFunction;
		actor._exeSwitchValue = source.switchValue;
		actor._exeSwitchType = source.switchType;
		actor._doorWidth = source.doorWidth;
		actor._brickSound = source.brickSound;
		actor._zoneSce = source.zone;
		if (source.carriedBy & CARRY_BY_DECORS) {
			// classic CarryBy may encode decor index | CARRY_BY_DECORS
			actor._carryBy = source.carriedBy;
		} else if (source.carriedBy >= 0 && source.carriedBy < scene._nbObjets) {
			actor._carryBy = source.carriedBy;
		} else {
			actor._carryBy = -1;
		}
		actor._objCol = source.objCollision < scene._nbObjets ? source.objCollision : -1;
		actor.SampleAlways = source.sample;
		actor.SampleVolume = source.sampleVolume;
	}
	for (int32 i = 0; i < scene._sceneNumZones; ++i) {
		ZoneStruct::GenericInfo &zone = scene._sceneZones[i].infoData.generic;
		zone.info1 = saved.zones[i * 4];
		zone.info2 = saved.zones[i * 4 + 1];
		zone.info3 = saved.zones[i * 4 + 2];
		zone.info7 = saved.zones[i * 4 + 3];
	}
	_engine->_flagRain = false;
	for (uint32 i = 0; i < saved.overlays.size(); i += 16) {
		const byte *record = saved.overlays.data() + i;
		const uint16 type = READ_LE_UINT16(record + 6);
		if ((type & ~INCRUST_YCLIP) >= (uint16)OverlayType::koMax) {
			continue;
		}
		OverlayListStruct &overlay = _engine->_redraw->overlayList[i / 16];
		overlay.num = (int16)READ_LE_UINT16(record);
		overlay.x = (int16)READ_LE_UINT16(record + 2);
		overlay.y = (int16)READ_LE_UINT16(record + 4);
		overlay.type = (OverlayType)type;
		overlay.info = (int16)READ_LE_UINT16(record + 8);
		overlay.move = (OverlayPosType)(int16)READ_LE_UINT16(record + 10);
		overlay.timerEnd = READ_LE_UINT32(record + 12);
		if (overlay.type == OverlayType::koRain && overlay.num != -1 && overlay.timerEnd > _engine->timerRef) {
			_engine->_flagRain = true;
		}
	}
	_engine->_grid->_wideExteriorView = saved.cameraView == 1;
	_engine->_grid->_addBetaCam = ClampAngle(saved.camera[4]);
	_engine->_grid->_exteriorDistance = saved.camera[0];
	_engine->_grid->_exteriorAngles = IVec3(saved.camera[1], saved.camera[2], saved.camera[3]);
	_engine->_grid->_exteriorOffset = IVec3(saved.camera[5], saved.camera[6], saved.camera[7]);
	_engine->_grid->_exteriorCameraForced = saved.cameraZone != 0;
	for (uint i = 0; i < MAX_DARTS; ++i) {
		Dart::T_DART &dart = _engine->_dart->ListDart[i];
		dart.PosX = saved.darts[i].PosX;
		dart.PosY = saved.darts[i].PosY;
		dart.PosZ = saved.darts[i].PosZ;
		dart.Alpha = saved.darts[i].Alpha;
		dart.Beta = saved.darts[i].Beta;
		dart.NumCube = saved.darts[i].NumCube;
		dart.Flags = saved.darts[i].Flags;
	}
	_engine->_movements->_lastJoyFlag = saved.lastJoyFlag != 0;
	scene._flagClimbing = saved.climbing != 0;
	scene._startYFalling = saved.startYFalling;
	scene._cinemaMode = saved.cinemaMode;
	scene._cinemaStartTime = saved.cinema[0];
	scene._cinemaStartHeight = CLIP<int32>(saved.cinema[2], 0, 40);
	scene._cinemaDuration = CLIP<int32>(saved.cinema[3], 1, 500);
	scene._cinemaHeight = CLIP<int32>(saved.cinema[4], 0, 40);
	_engine->_interface->_animateTexture = saved.animateTexture != 0;
	_engine->_extra->_pixelFlows = saved.flows;
	for (uint extraOffset = 0; extraOffset < saved.extras.size(); extraOffset += 68) {
		const uint32 flags = READ_LE_UINT32(saved.extras.data() + extraOffset + 40);
		if (flags & (1U << 11)) { // EXTRA_PROTECT
			_engine->_extra->toggleProtection();
			break;
		}
	}
	_magicBallType = saved.magicBallType;
	_magicBallCount = saved.magicBallCount;
	_engine->_cameraZone = saved.cameraZone != 0;
	_engine->_sound->_parmSampleDecalage = saved.sampleDecalage;
	_engine->_sound->_parmSampleFrequence = saved.sampleFrequency;
	_engine->_sound->_parmSampleVolume = saved.sampleVolume;
	_engine->_buggy->NumBuggy = saved.buggyNumber;
	static_assert(sizeof(_slatePlans) == sizeof(saved.slate), "LBA2 slate size must match the save format");
	memcpy(_slatePlans, saved.slate, sizeof(_slatePlans));
	_slateCount = MIN<uint8>(saved.slateCount, ARRAYSIZE(_slatePlans));
	_slateSelected = _slateCount > 0 ? MIN<uint8>(saved.currentSlate, _slateCount - 1) : 0;
	for (uint i = 0; i < MAX_BUGGYS; ++i) {
		_engine->_buggy->ListBuggy[i] = saved.buggies[i];
	}
	_engine->_grid->_startCube = globals.startCube;
	return true;
}

bool GameState::saveLba2Game(Common::WriteStream &file) {
	Scene &scene = *_engine->_scene;
	if (_engine->isLBA2Demo1996() || scene._numCube < 0 || !scene._currentScene ||
		scene._nbObjets <= 0 || scene._nbObjets > NUM_MAX_ACTORS) {
		return false;
	}

	SavedGlobals globals;
	memcpy(globals.gameFlags, _listFlagGame, sizeof(_listFlagGame));
	memcpy(globals.cubeFlags, scene._listFlagCube, sizeof(scene._listFlagCube));
	globals.behaviour = (byte)_engine->_actor->_heroBehaviour;
	globals.kashes = _goldPieces;
	globals.zlitos = _zlitosPieces;
	globals.magicLevel = _magicLevelIdx;
	globals.magicPoints = _magicPoint;
	globals.littleKeys = _nbLittleKeys;
	globals.cloverBoxes = _inventoryNumLeafsBox;
	globals.sceneStart = scene._sceneStart;
	globals.startCube = _engine->_grid->_startCube;
	globals.weapon = _lba2Weapon;
	globals.timer = _engine->timerRef;
	globals.followedActor = scene._numObjFollow;
	globals.savedBehaviour = (byte)_engine->_actor->_saveHeroBehaviour;
	globals.savedBody = (int8)scene._sceneHero->_saveGenBody;
	static_cast<HolomapV2 *>(_engine->_holomap)->writeSaveFlags(globals.holomapFlags);
	for (uint i = 0; i < ARRAYSIZE(_tabInv); ++i) {
		globals.inventory[i].magicPoints = _tabInv[i].ptMagie;
		globals.inventory[i].flags = _tabInv[i].flagInv;
		globals.inventory[i].model = _tabInv[i].idObj3D;
	}
	globals.checksum = scene._checksum;

	SavedScene saved;
	saved.lastJoyFlag = _engine->_movements->_lastJoyFlag;
	saved.magicBallType = _magicBallType;
	saved.magicBallCount = _magicBallCount;
	saved.climbing = scene._flagClimbing;
	saved.startYFalling = scene._startYFalling;
	saved.cameraZone = _engine->_cameraZone;
	saved.penguinActive = scene._mecaPenguinIdx >= 0 && scene.getActor(scene._mecaPenguinIdx)->_body != -1;
	for (uint i = 0; i < MAX_DARTS; ++i) {
		saved.darts[i] = _engine->_dart->ListDart[i];
	}

	saved.actors.resize(scene._nbObjets);
	for (int32 i = 0; i < scene._nbObjets; ++i) {
		const ActorStruct &actor = *scene.getActor(i);
		SavedActor &dest = saved.actors[i];
		dest.body = (int8)actor._genBody;
		dest.collision = (byte)actor.brickShape();
		dest.animation = (int16)actor._genAnim;
		dest.nextAnimation = (int16)actor._nextGenAnim;
		dest.oldPosition = actor._oldPos;
		dest.info[0] = actor._flags.bSpriteClip ? actor._cropLeft : actor._delayInMillis;
		dest.info[1] = actor._cropTop;
		dest.info[2] = actor._cropRight;
		dest.info[3] = actor._flags.bSpriteClip ? actor._cropBottom : actor._followedActor;
		if (actor._move == ControlMode::kWagon) {
			dest.info[0] = actor._cropLeft;
			dest.info[3] = actor._cropBottom;
			dest.coordinates[0] = actor._wagon.frontAxle;
			dest.coordinates[2] = actor._wagon.rearAxle;
		}
		if (actor._flags.bHasSpriteAnim3D) {
			dest.coordinates[0] = actor.A3DS.Num;
			dest.coordinates[1] = actor.A3DS.Deb;
			dest.coordinates[2] = actor.A3DS.Fin;
		}
		if (actor._workFlags.bIsDoingSuperHit) {
			dest.coordinates[0] = actor._superHitPosition.x;
			dest.coordinates[1] = actor._superHitPosition.y;
			dest.coordinates[2] = actor._superHitPosition.z;
		}
		dest.sizeHit = actor.SizeSHit;
		dest.hitBy = actor._hitBy;
		dest.hitForce = actor._hitForce;
		dest.life = actor._lifePoint;
		dest.optionFlags = packFlags(actor._bonusParameter);
		dest.sprite = actor._sprite;
		dest.offsetLabel = actor._offsetLabelTrack;
		dest.entity = i == OWN_ACTOR_SCENE_INDEX ? globals.behaviour : actor._file3dIndex;
		dest.armour = actor._armor;
		dest.bounds[0] = actor._boundingBox.mins.x;
		dest.bounds[1] = actor._boundingBox.maxs.x;
		dest.bounds[2] = actor._boundingBox.mins.y;
		dest.bounds[3] = actor._boundingBox.maxs.y;
		dest.bounds[4] = actor._boundingBox.mins.z;
		dest.bounds[5] = actor._boundingBox.maxs.z;
		dest.oldBeta = actor._beta;
		// MOVE.CPP, InitBoundAngleMove. Store the actor's current angle and
		// destination with a velocity in thousandths of an angle unit per ms.
		const int32 targetAngle = actor.realAngle.timeValue ? actor.realAngle.endValue : actor._beta;
		const int32 delta = ClampAngle(targetAngle - actor._beta + LBAAngles::ANGLE_180) - LBAAngles::ANGLE_180;
		const int64 remain = int64(actor.realAngle.memoTicks) + actor.realAngle.timeValue - globals.timer;
		dest.boundAngle[0] = remain > 0 ? (int64(delta) * 1000) / remain : 0;
		dest.boundAngle[1] = 500;
		dest.boundAngle[2] = globals.timer;
		dest.boundAngle[3] = actor._beta;
		dest.boundAngle[4] = targetAngle;
		if (actor._move == ControlMode::kWagon) {
			dest.boundAngle[0] = actor._wagon.speed;
			dest.boundAngle[1] = actor._wagon.remainder;
			dest.boundAngle[2] = actor._wagon.lastTime;
			dest.boundAngle[3] = actor._wagon.angle;
			dest.boundAngle[4] = actor._wagon.end;
		} else if (actor._flags.bSprite3D) {
			dest.boundAngle[0] = actor._spriteMoveSpeed;
			dest.boundAngle[1] = actor._spriteMoveFraction;
			dest.boundAngle[2] = actor._spriteMoveTime;
		} else if (actor._move == ControlMode::kManual) {
			dest.boundAngle[0] = actor._manualTurnSpeed;
			dest.boundAngle[1] = actor._manualTurnFraction;
			dest.boundAngle[2] = actor._manualTurnTime;
			dest.boundAngle[4] = actor._workFlags.bSKATING ? actor._manualTurnEnd : actor._beta;
		}
		dest.offsetTrack = actor._offsetTrack;
		dest.speed = actor._srot;
		dest.offsetLife = actor._offsetLife;
		dest.dialogueAnimation = (int16)actor._animDial;
		dest.carriedBy = actor._carryBy;
		dest.move = (byte)actor._move;
		dest.objCollision = actor._objCol;
		dest.zone = actor._zoneSce;
		dest.label = actor._labelTrack;
		dest.savedLabel = actor._memoLabelTrack;
		dest.savedLife = actor._saveOffsetLife;
		dest.flags = packFlags(actor._flags);
		dest.workFlags = packFlags(actor._workFlags);
		dest.doorWidth = actor._doorWidth;
		dest.animationMode = (byte)actor._flagAnim;
		dest.brickSound = actor._brickSound;
		dest.switchFunction = actor._exeSwitchFunction;
		dest.switchType = actor._exeSwitchType;
		dest.switchValue = actor._exeSwitchValue;
		dest.sample = actor.SampleAlways;
		dest.sampleVolume = actor.SampleVolume;
		dest.position = actor.posObj();
		dest.beta = actor._beta;
		dest.lastStep = actor._animStep;
		dest.lastRotationStep.y = actor._animStepBeta;
		if (actor._flags.bSprite3D && actor._body >= 0) {
			dest.bodyNum = dest.nextBodyNum = actor._sprite;
		} else if (actor._body >= 0 && actor._entityDataPtr) {
			const EntityBody *body = actor._entityDataPtr->getEntityBody(actor._body);
			if (body) {
				dest.bodyNum = dest.nextBodyNum = body->hqrBodyIndex;
			}
			if (body && actor._anim >= 0 && actor._anim < NUM_ANIMS) {
				const AnimData &animation = _engine->_resources->_animData[actor._anim];
				dest.frames = animation.getNbFramesAnim();
				if (dest.frames) {
					dest.animNum = actor._anim;
					dest.groups = dest.lastGroups = dest.nextGroups = animation.getNumBoneframes();
					dest.loopFrame = animation.getLoopFrame();
					dest.nextFrame = CLIP<int32>(actor._frame, 0, dest.frames - 1);
					dest.lastFrame = dest.nextFrame ? dest.nextFrame - 1 : 0;
					for (uint frame = 0; frame < dest.frames; ++frame) {
						if (animation.getKeyframe(frame) == body->body._animTimerData.ptr) {
							dest.lastFrame = frame;
							break;
						}
					}
					const uint32 frameSize = (dest.groups + 1) * 8;
					dest.loopOffset = 8 + frameSize * dest.loopFrame;
					dest.lastOffset = 8 + frameSize * dest.lastFrame;
					dest.nextOffset = 8 + frameSize * dest.nextFrame;
					dest.lastTimer = body->body._animTimerData.time;
					dest.nextTimer = dest.lastTimer + animation.getKeyframe(dest.nextFrame)->length;
					dest.time = globals.timer;
					dest.master = animation.getKeyframe(dest.nextFrame)->animMasterRot;
				}
			}
		}
	}

	saved.patchCount = scene._patches.size();
	for (const Scene::ScenePatch &patch : scene._patches) {
		const uint32 start = saved.patches.size();
		saved.patches.resize(start + patch.size);
		if (patch.size) {
			memcpy(saved.patches.data() + start, scene._currentScene + patch.offset, patch.size);
		}
	}
	for (int32 i = 0; i < scene._sceneNumZones; ++i) {
		const ZoneStruct::GenericInfo &zone = scene._sceneZones[i].infoData.generic;
		saved.zones.push_back(zone.info1);
		saved.zones.push_back(zone.info2);
		saved.zones.push_back(zone.info3);
		saved.zones.push_back(zone.info7);
	}
	for (const OverlayListStruct &overlay : _engine->_redraw->overlayList) {
		if (overlay.num == -1) {
			continue;
		}
		const uint32 offset = saved.overlays.size();
		saved.overlays.resize(offset + 16);
		byte *record = saved.overlays.data() + offset;
		WRITE_LE_UINT16(record, overlay.num);
		WRITE_LE_UINT16(record + 2, overlay.x);
		WRITE_LE_UINT16(record + 4, overlay.y);
		WRITE_LE_UINT16(record + 6, (int)overlay.type);
		WRITE_LE_UINT16(record + 8, overlay.info);
		WRITE_LE_UINT16(record + 10, (int)overlay.move);
		WRITE_LE_UINT32(record + 12, overlay.timerEnd);
	}
	saved.cameraView = _engine->_grid->_wideExteriorView;
	saved.camera[0] = _engine->_grid->_exteriorDistance;
	saved.camera[1] = _engine->_grid->_exteriorAngles.x;
	saved.camera[2] = _engine->_grid->_exteriorAngles.y;
	saved.camera[3] = _engine->_grid->_exteriorAngles.z;
	saved.camera[4] = _engine->_grid->_addBetaCam;
	saved.camera[5] = _engine->_grid->_exteriorOffset.x;
	saved.camera[6] = _engine->_grid->_exteriorOffset.y;
	saved.camera[7] = _engine->_grid->_exteriorOffset.z;
	saved.cinemaMode = scene._cinemaMode;
	saved.cinema[0] = scene._cinemaStartTime;
	saved.cinema[1] = scene._cinemaHeight;
	saved.cinema[2] = scene._cinemaStartHeight;
	saved.cinema[3] = scene._cinemaDuration;
	saved.cinema[4] = scene._cinemaHeight;
	saved.cinema[5] = _engine->height() - 1 - scene._cinemaHeight;
	saved.animateTexture = _engine->_interface->_animateTexture;
	saved.flows = _engine->_extra->_pixelFlows;
	for (const ExtraListStruct &extra : _engine->_extra->_extraList) {
		if (extra.sprite < 0 || !(extra.type & ExtraType::PROTECTION)) {
			continue;
		}
		const uint offset = saved.extras.size();
		saved.extras.resize(offset + 68, 0);
		byte *record = saved.extras.data() + offset;
		WRITE_LE_UINT32(record, extra.pos.x);
		WRITE_LE_UINT32(record + 4, extra.pos.y);
		WRITE_LE_UINT32(record + 8, extra.pos.z);
		WRITE_LE_UINT32(record + 12, 2); // PROTECT_SPEED_MAGIC
		WRITE_LE_UINT32(record + 20, _engine->timerRef);
		WRITE_LE_UINT32(record + 24, extra.info1);
		WRITE_LE_UINT16(record + 32, extra.sprite);
		WRITE_LE_UINT32(record + 40, (1U << 11) | ExtraType::TRANSLUCENT);
		WRITE_LE_UINT32(record + 44, extra.spawnTime);
		record[58] = extra.payload.actorIdx;
		WRITE_LE_UINT32(record + 64, extra.scale);
	}
	saved.sampleDecalage = _engine->_sound->_parmSampleDecalage;
	saved.sampleFrequency = _engine->_sound->_parmSampleFrequence;
	saved.sampleVolume = _engine->_sound->_parmSampleVolume;
	saved.buggyNumber = _engine->_buggy->NumBuggy;
	memcpy(saved.slate, _slatePlans, sizeof(_slatePlans));
	saved.slateCount = _slateCount;
	saved.currentSlate = _slateSelected;
	for (uint i = 0; i < MAX_BUGGYS; ++i) {
		saved.buggies[i] = _engine->_buggy->ListBuggy[i];
	}

	Common::MemoryWriteStreamDynamic context(DisposeAfterUse::YES);
	Common::Serializer serializer(nullptr, &context);
	globals.sync(serializer);
	assert(serializer.bytesSynced() == 1343);
	if (!saved.sync(serializer, nullptr)) {
		return false;
	}
	context.writeSint32LE(1); // ValidePos
	context.writeSint32LE(1); // LastValidePos

	file.writeByte(kSaveVersion);
	file.writeSint32LE(scene._numCube);
	const char *name = _engine->_menuOptions->_saveGameName;
	file.writeString(*name ? name : "Twinsen");
	file.writeByte(0);

	const Graphics::ManagedSurface &surface = _engine->snapshotWorkBuffer();
	const Graphics::Palette &palette = _engine->_screens->_flagPalettePcx ? _engine->_screens->_palettePcx : _engine->_screens->_ptrPal;
	Graphics::Palette normalPalette(0);
	HQR::getPaletteEntry(normalPalette, Resources::HQR_RESS_FILE, RESSHQR_MAINPAL);
	byte colours[256];
	for (uint i = 0; i < ARRAYSIZE(colours); ++i) {
		colours[i] = i;
		if (palette.size() == 256 && normalPalette.size() == 256) {
			byte red, green, blue;
			palette.get(i, red, green, blue);
			colours[i] = normalPalette.findBestColor(red, green, blue, Graphics::kColorDistanceEuclidean);
		}
	}
	const uint32 stepX = (surface.w << 16) / 160;
	const uint32 stepY = (surface.h << 16) / 120;
	byte row[160];
	for (uint y = 0; y < 120; ++y) {
		const byte *source = (const byte *)surface.getBasePtr(0, y * stepY >> 16);
		for (uint x = 0; x < ARRAYSIZE(row); ++x) {
			row[x] = colours[source[x * stepX >> 16]];
		}
		file.write(row, sizeof(row));
	}
	file.write(context.getData(), context.size());
	return !file.err();
}

} // namespace TwinE
