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

#include "twine/scene/actor.h"
#include "common/textconsole.h"
#include "twine/audio/sound.h"
#include "twine/debugger/debug_state.h"
#include "twine/parser/anim3ds.h"
#include "twine/parser/entity.h"
#include "twine/renderer/renderer.h"
#include "twine/renderer/screens.h"
#include "twine/resources/hqr.h"
#include "twine/resources/resources.h"
#include "twine/scene/animations.h"
#include "twine/scene/buggy.h"
#include "twine/scene/collision.h"
#include "twine/scene/extra.h"
#include "twine/scene/gamestate.h"
#include "twine/scene/grid.h"
#include "twine/scene/movements.h"
#include "twine/scene/scene.h"
#include "twine/shared.h"
#include "twine/twine.h"

namespace TwinE {

uint32 BonusParameter::packFlags() const {
	return (uint32(givenNothing) << 0) |
		(uint32(unk2) << 1) |
		(uint32(unk3) << 2) |
		(uint32(unk4) << 3) |
		(uint32(kashes) << 4) |
		(uint32(lifepoints) << 5) |
		(uint32(magicpoints) << 6) |
		(uint32(key) << 7) |
		(uint32(cloverleaf) << 8);
}

Actor::Actor(TwinEEngine *engine) : _engine(engine) {
}

void Actor::restartPerso() {
	ActorStruct *sceneHero = _engine->_scene->_sceneHero;
	const bool driving = _engine->isLBA2() && _previousHeroBehaviour == HeroBehaviourType::kBUGGY;
	sceneHero->_move = driving ? ControlMode::kBuggyManual : ControlMode::kManual;
	memset(&sceneHero->_workFlags, 0, sizeof(sceneHero->_workFlags));
	memset(&sceneHero->_flags, 0, sizeof(sceneHero->_flags));

	sceneHero->_flags.bComputeCollisionWithObj = 1;
	sceneHero->_flags.bComputeCollisionWithBricks = 1;
	sceneHero->_flags.bCheckZone = 1;
	sceneHero->_flags.bCanDrown = 1;
	sceneHero->_flags.bObjFallable = 1;

	sceneHero->_armor = 1;
	sceneHero->_offsetTrack = -1;
	sceneHero->_labelTrack = -1;
	sceneHero->_offsetLife = 0;
	sceneHero->_zoneSce = -1;
	if (_engine->isLBA2()) {
		sceneHero->_animDial = AnimationTypes::kTalk;
		sceneHero->_pendingProjectile = -1;
	}
	sceneHero->_beta = _previousHeroAngle;
	sceneHero->_manualTurnSpeed = 0;
	sceneHero->_manualTurnFraction = 500;
	sceneHero->_manualTurnTime = _engine->timerRef;

	_engine->_movements->initRealAngle(sceneHero->_beta, sceneHero->_beta, LBAAngles::ANGLE_0, &sceneHero->realAngle);
	setBehaviour(_previousHeroBehaviour);
	if (driving) {
		sceneHero->_workFlags.bMANUAL_INTER_FRAME = true;
		sceneHero->_flags.bHasZBuffer = true;
	}

	_cropBottomScreen = 0;
}

void Actor::loadBehaviourEntity(ActorStruct *actor, EntityData &entityData, int16 &bodyAnimIndex, int32 index) {
	_engine->_resources->loadEntityData(entityData, index);
	actor->_entityDataPtr = &entityData;
	bodyAnimIndex = entityData.getAnimIndex(AnimationTypes::kStanding);
	if (bodyAnimIndex == -1) {
		error("Could not find animation data for 3d data with index %i", index);
	}
}

void Actor::loadHeroEntities() {
	ActorStruct *sceneHero = _engine->_scene->_sceneHero;
	loadBehaviourEntity(sceneHero, _heroEntityATHLETIC, _heroAnimIdxATHLETIC, FILE3DHQR_HEROATHLETIC);
	loadBehaviourEntity(sceneHero, _heroEntityAGGRESSIVE, _heroAnimIdxAGGRESSIVE, FILE3DHQR_HEROAGGRESSIVE);
	loadBehaviourEntity(sceneHero, _heroEntityDISCRETE, _heroAnimIdxDISCRETE, FILE3DHQR_HERODISCRETE);
	loadBehaviourEntity(sceneHero, _heroEntityPROTOPACK, _heroAnimIdxPROTOPACK, FILE3DHQR_HEROPROTOPACK);
	loadBehaviourEntity(sceneHero, _heroEntityNORMAL, _heroAnimIdxNORMAL, FILE3DHQR_HERONORMAL);

	_engine->_animations->_currentActorAnimExtraPtr = AnimationTypes::kStanding;
	sceneHero->_ptrAnimAction = _engine->_animations->_currentActorAnimExtraPtr;
}

void Actor::setBehaviour(HeroBehaviourType behaviour) {
	ActorStruct *sceneHero = _engine->_scene->_sceneHero;
	if (_heroBehaviour == HeroBehaviourType::kBUGGY && behaviour != HeroBehaviourType::kBUGGY &&
		(sceneHero->_move == ControlMode::kBuggy || sceneHero->_move == ControlMode::kBuggyManual)) {
		_engine->_buggy->leaveBuggy(behaviour);
		return;
	}
	switch (behaviour) {
	case HeroBehaviourType::kNormal:
		_heroBehaviour = behaviour;
		sceneHero->_entityDataPtr = &_heroEntityNORMAL;
		break;
	case HeroBehaviourType::kAthletic:
		_heroBehaviour = behaviour;
		sceneHero->_entityDataPtr = &_heroEntityATHLETIC;
		break;
	case HeroBehaviourType::kAggressive:
		_heroBehaviour = behaviour;
		sceneHero->_entityDataPtr = &_heroEntityAGGRESSIVE;
		break;
	case HeroBehaviourType::kDiscrete:
		_heroBehaviour = behaviour;
		sceneHero->_entityDataPtr = &_heroEntityDISCRETE;
		break;
	case HeroBehaviourType::kProtoPack:
		_heroBehaviour = behaviour;
		sceneHero->_entityDataPtr = &_heroEntityPROTOPACK;
		if (_engine->isLBA2() && !_engine->isLBA2Demo1996()) {
			sceneHero->_genBody = BodyType::btTunic;
			_engine->_gameState->_lba2Weapon = kiMagicBall;
		}
		break;
	case HeroBehaviourType::kConch:
	case HeroBehaviourType::kJetPack: {
		if (!_engine->isLBA2() || _engine->isLBA2Demo1996()) {
			return;
		}
		const bool conch = behaviour == HeroBehaviourType::kConch;
		EntityData &entity = conch ? _heroEntityConch : _heroEntityJetpack;
		if (entity.getAnimIndex(AnimationTypes::kStanding) == -1) {
			int16 standing;
			loadBehaviourEntity(sceneHero, entity, standing, (int)behaviour);
		}
		_heroBehaviour = behaviour;
		sceneHero->_entityDataPtr = &entity;
		sceneHero->_genBody = BodyType::btTunic;
		_engine->_gameState->_lba2Weapon = conch ? LBA2_FLAG_CONQUE : kiMagicBall;
		break;
	}
	case HeroBehaviourType::kBUGGY: {
		if (!_engine->isLBA2() || _engine->isLBA2Demo1996()) {
			return;
		}
		if (_heroEntityBuggy.getAnimIndex(AnimationTypes::kStanding) == -1) {
			int16 standing;
			loadBehaviourEntity(sceneHero, _heroEntityBuggy, standing, (int)HeroBehaviourType::kBUGGY);
		}
		_heroBehaviour = behaviour;
		sceneHero->_entityDataPtr = &_heroEntityBuggy;
		sceneHero->_genBody = BodyType::btTunic;
		_engine->_gameState->_lba2Weapon = kiMagicBall;
		break;
	}
	default:
		return;
	}

	const BodyType bodyIdx = sceneHero->_genBody;
	if (_engine->isLBA2() && behaviour <= HeroBehaviourType::kDiscrete && _engine->_gameState->_lba2Weapon == LBA2_FLAG_CONQUE) {
		_engine->_gameState->_lba2Weapon = kiMagicBall;
	}

	sceneHero->_body = -1;
	sceneHero->_genBody = BodyType::btNone;

	initBody(bodyIdx, OWN_ACTOR_SCENE_INDEX);

	sceneHero->_genAnim = AnimationTypes::kAnimNone;
	sceneHero->_flagAnim = AnimType::kAnimationTypeRepeat;

	_engine->_animations->initAnim(AnimationTypes::kStanding, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, OWN_ACTOR_SCENE_INDEX);
}

void Actor::setFrame(int32 actorIdx, uint32 frame) {
	ActorStruct &actor = *_engine->_scene->getActor(actorIdx);
	if (actor._flags.bSprite3D || actor._body < 0 || actor._anim < 0 || !actor._entityDataPtr) {
		return;
	}
	const AnimData &animation = _engine->_resources->_animData[actor._anim];
	if (frame >= animation.getNbFramesAnim()) {
		return;
	}
	BodyData &body = actor._entityDataPtr->getBody(actor._body);
	_engine->_animations->setAnimObjet(frame, animation, body, &body._animTimerData);
	actor._frame = (frame + 1) % animation.getNbFramesAnim();
	actor._animStep = IVec3();
	actor._animStepBeta = 0;
}

void Actor::initSprite(int32 spriteNum, int32 actorIdx) {
	ActorStruct *localActor = _engine->_scene->getActor(actorIdx);

	localActor->_sprite = spriteNum; // lba2

	if (!localActor->_flags.bSprite3D) {
		return;
	}
	if (spriteNum != -1 && localActor->_body != spriteNum) {
		const BoundingBox *spritebbox = _engine->_resources->getSpriteBounds(spriteNum).bbox(spriteNum);
		localActor->_body = spriteNum;
		if (spritebbox) {
			localActor->_boundingBox = *spritebbox;
		}
	}
}

TextId Actor::getTextIdForBehaviour() const {
	if (_engine->isLBA2()) {
		return (TextId)(80 + (int)_heroBehaviour);
	}
	if (_heroBehaviour == HeroBehaviourType::kAggressive && _combatAuto) {
		return TextId::kBehaviourAggressiveAuto;
	}
	// the other values are matching the text ids
	return (TextId)(int32)_heroBehaviour;
}

int32 Actor::searchBody(BodyType bodyIdx, int32 actorIdx, ActorBoundingBox &actorBoundingBox) {
	if (bodyIdx == BodyType::btNone) {
		return -1;
	}
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	const EntityBody *body = actor->_entityDataPtr->getEntityBody((int)bodyIdx);
	if (body == nullptr) {
		warning("Failed to get entity body for body idx %i", (int)bodyIdx);
		return -1;
	}
	actorBoundingBox = body->actorBoundingBox;
	return (int)bodyIdx;
}

void Actor::initBody(BodyType gennewbody, int16 actorIdx) {
	ActorStruct *localActor = _engine->_scene->getActor(actorIdx);
	if (localActor->_flags.bSprite3D) {
		return;
	}

	debug(1, "Load body %i for actor %i", (int)gennewbody, actorIdx);

	if (IS_HERO(actorIdx) && _heroBehaviour == HeroBehaviourType::kProtoPack && gennewbody != BodyType::btTunic && gennewbody != BodyType::btNormal) {
		setBehaviour(HeroBehaviourType::kNormal);
	}

	ActorBoundingBox actorBoundingBox;
	const int32 newBody = searchBody(gennewbody, actorIdx, actorBoundingBox);
	if (newBody == -1) {
		localActor->_genBody = BodyType::btNone;
		localActor->_body = -1;
		localActor->_boundingBox = BoundingBox();
		if (gennewbody != BodyType::btNone) {
			debug("Failed to initialize body %i for actor %i", (int)gennewbody, actorIdx);
		}
		return;
	}

	const int32 oldBody = localActor->_body;
	if (oldBody == newBody && !_engine->isLBA2()) {
		return;
	}

	localActor->_body = newBody;
	localActor->_genBody = gennewbody;

	if (actorBoundingBox.hasBoundingBox) {
		localActor->_boundingBox = actorBoundingBox.bbox;
	} else {
		initBodyBoundingBox(*localActor);
	}
	if (oldBody != -1 && oldBody != newBody && localActor->_anim != -1) {
		copyInterAnim(localActor->_entityDataPtr->getBody(oldBody), localActor->_entityDataPtr->getBody(localActor->_body));
	}
}

void Actor::initBodyBoundingBox(ActorStruct &actor) {
	actor._boundingBox = actor._entityDataPtr->getBody(actor._body).bbox;
	const int32 distX = actor._boundingBox.maxs.x - actor._boundingBox.mins.x;
	const int32 distZ = actor._boundingBox.maxs.z - actor._boundingBox.mins.z;
	const int32 size = actor._flags.bUseMiniZv ? MIN(distX, distZ) / 2 : (distX + distZ) / 4;
	actor._boundingBox.mins.x = -size;
	actor._boundingBox.maxs.x = size;
	actor._boundingBox.mins.z = -size;
	actor._boundingBox.maxs.z = size;
}

void Actor::copyInterAnim(const BodyData &src, BodyData &dest) {
	if (!src.isAnimated() || !dest.isAnimated()) {
		return;
	}

	dest._animTimerData = src._animTimerData;

	const int16 numBones = MIN<int16>((int16)src.getNumBones(), (int16)dest.getNumBones());
	for (int16 i = 0; i < numBones; ++i) {
		const BoneFrame *srcBoneFrame = src.getBoneState(i);
		BoneFrame *destBoneFrame = dest.getBoneState(i);
		*destBoneFrame = *srcBoneFrame;
	}
}

void Actor::startInitObj(int16 actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);

