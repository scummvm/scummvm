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

#include "twine/scene/movements.h"
#include "twine/scene/buggy.h"
#include "twine/scene/wagon.h"
#include "common/textconsole.h"
#include "twine/input.h"
#include "twine/renderer/renderer.h"
#include "twine/resources/resources.h"
#include "twine/scene/actor.h"
#include "twine/scene/animations.h"
#include "twine/scene/collision.h"
#include "twine/scene/extra.h"
#include "twine/scene/gamestate.h"
#include "twine/scene/grid.h"
#include "twine/scene/scene.h"
#include "twine/text.h"
#include "twine/twine.h"

namespace TwinE {

Movements::Movements(TwinEEngine *engine) : _engine(engine) {}

IVec3 Movements::getShadow(const IVec3 &pos) { // GetShadow
	if (_engine->_scene->isOutsideScene()) {
		return IVec3(pos.x, _engine->_grid->exterior().altitude(pos.x, pos.z, pos.y >= 0 ? 0 : -1), pos.z);
	}
	IVec3 shadowCoord;
	const uint8 *ptr = _engine->_grid->getBlockBufferGround(pos, shadowCoord.y);
	shadowCoord.x = pos.x;
	shadowCoord.z = pos.z;

	ShapeType shadowCollisionType;
	const int32 blockIdx = *ptr;
	if (blockIdx) {
		const int32 brickIdx = *(ptr + 1);
		const BlockDataEntry *blockPtr = _engine->_grid->getAdrBlock(blockIdx, brickIdx);
		shadowCollisionType = (ShapeType)blockPtr->brickShape;
	} else {
		shadowCollisionType = ShapeType::kNone;
	}
	_engine->_collision->reajustPos(shadowCoord, shadowCollisionType);
	return shadowCoord;
}

void Movements::initRealAngle(int16 startAngle, int16 endAngle, int16 stepAngle, RealValue *movePtr) {
	movePtr->startValue = ClampAngle(startAngle);
	movePtr->endValue = ClampAngle(endAngle);
	movePtr->timeValue = ClampAngle(stepAngle);
	movePtr->memoTicks = _engine->timerRef;
}

void Movements::clearRealAngle(ActorStruct *actorPtr) {
	initRealAngle(actorPtr->_beta, actorPtr->_beta, LBAAngles::ANGLE_0, &actorPtr->realAngle);
}

void Movements::initRealValue(int16 startAngle, int16 endAngle, int16 stepAngle, RealValue *movePtr) {
	movePtr->startValue = startAngle;
	movePtr->endValue = endAngle;
	movePtr->timeValue = stepAngle;
	movePtr->memoTicks = _engine->timerRef;
}

int32 Movements::getAngle(int32 x0, int32 z0, int32 x1, int32 z1) {
#if 1
	int32 difZ = z1 - z0;
	const int32 newZ = difZ * difZ;

	int32 difX = x1 - x0;
	const int32 newX = difX * difX;

	bool flag;
	// Exchange X and Z
	if (newX < newZ) {
		const int32 tmpEx = difX;
		difX = difZ;
		difZ = tmpEx;

		flag = true;
	} else {
		flag = false;
	}

	_targetActorDistance = (int32)sqrt((float)(newX + newZ));

	if (!_targetActorDistance) {
		return 0;
	}

	const int32 destAngle = (difZ * SCENE_SIZE_HALF) / _targetActorDistance;

	int32 startAngle = LBAAngles::ANGLE_0;
	//	stopAngle  = LBAAngles::ANGLE_90;
	const int16 *shadeAngleTab3(&LBAAngles::sinTab[LBAAngles::ANGLE_135]);
	while (shadeAngleTab3[startAngle] > destAngle) {
		startAngle++;
	}

	if (shadeAngleTab3[startAngle] != destAngle) {
		if ((shadeAngleTab3[startAngle - 1] + shadeAngleTab3[startAngle]) / 2 <= destAngle) {
			startAngle--;
		}
	}

	int32 finalAngle = LBAAngles::ANGLE_45 + startAngle;

	if (difX <= 0) {
		finalAngle = -finalAngle;
	}

	if (flag) {
		finalAngle = -finalAngle + LBAAngles::ANGLE_90;
	}

	return ClampAngle(finalAngle);
#else
	z1 -= z0;
	x1 -= x0;
	const int32 x2 = x1 * x1;
	const int32 z2 = z1 * z1;

	_targetActorDistance = (int32)sqrt((float)(x2 + z2));
	if (!_targetActorDistance) {
		return 0;
	}

	if (z2 > x2) {
		const int32 tmpEx = z1;
		x1 = z1 | 1; // flag = 1
		z1 = tmpEx;
	} else {
		x1 &= -2; // flag = 0
	}

	const int32 tmp = (z1 * SCENE_SIZE_HALF) / _targetActorDistance;

	int32 start = LBAAngles::ANGLE_135;
	int32 end = LBAAngles::ANGLE_135 + LBAAngles::ANGLE_90;
	int32 diff = 0;

	while (start < (end - 1)) {
		int32 angle = (start + end) >> 1;
		diff = tmp - LBAAngles::sinTab[angle];
		if (diff > 0) {
			end = angle;
		} else {
			start = angle;
			if (diff == 0) {
				break;
			}
		}
	}
	if (diff) {
		if (tmp <= ((LBAAngles::sinTab[start] + LBAAngles::sinTab[end]) >> 1)) {
			start = end;
		}
	}

	int32 angle = start - LBAAngles::ANGLE_90;
	if (x1 < 0) {
		angle = -angle;
	}

	if (x1 & 1) {
		angle = LBAAngles::ANGLE_90 - angle;
	}

	return ClampAngle(angle);
#endif
}

void Movements::initRealAngleConst(int32 start, int32 end, int32 duration, RealValue *movePtr) const { // ManualRealAngle
	const int16 cstart = ClampAngle(start);
	const int16 cend = ClampAngle(end);

	movePtr->startValue = cstart;
	movePtr->endValue = cend;
	movePtr->memoTicks = _engine->timerRef;
	if (_engine->isLBA2Demo1996()) {
		const int32 ticks = ABS(NormalizeAngle(cstart - cend)) * duration / LBAAngles::ANGLE_90;
		movePtr->timeValue = CLIP<int32>(ticks * kLba2DemoTickMillis, 0, 32767);
		return;
	}

	const int16 numOfStep = (cstart - cend) * 64;
	int32 t = ABS(numOfStep);
	t /= 64;

	t *= duration;
	t /= 256;

	movePtr->timeValue = (int16)t;
}

void Movements::ChangedCursorKeys::update(TwinEEngine *engine) {
	if (engine->_input->isActionActive(TwinEActionType::TurnLeft)) {
		leftChange = leftDown == 0;
		leftDown = 1;
	} else {
		leftChange = leftDown;
		leftDown = 0;
	}

	if (engine->_input->isActionActive(TwinEActionType::TurnRight)) {
		rightChange = rightDown == 0;
		rightDown = 1;
	} else {
		rightChange = rightDown;
		rightDown = 0;
	}

	if (engine->_input->isActionActive(TwinEActionType::MoveBackward)) {
		backwardChange = backwardDown == 0;
		backwardDown = 1;
	} else {
		backwardChange = backwardDown;
		backwardDown = 0;
	}

	if (engine->_input->isActionActive(TwinEActionType::MoveForward)) {
		forwardChange = forwardDown == 0;
		forwardDown = 1;
	} else {
		forwardChange = forwardDown;
		forwardDown = 0;
	}
}

void Movements::update() {
	_previousChangedCursorKeys = _changedCursorKeys;
	_previousLoopActionKey = _heroActionKey;
	_previousLoopAttackKey = _heroAttackKey;

	_heroActionKey = _engine->_input->isHeroActionActive();
	_heroAttackKey = _engine->_input->isActionActive(TwinEActionType::ThrowMagicBall, false);
	_changedCursorKeys.update(_engine);
}

void Movements::processBehaviourExecution(int actorIdx) {
	switch (_engine->_actor->_heroBehaviour) {
	case HeroBehaviourType::kNormal:
		_actionNormal = true;
		break;
	case HeroBehaviourType::kAthletic: {
		AnimationTypes jump = AnimationTypes::kJump;
		if (_engine->isLBA2()) {
			const ActorStruct *actor = _engine->_scene->getActor(actorIdx);
			if (actor->isJumpAnimationActive(true) || _engine->_scene->_flagClimbing) {
				break;
			}
			_lastJoyFlag = false;
			if (actor->_genAnim == AnimationTypes::kForward) {
				if (actor->_workFlags.bLEFT_JUMP) {
					jump = AnimationTypes::kJumpLeft;
				} else if (actor->_workFlags.bRIGHT_JUMP) {
					jump = AnimationTypes::kJumpRight;
				}
			}
		}
		_engine->_animations->initAnim(jump, AnimType::kAnimationThen, AnimationTypes::kStanding, actorIdx);
		break;
	}
	case HeroBehaviourType::kAggressive:
		if (_engine->_actor->_combatAuto) {
			ActorStruct *actor = _engine->_scene->getActor(actorIdx);
			_lastJoyFlag = true;
			actor->_beta = actor->realAngle.getRealAngle(_engine->timerRef);
			// TODO: previousLoopActionKey must be handled properly
			if (!_previousLoopActionKey || actor->_genAnim == AnimationTypes::kStanding) {
				const int32 aggresiveMode = _engine->getRandomNumber(3);

				switch (aggresiveMode) {
				case 0:
					_engine->_animations->initAnim(AnimationTypes::kKick, AnimType::kAnimationThen, AnimationTypes::kStanding, actorIdx);
					break;
				case 1:
					_engine->_animations->initAnim(AnimationTypes::kRightPunch, AnimType::kAnimationThen, AnimationTypes::kStanding, actorIdx);
					break;
				case 2:
					_engine->_animations->initAnim(AnimationTypes::kLeftPunch, AnimType::kAnimationThen, AnimationTypes::kStanding, actorIdx);
					break;
				}
			}
		} else {
			if (_engine->_input->isActionActive(TwinEActionType::TurnLeft)) {
				_engine->_animations->initAnim(AnimationTypes::kLeftPunch, AnimType::kAnimationThen, AnimationTypes::kStanding, actorIdx);
			} else if (_engine->_input->isActionActive(TwinEActionType::TurnRight)) {
				_engine->_animations->initAnim(AnimationTypes::kRightPunch, AnimType::kAnimationThen, AnimationTypes::kStanding, actorIdx);
			} else if (_engine->_input->isActionActive(TwinEActionType::MoveForward)) {
				_engine->_animations->initAnim(AnimationTypes::kKick, AnimType::kAnimationThen, AnimationTypes::kStanding, actorIdx);
			}
		}
		break;
	case HeroBehaviourType::kDiscrete:
		_engine->_animations->initAnim(AnimationTypes::kHide, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
		break;
	case HeroBehaviourType::kProtoPack:
	case HeroBehaviourType::kConch:
	case HeroBehaviourType::kJetPack:
	case HeroBehaviourType::kBUGGY:
		break;
	}
}

bool Movements::processAttackExecution(int actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	if (_engine->isLBA2()) {
		AnimationTypes animation = AnimationTypes::kAnimNone;
		AnimType mode = AnimType::kAnimationThen;
		switch (_engine->_gameState->_lba2Weapon) {
		case LBA2_FLAG_CONQUE:
			animation = AnimationTypes::kThrowBall;
			mode = AnimType::kAnimationTypeRepeat;
			break;
		case LBA2_FLAG_SARBACANE:
			animation = _engine->_gameState->_tabInv[LBA2_FLAG_SARBACANE].idObj3D == 0 ? AnimationTypes::kBlowpipe : AnimationTypes::kBlowtron;
			mode = AnimType::kAnimationTypeRepeat;
			break;
		case LBA2_FLAG_PISTOLASER:
			animation = AnimationTypes::kLaser;
			break;
		case LBA2_FLAG_SABRE:
			animation = AnimationTypes::kSabreAttack;
			break;
		default:
			break;
		}
		if (animation != AnimationTypes::kAnimNone) {
			_engine->_animations->initAnim(animation, mode, AnimationTypes::kStanding, actorIdx);
			if (!actor->_workFlags.bIsRotationByAnim) {
				applyManualTurn(actor);
			}
			return true;
		}
	}
	if (_engine->isLBA2() && _engine->_gameState->_lba2Weapon == LBA2_FLAG_GANT) {
		const ExtraListStruct *nearest = nullptr;
		int32 distance = 32768;
		for (const ExtraListStruct &extra : _engine->_extra->_extraList) {
			if (extra.sprite == -1 || !(extra.type & ExtraType::REFLECTABLE)) {
				continue;
			}
			const int32 range = getDistance2D(actor->posObj(), extra.pos);
			if (range < distance) {
				nearest = &extra;
				distance = range;
			}
		}
		AnimationTypes animation = AnimationTypes::kGloveRight;
		if (nearest && ClampAngle(actor->_beta - getAngle(actor->posObj(), nearest->pos)) <= LBAAngles::ANGLE_180) {
			animation = AnimationTypes::kGloveLeft;
		}
		_engine->_animations->initAnim(animation, AnimType::kAnimationThen, AnimationTypes::kStanding, actorIdx);
		if (!actor->_workFlags.bIsRotationByAnim) {
			applyManualTurn(actor);
		}
		return true;
	}
	if (_engine->isLBA2() && _engine->_gameState->_lba2Weapon == kiDart) {
		if (!_engine->_gameState->hasItem(kiDart)) {
			return false;
		}
		_engine->_animations->initAnim(AnimationTypes::kThrowDart, AnimType::kAnimationThen, AnimationTypes::kStanding, actorIdx);
		_lastJoyFlag = true;
		actor->_beta = actor->realAngle.getRealAngle(_engine->timerRef);
		return true;
	}
	if (!_engine->_gameState->_weapon) {
		// Use Magic Ball
		if (_engine->_gameState->hasItem(InventoryItems::kiMagicBall)) {
			if (_engine->_gameState->_magicBall == -1) {
				_engine->_animations->initAnim(AnimationTypes::kThrowBall, AnimType::kAnimationThen, AnimationTypes::kStanding, actorIdx);
			}

			_lastJoyFlag = true;
			actor->_beta = actor->realAngle.getRealAngle(_engine->timerRef);
			return true;
		}
	} else if (_engine->_gameState->hasItem(InventoryItems::kiUseSabre)) {
		if (actor->_genBody != BodyType::btSabre) {
			_engine->_actor->initBody(BodyType::btSabre, actorIdx);
		}

		_engine->_animations->initAnim(AnimationTypes::kSabreAttack, AnimType::kAnimationThen, AnimationTypes::kStanding, actorIdx);

		_lastJoyFlag = true;
		actor->_beta = actor->realAngle.getRealAngle(_engine->timerRef);
		return true;
	}
	return false;
}

void Movements::processManualMovementExecution(int actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	if (actor->isAttackAnimationActive()) {
		return;
	}
	if (actor->isJumpAnimationActive(_engine->isLBA2())) {
		return;
	}
	if (actor->isAttackWeaponAnimationActive()) {
		return;
	}
	// Original: if (!MyFire OR ActionNormal) - skip movement when fire buttons are held
	if ((!_heroActionKey && !_heroAttackKey) || _actionNormal) {
		// if walking should get stopped
		if (!_engine->_input->isActionActive(TwinEActionType::MoveForward) && !_engine->_input->isActionActive(TwinEActionType::MoveBackward)) {
			if (_lastJoyFlag && (_heroActionKey != _previousLoopActionKey || _heroAttackKey != _previousLoopAttackKey || _changedCursorKeys != _previousChangedCursorKeys)) {
				_engine->_animations->initAnim(AnimationTypes::kStanding, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
			}
		}

		_lastJoyFlag = false;

		if (_engine->_input->isActionActive(TwinEActionType::MoveForward)) {
			if (!_engine->_scene->_flagClimbing) {
				_engine->_animations->initAnim(AnimationTypes::kForward, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
			}
			_lastJoyFlag = true;
		} else if (_engine->_input->isActionActive(TwinEActionType::MoveBackward)) {
			if (!_engine->isLBA2() || !_engine->_scene->_flagClimbing) {
				_engine->_animations->initAnim(AnimationTypes::kBackward, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
			}
			_lastJoyFlag = true;
		}

		if (_engine->_input->isActionActive(TwinEActionType::TurnLeft)) {
			if (actor->_genAnim == AnimationTypes::kStanding) {
				_engine->_animations->initAnim(AnimationTypes::kTurnLeft, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
			} else {
				if (!actor->_workFlags.bIsRotationByAnim) {
					applyManualTurn(actor);
				}
			}
			_lastJoyFlag = true;
		} else if (_engine->_input->isActionActive(TwinEActionType::TurnRight)) {
			if (actor->_genAnim == AnimationTypes::kStanding) {
				_engine->_animations->initAnim(AnimationTypes::kTurnRight, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
			} else {
				if (!actor->_workFlags.bIsRotationByAnim) {
					applyManualTurn(actor);
				}
			}
			_lastJoyFlag = true;
		}
	}
}

void Movements::processManualRotationExecution(int actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	if (_engine->isLBA2()) {
		manualRealAngle(actor);
		return;
	}
	if (!_engine->_actor->_combatAuto && actor->isAttackAnimationActive()) {
		// it is allowed to rotate in auto aggressive mode - but not in manual mode.
		return;
	}
	if (actor->isJumpAnimationActive()) {
		return;
	}
	int16 tempAngle;
	if (_engine->_input->isActionActive(TwinEActionType::TurnLeft)) {
		tempAngle = LBAAngles::ANGLE_90;
	} else if (_engine->_input->isActionActive(TwinEActionType::TurnRight)) {
		tempAngle = -LBAAngles::ANGLE_90;
	} else {
		tempAngle = LBAAngles::ANGLE_0;
	}

	initRealAngleConst(actor->_beta, actor->_beta + tempAngle, actor->_srot, &actor->realAngle);
}

void Movements::processManualAction(int actorIdx) {
	if (IS_HERO(actorIdx)) {
		if (_engine->isLBA2()) {
			ActorStruct &hero = *_engine->_scene->_sceneHero;
			const bool jetpack = _engine->_actor->_heroBehaviour == HeroBehaviourType::kJetPack;
			hero._workFlags.bFLY_JETPACK = jetpack;
			if (jetpack) {
				const bool forward = _engine->_input->isActionActive(TwinEActionType::MoveForward);
				hero._workFlags.bCHECK_FALLING = !forward;
				const int32 floor = getShadow(hero.posObj()).y;
				const int32 height = hero.posObj().y - floor;
				const bool blocked = hero.brickShape() != ShapeType::kNone;
				if (forward && hero._genAnim == AnimationTypes::kForward && hero._frame > 3 && !blocked) {
					if (height > 543 + SIZE_BRICK_Y / 2) {
						_engine->_animations->initAnim(AnimationTypes::kJetpackLand, AnimType::kAnimationTypeRepeat, AnimationTypes::kStanding, actorIdx);
					} else if (height > 543 - SIZE_BRICK_Y / 2) {
						hero._posObj.y = floor + 543;
					}
				} else if (forward && hero._genAnim == AnimationTypes::kJetpackLand && (height < 543 || blocked)) {
					if (!blocked) {
						hero._posObj.y = floor + 543;
					}
					_engine->_animations->initAnim(AnimationTypes::kForward, AnimType::kAnimationTypeRepeat, AnimationTypes::kStanding, actorIdx);
					if (hero._anim >= 0) {
						BodyData &body = hero._entityDataPtr->getBody(hero._body);
						const AnimData &animation = _engine->_resources->_animData[hero._anim];
						if (animation.getNbFramesAnim() > 3) {
							hero._frame = 3;
							_engine->_animations->setAnimObjet(3, animation, body, &body._animTimerData);
						}
					}
				} else if (!forward) {
					if (hero._genAnim == AnimationTypes::kJetpackLand) {
						_engine->_animations->initAnim(AnimationTypes::kStanding, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
					}
				}
				if (hero._genAnim == AnimationTypes::kJetpackLand) {
					return;
				}
			}
			if (hero._workFlags.bSKATING) {
				return;
			}
			if (_engine->_input->isActionActive(TwinEActionType::Dodge) && !_engine->_scene->_flagClimbing &&
				!hero.isJumpAnimationActive(true) && hero._flagAnim != AnimType::kAnimationAllThen) {
				AnimationTypes dodge = AnimationTypes::kAnimNone;
				if (_engine->_input->isActionActive(TwinEActionType::MoveForward)) {
					dodge = AnimationTypes::kDodgeForward;
				} else if (_engine->_input->isActionActive(TwinEActionType::MoveBackward)) {
					dodge = AnimationTypes::kDodgeBackward;
				} else if (hero._genAnim == AnimationTypes::kStanding && _engine->_input->isActionActive(TwinEActionType::TurnLeft)) {
					dodge = AnimationTypes::kDodgeLeft;
				} else if (hero._genAnim == AnimationTypes::kStanding && _engine->_input->isActionActive(TwinEActionType::TurnRight)) {
					dodge = AnimationTypes::kDodgeRight;
				}
				if (dodge != AnimationTypes::kAnimNone) {
					_engine->_animations->initAnim(dodge, AnimType::kAnimationAllThen, AnimationTypes::kStanding, actorIdx);
					return;
				}
			}
		}
		_actionNormal = false;
		if (_engine->_input->isHeroActionActive()) {
			processBehaviourExecution(actorIdx);
		} else if (_engine->_input->toggleActionIfActive(TwinEActionType::SpecialAction)) {
			_actionNormal = true;
		}
		// MyFire & F_ALT
		if (_engine->_input->isActionActive(TwinEActionType::ThrowMagicBall) && !_engine->_gameState->inventoryDisabled()) {
			processAttackExecution(actorIdx);
		}
	}

	processManualMovementExecution(actorIdx);
	processManualRotationExecution(actorIdx);
}

void Movements::processFollowAction(int actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	const ActorStruct *followedActor = _engine->_scene->getActor(actor->_followedActor);
	int32 newAngle = getAngle(actor->posObj(), followedActor->posObj());
	if (actor->_flags.bSprite3D) {
		actor->_beta = newAngle;
	} else {
		initRealAngleConst(actor->_beta, newAngle, actor->_srot, &actor->realAngle);
	}
}

void Movements::processRandomAction(int actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	if (actor->_workFlags.bIsRotationByAnim) {
		return;
	}

	if (actor->brickCausesDamage()) {
		const int32 angle = ClampAngle(actor->_beta + (_engine->getRandomNumber() & (LBAAngles::ANGLE_180 - 1)) - LBAAngles::ANGLE_90 + LBAAngles::ANGLE_180);
		initRealAngleConst(actor->_beta, angle, actor->_srot, &actor->realAngle);
		actor->_delayInMillis = _engine->timerRef + _engine->getRandomNumber(_engine->toSeconds(6)) + _engine->toSeconds(6);
		_engine->_animations->initAnim(AnimationTypes::kStanding, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
	}

	if (!actor->realAngle.timeValue) {
		_engine->_animations->initAnim(AnimationTypes::kForward, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
		if (_engine->timerRef > actor->_delayInMillis) {
			const int32 angle = ClampAngle(actor->_beta + (_engine->getRandomNumber() & (LBAAngles::ANGLE_180 - 1)) - LBAAngles::ANGLE_90);
			initRealAngleConst(actor->_beta, angle, actor->_srot, &actor->realAngle);
			actor->_delayInMillis = _engine->timerRef + _engine->getRandomNumber(_engine->toSeconds(6)) + _engine->toSeconds(6);
		}
	}
}

void Movements::processTrackAction(int actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	if (actor->_offsetTrack == -1) {
		actor->_offsetTrack = 0;
	}
}

void Movements::processSameXZAction(int actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	if (_engine->isLBA2() && (actor->_followedActor < 0 || actor->_followedActor >= _engine->_scene->_nbObjets)) {
		return;
	}
	const ActorStruct *followedActor = _engine->_scene->getActor(actor->_followedActor);
	actor->_posObj.x = followedActor->_posObj.x;
	actor->_posObj.z = followedActor->_posObj.z;
	if (_engine->isLBA2() && actor->_move == ControlMode::kSameXZBeta) {
		actor->_beta = followedActor->_beta;
		clearRealAngle(actor);
	}
}

void Movements::initLba2ControlMode(ActorStruct &actor) {
	if (actor._move == ControlMode::kSameXZ || actor._move == ControlMode::kSameXZBeta) {
		if (actor._carryBy != -1 && !(actor._carryBy & CARRY_BY_DECORS)) {
			actor._carryBy = -1;
		}
	} else if (actor._move == ControlMode::kCircle || actor._move == ControlMode::kCircle2) {
		if (actor._followedActor >= 0 && actor._followedActor < _engine->_scene->_sceneNumTracks) {
			const IVec3 &center = _engine->_scene->_sceneTracks[actor._followedActor];
			actor._delayInMillis = actor._cropLeft = getDistance2D(center, actor.posObj());
			actor._cropTop = getAngle(center, actor.posObj());
			actor._cropRight = _engine->timerRef;
		}
	}
}

void Movements::manualRealAngle(ActorStruct *actor) {
	int16 tempAngle = LBAAngles::ANGLE_0;
	if (_engine->_input->isActionActive(TwinEActionType::TurnLeft)) {
		tempAngle = LBAAngles::ANGLE_90;
	} else if (_engine->_input->isActionActive(TwinEActionType::TurnRight)) {
		tempAngle = -LBAAngles::ANGLE_90;
	}

	if (_engine->isLBA2() && !_engine->isLBA2Demo1996()) {
		const uint32 elapsed = (uint32)_engine->timerRef - actor->_manualTurnTime;
		actor->_manualTurnFraction += elapsed * actor->_manualTurnSpeed;
		actor->_manualTurnTime = _engine->timerRef;
		actor->_manualTurnSpeed = tempAngle;
		if (actor->isJumpAnimationActive(true) || actor->_workFlags.bIsRotationByAnim) {
			actor->_manualTurnFraction = 500;
		}
	} else {
		initRealAngleConst(actor->_beta, actor->_beta + tempAngle, actor->_srot, &actor->realAngle);
	}
}

void Movements::applyManualTurn(ActorStruct *actor) {
	if (_engine->isLBA2() && !_engine->isLBA2Demo1996()) {
		const uint32 elapsed = (uint32)_engine->timerRef - actor->_manualTurnTime;
		actor->_manualTurnFraction += elapsed * actor->_manualTurnSpeed;
		actor->_manualTurnTime = _engine->timerRef;
		int32 delta = actor->_manualTurnFraction / 1000;
		if (actor->_workFlags.bSKATING && delta) {
			// MOVE.CPP GetBoundAngleMove
			const int32 remaining = actor->_manualTurnSpeed > 0 ?
				ClampAngle(actor->_manualTurnEnd - actor->_beta) : -ClampAngle(actor->_beta - actor->_manualTurnEnd);
			if (ABS(delta) >= ABS(remaining)) {
				delta = remaining;
				actor->_manualTurnSpeed = 0;
			}
		}
		actor->_beta = ClampAngle(actor->_beta + delta);
		actor->_manualTurnFraction %= 1000;
	} else {
		actor->_beta = actor->realAngle.getRealAngle(_engine->timerRef);
	}
}

void Movements::setControlMode(ActorStruct &actor, ControlMode mode) {
	if (_engine->isLBA2() && mode != actor._move) {
		const bool wasDriving = actor._move == ControlMode::kBuggy || actor._move == ControlMode::kBuggyManual;
		const bool driving = mode == ControlMode::kBuggy || mode == ControlMode::kBuggyManual;
		if (&actor == _engine->_scene->_sceneHero) {
			if (wasDriving && !driving) {
				_engine->_buggy->leaveBuggy(HeroBehaviourType::kNormal);
			} else if (!wasDriving && driving) {
				_engine->_buggy->takeBuggy();
			}
		}
		if (wasDriving || actor._move == ControlMode::kManual || actor._move == ControlMode::kWagon) {
			clearRealAngle(&actor);
		}
		if (driving || wasDriving || mode == ControlMode::kWagon || actor._move == ControlMode::kWagon) {
			actor._workFlags.bMANUAL_INTER_FRAME = mode == ControlMode::kBuggyManual || mode == ControlMode::kWagon;
		}
		if (mode == ControlMode::kWagon) {
			actor._railZone = -1;
			actor._cropTop = 1;
		}
	}
	actor._move = mode;
}

void Movements::doDir(int32 actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	if (actor->_body == -1) {
		return;
	}

	if (actor->_workFlags.bIsFalling) {
		if (actor->_move == ControlMode::kManual) {
			manualRealAngle(actor);
			// TODO: _lastJoyFlag = _joyFlag;
		}
		return;
	}
	if (actor->_workFlags.bSKATING && actor->_move == ControlMode::kManual) {
		applyManualTurn(actor);
	}
	if (!actor->_flags.bSprite3D && actor->_move != ControlMode::kManual &&
		actor->_move != ControlMode::kBuggyManual && actor->_move != ControlMode::kWagon) {
		actor->_beta = actor->realAngle.getRealAngle(_engine->timerRef);
	}

	switch (actor->_move) {
	case ControlMode::kManual:
		processManualAction(actorIdx);
		break;
	case ControlMode::kFollow:
		processFollowAction(actorIdx);
		break;
	case ControlMode::kRandom:
		if (_engine->isLBA1()) {
			processRandomAction(actorIdx);
		} else if (actorIdx == _engine->_scene->_mecaPenguinIdx) {
			_engine->_animations->initAnim(AnimationTypes::kForward, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
			if (!actor->_workFlags.bANIM_MASTER_GRAVITY && (actor->brickCausesDamage() ||
				actor->_objCol != -1 || _engine->timerRef >= actor->_delayInMillis || actor->_lifePoint <= 0)) {
				actor->setLife(0);
				actor->_body = -1;
				actor->_objCol = -1;
				actor->_workFlags.bIsDead = 1;
				_engine->_collision->doImpact(0, actor->_posObj.x, actor->_posObj.y, actor->_posObj.z, OWN_ACTOR_SCENE_INDEX);
				const int32 strength = _engine->_extra->lba2MagicStrength();
				for (int32 i = 0; i < _engine->_scene->_nbObjets; ++i) {
					const ActorStruct &target = *_engine->_scene->getActor(i);
					if (target._body != -1 && getDistance3D(actor->posObj(), target.posObj()) < 2000) {
						const int32 damage = strength > target._armor ? target._armor + (strength - target._armor) * 3 : strength;
						_engine->_actor->hitObj(OWN_ACTOR_SCENE_INDEX, i, damage, actor->_beta);
					}
				}
			}
		}
		break;
	case ControlMode::kTrack:
		processTrackAction(actorIdx);
		break;
	case ControlMode::kSameXZ:
		processSameXZAction(actorIdx);
		break;
	case ControlMode::kSameXZBeta:
		if (_engine->isLBA2()) {
			processSameXZAction(actorIdx);
		}
		break;
	case ControlMode::kCircle:
	case ControlMode::kCircle2:
		if (_engine->isLBA2() && actor->_srot && actor->_followedActor >= 0 &&
			actor->_followedActor < _engine->_scene->_sceneNumTracks) {
			const IVec3 &center = _engine->_scene->_sceneTracks[actor->_followedActor];
			if (!actor->_cropRight) {
				actor->_cropRight = _engine->timerRef;
			}
			const int32 angle = ((int64)(_engine->timerRef - actor->_cropRight) * 320) / actor->_srot + actor->_cropTop;
			const IVec2 offset = _engine->_renderer->rotate(0, actor->_cropLeft, angle);
			actor->_posObj.x = center.x + offset.x;
			actor->_posObj.z = center.z + offset.y;
			actor->_beta = ClampAngle(angle + (actor->_move == ControlMode::kCircle ? LBAAngles::ANGLE_90 : LBAAngles::ANGLE_180));
		}
		break;
	/**
	 * The Actor's Track Script is stopped. Track Script execution may be started with Life Script of
	 * the Actor or other Actors (with SET_TRACK(_OBJ) command). This mode does not mean the Actor
	 * will literally not move, but rather that it's Track Script (also called Move Script) is
	 * initially stopped. The Actor may move if it is assigned a moving animation.
	 */
	case ControlMode::kWagon:
		_engine->_wagon->updateDirection(*actor);
		break;
	case ControlMode::kBuggyManual:
		_engine->_buggy->moveBuggy(actor);
		break;
	case ControlMode::kBuggy:
		_engine->_buggy->ListBuggy[0].LastTimer = _engine->timerRef;
		break;
	case ControlMode::kNoMove:
	case ControlMode::kFollow2:     // unused
	case ControlMode::kTrackAttack: // unused
		break;
	default:
		warning("Unknown control mode %d", (int)actor->_move);
		break;
	}
}

} // namespace TwinE