	if (actor->_flags.bSprite3D) {
		if (actor->_hitForce != 0) {
			actor->_workFlags.bIsHitting = 1;
		}

		actor->_body = -1;

		initSprite(actor->_sprite, actorIdx);

		actor->_spriteMoveSpeed = 0;
		actor->_spriteMoveFraction = 500;
		actor->_spriteMoveTime = _engine->timerRef;

		if (_engine->isLBA2() && actor->_flags.bHasSpriteAnim3D) {
			const T_ANIM_3DS *anim = _engine->_resources->getAnim(actor->A3DS.Num);
			actor->A3DS.Deb = actor->_sprite;
			actor->A3DS.Fin = anim ? anim->Fin : actor->_sprite;
			actor->_anim3dsStartTime = _engine->timerRef;
		}

		_engine->_movements->initRealAngle(LBAAngles::ANGLE_0, LBAAngles::ANGLE_0, LBAAngles::ANGLE_0, &actor->realAngle);

		if (actor->_flags.bSpriteClip) {
			actor->_animStep = actor->posObj();
		}
	} else {
		actor->_body = -1;

		debug(1, "Init actor %i with model %i", actorIdx, (int)actor->_genBody);
		initBody(actor->_genBody, actorIdx);

		actor->_anim = -1;
		actor->_flagAnim = AnimType::kAnimationTypeRepeat;

		if (actor->_body != -1) {
			_engine->_animations->initAnim(actor->_genAnim, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
		}

		_engine->_movements->initRealAngle(actor->_beta, actor->_beta, LBAAngles::ANGLE_0, &actor->realAngle);
	}

	actor->_offsetTrack = -1;
	actor->_labelTrack = -1;
	actor->_offsetLife = 0;
}

void Actor::initObject(int16 actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	*actor = ActorStruct(_engine->getMaxLife());

	if (_engine->isLBA2() && !_engine->isLBA2Demo1996()) {
		actor->_srot = 51200 / 40;
	}
	actor->_actorIdx = actorIdx;
	actor->_posObj = IVec3(0, SIZE_BRICK_Y, 0);

	_engine->_movements->initRealAngle(LBAAngles::ANGLE_0, LBAAngles::ANGLE_0, LBAAngles::ANGLE_0, &actor->realAngle);
}

void Actor::hitObj(int32 actorIdx, int32 actorIdxAttacked, int32 hitforce, int32 angle) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdxAttacked);
	const bool lba2 = _engine->isLBA2();
	if (actor->_lifePoint <= 0 || (lba2 && (actor->_flags.bNoElectricShock || actor->_workFlags.bIsBlinking))) {
		return;
	}

	if (IS_HERO(actorIdxAttacked) && _engine->_debugState->_godMode) {
		return;
	}

	actor->_hitBy = actorIdx;
	debugC(1, TwinE::kDebugCollision, "Actor %d was hit by %d", actorIdxAttacked, actorIdx);

	if (actor->_armor <= hitforce && (!lba2 || actor->_armor < 51)) {
		if (actor->_genAnim == AnimationTypes::kBigHit || actor->_genAnim == AnimationTypes::kHit2) {
			if (actor->_nextGenAnim != AnimationTypes::kStanding) {
				const int32 tmpAnimPos = actor->_frame;
				actor->_frame = 1;
				_engine->_animations->processAnimActions(actorIdxAttacked);
				actor->_frame = tmpAnimPos;
			}

		} else {
			if (angle != -1) {
				_engine->_movements->initRealAngle(angle, angle, LBAAngles::ANGLE_0, &actor->realAngle);
			}

			if (_engine->getRandomNumber() & 1) {
				_engine->_animations->initAnim(AnimationTypes::kHit2, AnimType::kAnimationInsert, AnimationTypes::kNoAnim, actorIdxAttacked);
			} else {
				_engine->_animations->initAnim(AnimationTypes::kBigHit, AnimType::kAnimationInsert, AnimationTypes::kNoAnim, actorIdxAttacked);
			}
		}

		_engine->_extra->initSpecial(actor->_posObj.x, actor->_posObj.y + 1000, actor->_posObj.z, ExtraSpecialType::kHitStars);

		if (IS_HERO(actorIdxAttacked)) {
			_engine->_movements->_lastJoyFlag = true;
		}
		// TODO: in the original sources this in an else block - dotemu release doesn't have this (so we are going after dotmeu here)
		// else {
		actor->_lifePoint -= lba2 ? hitforce - actor->_armor : hitforce;
		// }
		if (actor->_lifePoint < 0) {
			actor->_lifePoint = 0;
		}
	} else {
		_engine->_animations->initAnim(AnimationTypes::kHit, AnimType::kAnimationInsert, AnimationTypes::kNoAnim, actorIdxAttacked);
	}
}

void Actor::checkCarrier(int32 actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	if (!actor->_flags.bIsCarrierActor) {
		return;
	}
	for (int32 a = 0; a < _engine->_scene->_nbObjets; a++) {
		ActorStruct *otherActor =  _engine->_scene->getActor(a);
		if (otherActor->_carryBy == actorIdx) {
			otherActor->_carryBy = -1;
		}
	}
}

void Actor::giveExtraBonus(int32 actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);

	const int bonusSprite = _engine->_extra->getBonusSprite(actor->_bonusParameter);
	if (bonusSprite == -1) {
		return;
	}
	if (actor->_workFlags.bIsDead) {
		_engine->_extra->addExtraBonus(actor->posObj(), LBAAngles::ANGLE_90, LBAAngles::ANGLE_0, bonusSprite, actor->_bonusAmount);
		_engine->_sound->mixSample3D(Samples::ItemPopup, 0x1000, 1, actor->posObj(), actorIdx);
	} else {
		const ActorStruct *sceneHero = _engine->_scene->_sceneHero;
		const int32 angle = _engine->_movements->getAngle(actor->posObj(), sceneHero->posObj());
		const IVec3 pos(actor->_posObj.x, actor->_posObj.y + actor->_boundingBox.maxs.y, actor->_posObj.z);
		_engine->_extra->addExtraBonus(pos, LBAAngles::ANGLE_70, angle, bonusSprite, actor->_bonusAmount);
		_engine->_sound->mixSample3D(Samples::ItemPopup, 0x1000, 1, pos, actorIdx);
	}
}

// Lba2
#define	START_AROUND_BETA	1024
#define	END_AROUND_BETA		3072
#define	STEP_AROUND_BETA	128	// 16 pos testees
#define GetAngle2D(x0, z0, x1, z1) GetAngleVector2D((x1) - (x0), (z1) - (z0))

void Actor::posObjectAroundAnother(uint8 numsrc, uint8 numtopos) {
	const ActorStruct &source = *_engine->_scene->getActor(numsrc);
	ActorStruct &target = *_engine->_scene->getActor(numtopos);
	const BoundingBox &a = source._boundingBox;
	const BoundingBox &b = target._boundingBox;
	const int aExtent = MAX(MAX(a.mins.x, a.maxs.x), MAX(a.mins.z, a.maxs.z));
	const int bExtent = MAX(MAX(b.mins.x, b.maxs.x), MAX(b.mins.z, b.maxs.z));
	const int distance = aExtent + aExtent / 2 + bExtent + bExtent / 2;
	const IVec3 original = target.posObj();
	for (int step = 0; step < 4096; step += STEP_AROUND_BETA) {
		const IVec2 offset = _engine->_renderer->rotate(0, distance, source._beta + START_AROUND_BETA + step);
		target._posObj = source.posObj() + IVec3(offset.x, 0, offset.y);
		if (_engine->_scene->isOutsideScene()) {
			const Exterior &exterior = _engine->_grid->exterior();
			const int altitude = exterior.altitude(target._posObj.x, target._posObj.z, -1);
			if (altitude < 0) {
				continue;
			}
			target._posObj.y = altitude;
			if (exterior.collidesWithDecor(_engine, target.posObj() + b.mins, target.posObj() + b.maxs)) {
				continue;
			}
		}
		if (_engine->_collision->checkValidObjPos(numtopos, numsrc)) {
			target._beta = _engine->_movements->getAngle(source.posObj(), target.posObj());
			_engine->_movements->clearRealAngle(&target);
			return;
		}
	}
	target._posObj = original;
}

int16 RealValue::getRealValueFromTime(int32 time) {
	if (timeValue) {
		const int32 delta = time - memoTicks;

		if (delta >= timeValue) { // rotation is finished
			timeValue = 0;
			return endValue;
		}

		int32 t = ((endValue - startValue) * delta) / timeValue;
		t += startValue;

		return (int16)t;
	}

	return endValue;
}

int16 RealValue::getRealAngle(int32 time) {
	if (timeValue) {
		int32 delta = time - memoTicks;
		if (delta < timeValue) {
			int32 t = NormalizeAngle(endValue - startValue);
			t = (t * delta) / timeValue;
			t += startValue;
			return (int16)t;
		}

		timeValue = 0;
	}

	return endValue;
}

bool ActorStruct::isAttackAnimationActive() const {
	return _genAnim == AnimationTypes::kRightPunch || _genAnim == AnimationTypes::kLeftPunch || _genAnim == AnimationTypes::kKick;
}

bool ActorStruct::isAttackWeaponAnimationActive() const {
	return _genAnim == AnimationTypes::kSabreAttack || _genAnim == AnimationTypes::kThrowBall || _genAnim == AnimationTypes::kThrowDart || _genAnim == AnimationTypes::kSabreUnknown;
}

bool ActorStruct::isJumpAnimationActive(bool lba2) const {
	return _genAnim == AnimationTypes::kJump || (lba2 && (_genAnim == AnimationTypes::kJumpLeft || _genAnim == AnimationTypes::kJumpRight));
}

} // namespace TwinE
