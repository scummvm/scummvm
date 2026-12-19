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

#include "twine/scene/animations.h"
#include "common/util.h"
#include "twine/audio/sound.h"
#include "twine/debugger/debug_state.h"
#include "twine/parser/anim.h"
#include "twine/parser/entity.h"
#include "twine/renderer/renderer.h"
#include "twine/resources/resources.h"
#include "twine/scene/buggy.h"
#include "twine/scene/dart.h"
#include "twine/scene/wagon.h"
#include "twine/scene/collision.h"
#include "twine/scene/exterior.h"
#include "twine/scene/extra.h"
#include "twine/scene/gamestate.h"
#include "twine/scene/grid.h"
#include "twine/scene/movements.h"
#include "twine/scene/scene.h"
#include "twine/shared.h"
#include "twine/twine.h"

namespace TwinE {

static const int32 magicLevelStrengthOfHit[] = {
	MagicballStrengthType::kNoBallStrength,
	MagicballStrengthType::kYellowBallStrength,
	MagicballStrengthType::kGreenBallStrength,
	MagicballStrengthType::kRedBallStrength,
	MagicballStrengthType::kFireBallStrength,
	0};

Animations::Animations(TwinEEngine *engine) : _engine(engine) {
}

int32 Animations::searchAnim(AnimationTypes animIdx, int32 actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	const int32 bodyAnimIndex = actor->_entityDataPtr->getAnimIndex(animIdx);
	if (bodyAnimIndex != -1) {
		_currentActorAnimExtraPtr = animIdx;
	}
	return bodyAnimIndex;
}

int16 Animations::patchInterAngle(int32 deltaTime, int32 keyFrameLength, int16 newAngle1, int16 lastAngle1) const {
	const int16 lastAngle = ClampAngle(lastAngle1);
	const int16 nextAngle = ClampAngle(newAngle1);

	int16 angleDiff = nextAngle - lastAngle;

	int16 computedAngle;
	if (angleDiff) {
		if (angleDiff < -LBAAngles::ANGLE_180) {
			angleDiff += LBAAngles::ANGLE_360;
		} else if (angleDiff > LBAAngles::ANGLE_180) {
			angleDiff -= LBAAngles::ANGLE_360;
		}

		computedAngle = lastAngle + (angleDiff * deltaTime) / keyFrameLength;
	} else {
		computedAngle = lastAngle;
	}

	return ClampAngle(computedAngle);
}

int16 Animations::patchInterStep(int32 deltaTime, int32 keyFrameLength, int16 newPos, int16 lastPos) const {
	int16 distance = newPos - lastPos;

	int16 computedPos;
	if (distance) {
		computedPos = lastPos + (distance * deltaTime) / keyFrameLength;
	} else {
		computedPos = lastPos;
	}

	return computedPos;
}

bool Animations::doSetInterAnimObjet(int32 framedest, const AnimData &animData, BodyData &pBody, AnimTimerDataStruct *ptranimdest, bool global, int32 now) {
	if (!pBody.isAnimated()) {
		return false;
	}
	const KeyFrame *keyFrame = animData.getKeyframe(framedest);

	const int16 numBones = pBody.getNumBones();

	int32 numOfBonesInAnim = animData.getNumBoneframes();
	if (numOfBonesInAnim > numBones) {
		numOfBonesInAnim = numBones;
	}
	const int32 timeDest = keyFrame->length * (_engine->isLBA2Demo1996() ? kLba2DemoTickMillis : 1);

	const KeyFrame *lastKeyFramePtr = ptranimdest->ptr;
	int32 remainingFrameTime = ptranimdest->time;
	if (lastKeyFramePtr == nullptr) {
		lastKeyFramePtr = keyFrame;
		remainingFrameTime = timeDest;
	}
	const int32 time = (now == -1 ? _engine->timerRef : now) - remainingFrameTime;
	if (timeDest <= 0 || time >= timeDest) {
		ptranimdest->ptr = keyFrame;

		if (global) {
			ptranimdest->time = _engine->timerRef;

			_animStep.x = keyFrame->x;
			_animStep.y = keyFrame->y;
			_animStep.z = keyFrame->z;
			_animMasterRot = keyFrame->animMasterRot;
			_animStepAlpha = ToAngle(keyFrame->animStepAlpha);
			_animStepBeta = ToAngle(keyFrame->animStepBeta);
			_animStepGamma = ToAngle(keyFrame->animStepGamma);
		}

		copyKeyFrameToState(keyFrame, pBody, numOfBonesInAnim);

		return true;
	}

	if (global) {
		_animStep.x = keyFrame->x;
		_animStep.y = keyFrame->y;
		_animStep.z = keyFrame->z;
		_animMasterRot = keyFrame->animMasterRot;
		_animStepAlpha = (keyFrame->animStepAlpha * time) / timeDest;
		_animStepBeta = (keyFrame->animStepBeta * time) / timeDest;
		_animStepGamma = (keyFrame->animStepGamma * time) / timeDest;
	}
	if (numOfBonesInAnim <= 1) {
		return false;
	}

	int16 boneIdx = 1;
	int16 tmpNumOfPoints = MIN<int16>(lastKeyFramePtr->boneframes.size() - 1, numOfBonesInAnim - 1);
	do {
		BoneFrame *boneState = pBody.getBoneState(boneIdx);
		const BoneFrame &boneFrame = keyFrame->boneframes[boneIdx];
		const BoneFrame &lastBoneFrame = lastKeyFramePtr->boneframes[boneIdx];

		boneState->type = boneFrame.type;
		switch (boneFrame.type) {
		case BoneType::TYPE_ROTATE:
			boneState->x = patchInterAngle(time, timeDest, boneFrame.x, lastBoneFrame.x);
			boneState->y = patchInterAngle(time, timeDest, boneFrame.y, lastBoneFrame.y);
			boneState->z = patchInterAngle(time, timeDest, boneFrame.z, lastBoneFrame.z);
			break;
		case BoneType::TYPE_TRANSLATE:
		case BoneType::TYPE_ZOOM:
			boneState->x = patchInterStep(time, timeDest, boneFrame.x, lastBoneFrame.x);
			boneState->y = patchInterStep(time, timeDest, boneFrame.y, lastBoneFrame.y);
			boneState->z = patchInterStep(time, timeDest, boneFrame.z, lastBoneFrame.z);
			break;
		default:
			error("Unsupported animation rotation mode %d", boneFrame.type);
		}

		++boneIdx;
	} while (--tmpNumOfPoints);

	return false;
}

void Animations::setAnimObjet(int32 keyframeIdx, const AnimData &animData, BodyData &bodyData, AnimTimerDataStruct *animTimerDataPtr) {
	if (!bodyData.isAnimated()) {
		return;
	}

	const int32 numOfKeyframeInAnim = animData.getKeyframes().size();
	if (keyframeIdx < 0 || keyframeIdx >= numOfKeyframeInAnim) {
		return;
	}

	const KeyFrame *keyFrame = animData.getKeyframe(keyframeIdx);

	_animStep.x = keyFrame->x;
	_animStep.y = keyFrame->y;
	_animStep.z = keyFrame->z;

	_animMasterRot = keyFrame->animMasterRot;
	_animStepBeta = ToAngle(keyFrame->animStepBeta);

	animTimerDataPtr->ptr = animData.getKeyframe(keyframeIdx);
	animTimerDataPtr->time = _engine->timerRef;

	const int16 numBones = bodyData.getNumBones();

	int16 numOfBonesInAnim = animData.getNumBoneframes();
	if (numOfBonesInAnim > numBones) {
		numOfBonesInAnim = numBones;
	}

	copyKeyFrameToState(keyFrame, bodyData, numOfBonesInAnim);
}

void Animations::stockInterAnim(const BodyData &bodyData, AnimTimerDataStruct *animTimerDataPtr) {
	if (!bodyData.isAnimated()) {
		return;
	}

	if (_animKeyframeBufIdx >= ARRAYSIZE(_animKeyframeBuf)) {
		_animKeyframeBufIdx = 0;
	}
	animTimerDataPtr->time = _engine->timerRef;
	KeyFrame *keyframe = &_animKeyframeBuf[_animKeyframeBufIdx++];
	animTimerDataPtr->ptr = keyframe;
	copyStateToKeyFrame(keyframe, bodyData);
}

void Animations::copyStateToKeyFrame(KeyFrame *keyframe, const BodyData &bodyData) const {
	const int32 numBones = bodyData.getNumBones();
	keyframe->boneframes.clear();
	keyframe->boneframes.reserve(numBones);
	for (int32 i = 0; i < numBones; ++i) {
		const BoneFrame *boneState = bodyData.getBoneState(i);
		keyframe->boneframes.push_back(*boneState);
	}
}

void Animations::copyKeyFrameToState(const KeyFrame *keyframe, BodyData &bodyData, int32 numBones) const {
	for (int32 i = 0; i < numBones; ++i) {
		BoneFrame *boneState = bodyData.getBoneState(i);
		*boneState = keyframe->boneframes[i];
	}
}

bool Animations::setInterDepObjet(int32 keyframeIdx, const AnimData &animData, AnimTimerDataStruct *animTimerDataPtr) {
	const KeyFrame *keyFrame = animData.getKeyframe(keyframeIdx);
	const int32 timeDest = keyFrame->length * (_engine->isLBA2Demo1996() ? kLba2DemoTickMillis : 1);

	int32 remainingFrameTime = animTimerDataPtr->time;
	if (animTimerDataPtr->ptr == nullptr) {
		remainingFrameTime = timeDest;
	}

	const int32 time = _engine->timerRef - remainingFrameTime;

	_animMasterRot = keyFrame->animMasterRot;

	if (timeDest <= 0 || time >= timeDest) {
		_animStep.x = keyFrame->x;
		_animStep.y = keyFrame->y;
		_animStep.z = keyFrame->z;
		_animStepAlpha = ToAngle(keyFrame->animStepAlpha);
		_animStepBeta = ToAngle(keyFrame->animStepBeta);
		_animStepGamma = ToAngle(keyFrame->animStepGamma);
		animTimerDataPtr->ptr = animData.getKeyframe(keyframeIdx);
		animTimerDataPtr->time = _engine->timerRef;
		return true; // finished animation
	}

	_animStep.x = (keyFrame->x * time) / timeDest;
	_animStep.y = (keyFrame->y * time) / timeDest;
	_animStep.z = (keyFrame->z * time) / timeDest;
	_animStepAlpha = ToAngle((keyFrame->animStepAlpha * time) / timeDest);
	_animStepBeta = ToAngle((keyFrame->animStepBeta * time) / timeDest);
	_animStepGamma = ToAngle((keyFrame->animStepGamma * time) / timeDest);

	return false;
}

void Animations::processAnimActions(int32 actorIdx, bool animationRestarted) { // GereAnimAction
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	if (actor->_entityDataPtr == nullptr || actor->_ptrAnimAction == AnimationTypes::kAnimNone) {
		return;
	}

	const Common::Array<EntityAnim::Action> *actions = actor->_entityDataPtr->getActions(actor->_ptrAnimAction);
	if (actions == nullptr) {
		return;
	}
	const int32 actionFrame = animationRestarted ? 0 : actor->_frame;
	int32 spawnedProjectile = -1;
	ExtraListStruct *lastProjectile = nullptr;
	for (const EntityAnim::Action &action : *actions) {
		if (spawnedProjectile != -1) {
			lastProjectile = &_engine->_extra->_extraList[spawnedProjectile];
			spawnedProjectile = -1;
		}
		debugC(1, TwinE::kDebugAnimation, "Execute animation action %d for actor %d", (int)action.type, actorIdx);
		switch (action.type) {
		case ActionType::ACTION_HITTING:
			if (action.animFrame - 1 == actor->_frame) {
				actor->_hitForce = action.strength;
				actor->_workFlags.bIsHitting = 1;
			}
			break;
		case ActionType::ACTION_SUPER_HIT:
			if (_engine->isLBA2() && action.animFrame == actionFrame && !actor->_workFlags.bWAIT_SUPER_HIT) {
				const IVec2 offset = _engine->_renderer->rotate(action.superHitX, action.superHitZ, actor->_beta);
				actor->_superHitPosition = actor->posObj() + IVec3(offset.x, action.superHitY, offset.y);
				actor->SizeSHit = action.sizeSuperHit;
				actor->_hitForce = action.strength;
				actor->_workFlags.bIsDoingSuperHit = 1;
				debugC(3, kDebugAnimation, "Actor %d starts super hit at frame %d", actorIdx, actionFrame);
			}
			break;
		case ActionType::ACTION_SAMPLE:
			if (action.animFrame == actor->_frame) {
				_engine->_sound->mixSample3D(action.sampleIndex, 0x1000, 1, actor->posObj(), actorIdx);
			}
			break;
		case ActionType::ACTION_SAMPLE_MAGIC:
			if (_engine->isLBA2() && action.animFrame == actionFrame) {
				const int32 sample = _engine->_gameState->_magicLevelIdx == 4 ? Samples::Lba2FireMagicBall : Samples::Lba2MagicBall;
				debugC(3, kDebugAnimation, "Actor %d magic ball sample %d", actorIdx, sample);
				_engine->_sound->mixSample3D(sample, 0x1000, 1, actor->posObj(), actorIdx);
			}
			break;
		case ActionType::ACTION_SAMPLE_FREQ:
			if (action.animFrame == actor->_frame) {
				const uint16 pitchBend = 0x1000 + _engine->getRandomNumber(action.frequency) - (action.frequency / 2);
				_engine->_sound->mixSample3D(action.sampleIndex, pitchBend, 1, actor->posObj(), actorIdx);
			}
			break;
		case ActionType::ACTION_THROW_EXTRA_BONUS:
			if (action.animFrame == actor->_frame) {
				spawnedProjectile = _engine->_extra->throwExtra(actorIdx, actor->_posObj.x, actor->_posObj.y + action.yHeight, actor->_posObj.z, action.spriteIndex, action.xAngle, actor->_beta + action.yAngle, action.xRotPoint, action.extraAngle, action.strength);
			}
			break;
		case ActionType::ACTION_THROW_MAGIC_BALL:
			if (_engine->_gameState->_magicBall == -1 && action.animFrame == actor->_frame) {
				_engine->_extra->addExtraThrowMagicball(actor->_posObj.x, actor->_posObj.y + action.yHeight, actor->_posObj.z, action.xAngle, actor->_beta + action.yAngle, action.xRotPoint, action.extraAngle);
				spawnedProjectile = _engine->_gameState->_magicBall;
			}
			break;
		case ActionType::ACTION_SAMPLE_REPEAT:
			if (action.animFrame == actor->_frame) {
				if (_engine->isLBA2()) {
					_engine->_sound->_parmSampleDecalage = action.decal;
					_engine->_sound->_parmSampleVolume = action.sampleVolume;
					_engine->_sound->_parmSampleFrequence = action.frequency;
				}
				_engine->_sound->mixSample3D(action.sampleIndex, 0x1000, action.repeat, actor->posObj(), actorIdx);
			}
			break;
		case ActionType::ACTION_THROW_DART:
			if (_engine->isLBA2() && action.animFrame == actor->_frame) {
				const IVec3 position = actor->posObj() + IVec3(0, action.distanceY, 0);
				_engine->_dart->throwDart(position, action.xAngle, actor->_beta, action.speed, (uint8)action.weight);
			}
			break;
		case ActionType::ACTION_NEW_SAMPLE:
			if (action.animFrame == actor->_frame) {
				_engine->_sound->_parmSampleDecalage = action.decal;
				_engine->_sound->_parmSampleVolume = action.sampleVolume;
				_engine->_sound->_parmSampleFrequence = action.frequency;
				_engine->_sound->mixSample3D(action.sampleIndex, 0x1000, 1, actor->posObj(), actorIdx);
			}
			break;
		case ActionType::ACTION_THROW_SEARCH:
			if (action.animFrame == actor->_frame) {
				spawnedProjectile = _engine->_extra->addExtraAiming(actorIdx, actor->_posObj.x, actor->_posObj.y + action.yHeight, actor->_posObj.z, action.spriteIndex, action.targetActor, action.finalAngle, action.strength);
			}
			break;
		case ActionType::ACTION_THROW_ALPHA:
			if (action.animFrame == actor->_frame) {
				spawnedProjectile = _engine->_extra->throwExtra(actorIdx, actor->_posObj.x, actor->_posObj.y + action.yHeight, actor->_posObj.z, action.spriteIndex, action.xAngle, actor->_beta + action.yAngle, action.xRotPoint, action.extraAngle, action.strength);
			}
			break;
		case ActionType::ACTION_SAMPLE_STOP:
			if (action.animFrame == actor->_frame) {
				_engine->_sound->stopSample(action.sampleIndex);
			}
			break;
		case ActionType::ACTION_LEFT_STEP:
		case ActionType::ACTION_RIGHT_STEP:
			if (action.animFrame == actor->_frame) {
				const int surface = actor->_brickSound & 0x0F;
				const bool right = action.type == ActionType::ACTION_RIGHT_STEP;
				int base = right ? Samples::WalkFloorRightBegin : Samples::WalkFloorBegin;
				if (_engine->isLBA2()) {
					if (surface == 0) {
						break;
					}
					base = (_engine->_scene->isOutsideScene() ? 30 : 60) + (right ? 15 : 0);
				} else if ((actor->_brickSound & 0xF0U) == 0xF0U) {
					break;
				}
				const uint16 pitchBend = 0x1000 + _engine->getRandomNumber(1000) - 500;
				debugC(3, kDebugAnimation, "Actor %d footstep sample %d", actorIdx, base + surface);
				_engine->_sound->mixSample3D(base + surface, pitchBend, 1, actor->posObj(), actorIdx);
			}
			break;
		case ActionType::ACTION_HERO_HITTING:
			if (action.animFrame - 1 == actor->_frame) {
				actor->_hitForce = magicLevelStrengthOfHit[_engine->_gameState->_magicLevelIdx];
				actor->_workFlags.bIsHitting = 1;
			}
			break;
		case ActionType::ACTION_THROW_3D:
			if (action.animFrame == actor->_frame) {
				const IVec2 &destPos = _engine->_renderer->rotate(action.distanceX, action.distanceZ, actor->_beta);

				const int32 throwX = destPos.x + actor->_posObj.x;
				const int32 throwY = action.distanceY + actor->_posObj.y;
				const int32 throwZ = destPos.y + actor->_posObj.z;

				spawnedProjectile = _engine->_extra->throwExtra(actorIdx, throwX, throwY, throwZ, action.spriteIndex,
				                               action.xAngle, action.yAngle + actor->_beta, action.xRotPoint, action.extraAngle, action.strength);
			}
			break;
		case ActionType::ACTION_THROW_3D_ALPHA:
			if (action.animFrame == actor->_frame) {
				const int32 distance = getDistance2D(actor->posObj(), _engine->_scene->_sceneHero->posObj());
				const int32 newAngle = _engine->_movements->getAngle(actor->_posObj.y, 0, _engine->_scene->_sceneHero->_posObj.y, distance);

				const IVec2 &destPos = _engine->_renderer->rotate(action.distanceX, action.distanceZ, actor->_beta);

				const int32 throwX = destPos.x + actor->_posObj.x;
				const int32 throwY = action.distanceY + actor->_posObj.y;
				const int32 throwZ = destPos.y + actor->_posObj.z;

				spawnedProjectile = _engine->_extra->throwExtra(actorIdx, throwX, throwY, throwZ, action.spriteIndex,
				                               action.xAngle + newAngle, action.yAngle + actor->_beta, action.xRotPoint, action.extraAngle, action.strength);
			}
			break;
		case ActionType::ACTION_THROW_3D_SEARCH:
			if (action.animFrame == actor->_frame) {
				const IVec2 &destPos = _engine->_renderer->rotate(action.distanceX, action.distanceZ, actor->_beta);
				const int32 x = actor->_posObj.x + destPos.x;
				const int32 y = actor->_posObj.y + action.distanceY;
				const int32 z = actor->_posObj.z + destPos.y;
				spawnedProjectile = _engine->_extra->addExtraAiming(actorIdx, x, y, z, action.spriteIndex,
				                                action.targetActor, action.finalAngle, action.strength);
			}
			break;
		case ActionType::ACTION_THROW_3D_MAGIC:
			if (_engine->_gameState->_magicBall == -1 && action.animFrame == actor->_frame) {
				const IVec2 &destPos = _engine->_renderer->rotate(action.distanceX, action.distanceZ, actor->_beta);
				const int32 x = actor->_posObj.x + destPos.x;
				const int32 y = actor->_posObj.y + action.distanceY;
				const int32 z = actor->_posObj.z + destPos.y;
				_engine->_extra->addExtraThrowMagicball(x, y, z, action.xAngle, actor->_beta, action.yAngle, action.finalAngle);
				spawnedProjectile = _engine->_gameState->_magicBall;
			}
			break;
		case ActionType::ACTION_THROW_3D_CONQUE:
			if (_engine->isLBA2() && action.animFrame == actor->_frame) {
				const IVec2 &destPos = _engine->_renderer->rotate(action.distanceX, action.distanceZ, actor->_beta);
				const int32 x = actor->_posObj.x + destPos.x;
				const int32 y = actor->_posObj.y + action.distanceY;
				const int32 z = actor->_posObj.z + destPos.y;
				_engine->_extra->throwConque(actor, x, y, z, (int16)action.spriteIndex);
			}
			break;
		case ActionType::ACTION_THROW_OBJ_3D:
			if (_engine->isLBA2() && action.animFrame == actionFrame) {
				const IVec2 offset = _engine->_renderer->rotate(action.distanceX, action.distanceZ, actor->_beta);
				const IVec3 position = actor->posObj() + IVec3(offset.x, action.distanceY, offset.y);
				spawnedProjectile = _engine->_extra->throwExtraModel(actorIdx, position, action.spriteIndex,
					action.xAngle, actor->_beta + action.yAngle, action.xRotPoint, -1, action.extraAngle, action.strength);
			}
			break;
		case ActionType::ACTION_THROW_MAGIC_EXTRA:
			if (_engine->isLBA2() && action.animFrame == actionFrame) {
				const int32 level = _engine->_gameState->_magicLevelIdx;
				const int32 sprite = action.spriteIndex + MAX(0, level - 1);
				const int32 alpha = action.xAngle - _engine->_buggy->ListBuggy[0].Alpha;
				spawnedProjectile = _engine->_extra->throwExtra(actorIdx, action.pointIndex, 0, 0, sprite,
					alpha, actor->_beta, action.speed, (uint8)action.weight, _engine->_extra->lba2MagicStrength());
				_engine->_buggy->ListBuggy[0].Alpha = 0;
				if (spawnedProjectile != -1) {
					if (actor->_pendingProjectile != -1) {
						_engine->_extra->_extraList[actor->_pendingProjectile].sprite = -1;
					}
					_engine->_extra->_extraList[spawnedProjectile].type |= ExtraType::WAIT_MODEL_POINT;
					actor->_pendingProjectile = spawnedProjectile;
					actor->_workFlags.bWAIT_COORD = 1;
				}
			}
			break;
		case ActionType::ACTION_THROW_FOUDRE:
			if (_engine->isLBA2() && action.animFrame == actionFrame) {
				_engine->_extra->throwLightning(actorIdx);
				_engine->_gameState->_magicPoint = 0;
			}
			break;
		case ActionType::ACTION_IMPACT_3D:
			if (_engine->isLBA2() && action.animFrame == actor->_frame) {
				const IVec2 &destPos = _engine->_renderer->rotate(action.distanceX, action.distanceZ, actor->_beta);
				const int32 x = actor->_posObj.x + destPos.x;
				const int32 y = actor->_posObj.y + action.distanceY;
				const int32 z = actor->_posObj.z + destPos.y;
				_engine->_collision->doImpact(action.spriteIndex, x, y, z, actorIdx);
			}
			break;
		case ActionType::ACTION_IMPACT:
			if (_engine->isLBA2() && lastProjectile && !(lastProjectile->type & ExtraType::SCRIPTED_IMPACT)) {
				lastProjectile->type |= ExtraType::IMPACT | ExtraType::SCRIPTED_IMPACT;
				lastProjectile->impact = action.strength;
			}
			break;
		case ActionType::ACTION_RENVOIE:
			if (_engine->isLBA2() && action.animFrame == actionFrame) {
				actor->_workFlags.bOK_RENVOIE = 1;
			}
			break;
		case ActionType::ACTION_RENVOYABLE:
			if (_engine->isLBA2() && lastProjectile && !(lastProjectile->type & ExtraType::REFLECTABLE)) {
				lastProjectile->type |= ExtraType::REFLECTABLE;
				lastProjectile->reflectedStrength = action.strength;
			}
			break;
		case ActionType::ACTION_TRANSPARENT:
			if (_engine->isLBA2() && lastProjectile) {
				lastProjectile->type |= ExtraType::TRANSLUCENT;
			}
			break;
		case ActionType::ACTION_SCALE:
			if (_engine->isLBA2() && lastProjectile && lastProjectile->scale == 0) {
				lastProjectile->scale = action.scale;
			}
			break;
		case ActionType::ACTION_SHIELD:
			if (_engine->isLBA2() && actor->_frame >= action.animFrame && actor->_frame <= action.lastAnimFrame) {
				actor->_workFlags.bIsBlinking = 1;
			}
			break;
		case ActionType::ACTION_LEFT_JUMP:
		case ActionType::ACTION_RIGHT_JUMP:
			// These actions use the loop frame when the animation restarts.
			if (_engine->isLBA2() && action.animFrame == actor->_frame) {
				actor->_workFlags.bLEFT_JUMP = action.type == ActionType::ACTION_LEFT_JUMP;
				actor->_workFlags.bRIGHT_JUMP = action.type == ActionType::ACTION_RIGHT_JUMP;
			}
			break;
		case ActionType::ACTION_FLOW_3D:
			if (_engine->isLBA2() && actor->_frame == action.animFrame) {
				const IVec2 offset = _engine->_renderer->rotate(action.distanceX, action.distanceZ, actor->_beta);
				const IVec3 pos = actor->posObj() + IVec3(offset.x, action.distanceY, offset.y);
				_engine->_extra->createPixelFlow(pos, actor->_beta, action.spriteIndex);
			}
			break;
		case ActionType::ACTION_ZV:
		case ActionType::ACTION_ZV_ANIMIT:
			if (_engine->isLBA2() && actor->_body >= 0 && action.animFrame == actionFrame) {
				if (action.type == ActionType::ACTION_ZV) {
					actor->_boundingBox = action.bbox;
				} else {
					_engine->_actor->initBodyBoundingBox(*actor);
				}
				const BoundingBox &box = actor->_boundingBox;
				debugC(3, kDebugAnimation, "Actor %d collision box at animation frame %d: (%d, %d, %d) to (%d, %d, %d)",
					actorIdx, action.animFrame, box.mins.x, box.mins.y, box.mins.z, box.maxs.x, box.maxs.y, box.maxs.z);
			}
			break;
		default:
			break;
		}
	}
}

bool Animations::initAnim(AnimationTypes genNewAnim, AnimType flag, AnimationTypes genNextAnim, int32 actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);
	if (actor->_body == -1) {
		return false;
	}

	if (actor->_flags.bSprite3D) {
		return false;
	}

	if (genNewAnim == actor->_genAnim && actor->_anim != -1) {
		return true;
	}

	if (genNextAnim == AnimationTypes::kNoAnim && actor->_flagAnim != AnimType::kAnimationAllThen) {
		genNextAnim = actor->_genAnim;
	}

	int32 newanim = searchAnim(genNewAnim, actorIdx);

	if (newanim == -1) {
		newanim = searchAnim(AnimationTypes::kStanding, actorIdx);
		if (newanim == -1) {
			error("Could not find anim index for 'standing' (actor %i)", actorIdx);
		}
	}

	if (flag != AnimType::kAnimationSet && actor->_flagAnim == AnimType::kAnimationAllThen) {
		actor->_nextGenAnim = genNewAnim;
		return false;
	}

	if (flag == AnimType::kAnimationInsert) {
		flag = AnimType::kAnimationAllThen;

		genNextAnim = actor->_genAnim;

		if (genNextAnim == AnimationTypes::kThrowBall || genNextAnim == AnimationTypes::kFall || genNextAnim == AnimationTypes::kLanding || genNextAnim == AnimationTypes::kLandingHit) {
			genNextAnim = AnimationTypes::kStanding;
		}
	}

	if (flag == AnimType::kAnimationSet) {
		flag = AnimType::kAnimationAllThen;
	}

	BodyData &bodyData = actor->_entityDataPtr->getBody(actor->_body);
	if (actor->_anim == -1) {
		// if no previous animation
		setAnimObjet(0, _engine->_resources->_animData[newanim], bodyData, &bodyData._animTimerData);
	} else {
		// interpolation between animations
		stockInterAnim(bodyData, &bodyData._animTimerData);
	}

	actor->_anim = newanim;
	actor->_genAnim = genNewAnim;
	actor->_nextGenAnim = genNextAnim;
	actor->_ptrAnimAction = _currentActorAnimExtraPtr;

	actor->_flagAnim = flag;
	actor->_frame = 0;

	actor->_workFlags.bIsHitting = 0;
	actor->_workFlags.bAnimEnded = 0;
	actor->_workFlags.bAnimNewFrame = 1;
	if (_engine->isLBA2()) {
		actor->_workFlags.bIsBlinking = 0;
		actor->_workFlags.bIsDoingSuperHit = 0;
		actor->_workFlags.bWAIT_SUPER_HIT = 0;
		actor->_workFlags.bOK_RENVOIE = 0;
		actor->_workFlags.bLEFT_JUMP = 0;
		actor->_workFlags.bRIGHT_JUMP = 0;
	}

	processAnimActions(actorIdx);

	actor->_animStepBeta = LBAAngles::ANGLE_0;
	actor->_animStep = IVec3();

	debugC(1, TwinE::kDebugAnimation, "Change animation for actor %d to %d", actorIdx, newanim);

	return true;
}

// MOVE.CPP ChangeSpeedBoundAngleMove and AdjustSpeedAngle
void Animations::setSkateAngle(ActorStruct &hero, int32 beta) {
	if (_genAnimSkate == AnimationTypes::kSlideBack) {
		beta = ClampAngle(beta + LBAAngles::ANGLE_180);
	}
	hero._manualTurnFraction += ((uint32)_engine->timerRef - hero._manualTurnTime) * hero._manualTurnSpeed;
	hero._manualTurnTime = _engine->timerRef;
	hero._manualTurnEnd = beta;
	const int32 diff = beta - hero._beta;
	hero._manualTurnSpeed = diff < 0 ? -hero._srot : hero._srot;
	if (diff == 0) {
		hero._manualTurnSpeed = 0;
	} else if (ABS(diff) >= LBAAngles::ANGLE_180) {
		hero._manualTurnSpeed = -hero._manualTurnSpeed;
	}
}

void Animations::initSkating(ActorStruct &hero) {
	if (hero._workFlags.bSKATING) {
		return;
	}
	const int32 beta = _engine->_grid->exterior().getSkateBeta(_engine, hero._oldPos, hero._processActor);
	_genAnimSkate = ABS(NormalizeAngle(hero._beta - beta)) > LBAAngles::ANGLE_90 ? AnimationTypes::kSlideBack : AnimationTypes::kSlide;
	initAnim(_genAnimSkate, AnimType::kAnimationSet, AnimationTypes::kStanding, OWN_ACTOR_SCENE_INDEX);
	hero._workFlags.bSKATING = 1;
	_engine->_scene->_startYFalling = 0;
	_timerSkating = _engine->timerRef + 500;
	hero._manualTurnFraction = 500;
	hero._manualTurnTime = _engine->timerRef;
	setSkateAngle(hero, beta);
}

void Animations::cancelSkating(ActorStruct &hero) {
	initAnim(AnimationTypes::kStanding, AnimType::kAnimationTypeRepeat, AnimationTypes::kStanding, OWN_ACTOR_SCENE_INDEX);
	hero._workFlags.bSKATING = 0;
}

void Animations::doAnim(int32 actorIdx) {
	ActorStruct *actor = _engine->_scene->getActor(actorIdx);

	if (IS_HERO(actorIdx)) {
		_engine->_scene->_heroOutX = false;
		_engine->_scene->_heroOutZ = false;
	}
	if (actor->_body == -1) {
		return;
	}

	const IVec3 &oldPos = actor->_oldPos;

	IVec3 &processActor = actor->_processActor;
	const bool lba2 = _engine->isLBA2() && !_engine->isLBA2Demo1996();
	if (actor->_flags.bSprite3D) {
		if (actor->_hitForce) {
			actor->_workFlags.bIsHitting = 1;
		}

		processActor = actor->posObj();

		if (_engine->isLBA2() && actor->_flags.bHasSpriteAnim3D && actor->SizeSHit > 0) {
			int32 newsprite = actor->_sprite;
			if (actor->A3DS.Fin >= actor->A3DS.Deb) {
				const int32 totalTime = ((actor->A3DS.Fin - actor->A3DS.Deb + 1) * 1000) / actor->SizeSHit;
				if (totalTime > 0) {
					newsprite = boundRuleThree(actor->A3DS.Deb, actor->A3DS.Fin + 1, totalTime, _engine->timerRef - actor->_anim3dsStartTime);
					if (newsprite > actor->A3DS.Fin) {
						newsprite = actor->A3DS.Deb;
						actor->_anim3dsStartTime = _engine->timerRef;
					}
				}
			} else {
				const int32 totalTime = ((actor->A3DS.Deb - actor->A3DS.Fin + 1) * 1000) / actor->SizeSHit;
				if (totalTime > 0) {
					newsprite = boundRuleThree(actor->A3DS.Deb, actor->A3DS.Fin - 1, totalTime, _engine->timerRef - actor->_anim3dsStartTime);
					if (newsprite < actor->A3DS.Fin) {
						newsprite = actor->A3DS.Deb;
						actor->_anim3dsStartTime = _engine->timerRef;
					}
				}
			}
			if (newsprite != actor->_sprite) {
				_engine->_actor->initSprite(newsprite, actorIdx);
			}
		}

		if (!actor->_workFlags.bIsFalling) {
			if (actor->_srot) {
				int32 xAxisRotation;
				if (lba2) {
					const uint32 now = _engine->timerRef;
					const int64 travelled = (int64)(now - actor->_spriteMoveTime) * actor->_spriteMoveSpeed + actor->_spriteMoveFraction;
					actor->_spriteMoveTime = now;
					actor->_spriteMoveFraction = travelled % 1000;
					xAxisRotation = travelled / 1000;
				} else {
					xAxisRotation = actor->realAngle.getRealValueFromTime(_engine->timerRef);
				}
				if (!lba2 && !xAxisRotation) {
					if (actor->realAngle.endValue > 0) {
						xAxisRotation = 1;
					} else {
						xAxisRotation = -1;
					}
				}

				const IVec2 xRotPos = _engine->_renderer->rotate(xAxisRotation, 0, actor->_spriteActorRotation);

				processActor.y = actor->_posObj.y - xRotPos.y;

				const IVec2 destPos = _engine->_renderer->rotate(0, xRotPos.x, actor->_beta);

				processActor.x = actor->_posObj.x + destPos.x;
				processActor.z = actor->_posObj.z + destPos.y;

				if (!lba2) {
					_engine->_movements->initRealValue(LBAAngles::ANGLE_0, actor->_srot, LBAAngles::ANGLE_17, &actor->realAngle);
				}

				if (actor->_workFlags.bIsSpriteMoving) {
					if (actor->_doorWidth) { // open door
						if (getDistance2D(processActor.x, processActor.z, actor->_animStep.x, actor->_animStep.z) >= actor->_doorWidth) {
							if (actor->_beta == LBAAngles::ANGLE_0) { // down
								processActor.z = actor->_animStep.z + actor->_doorWidth;
							} else if (actor->_beta == LBAAngles::ANGLE_90) { // right
								processActor.x = actor->_animStep.x + actor->_doorWidth;
							} else if (actor->_beta == LBAAngles::ANGLE_180) { // up
								processActor.z = actor->_animStep.z - actor->_doorWidth;
							} else if (actor->_beta == LBAAngles::ANGLE_270) { // left
								processActor.x = actor->_animStep.x - actor->_doorWidth;
							}

							actor->_workFlags.bIsSpriteMoving = 0;
							actor->_srot = 0;
						}
					} else { // close door
						bool updatePos = false;

						if (actor->_beta == LBAAngles::ANGLE_0) { // down
							if (processActor.z <= actor->_animStep.z) {
								updatePos = true;
							}
						} else if (actor->_beta == LBAAngles::ANGLE_90) { // right
							if (processActor.x <= actor->_animStep.x) {
								updatePos = true;
							}
						} else if (actor->_beta == LBAAngles::ANGLE_180) { // up
							if (processActor.z >= actor->_animStep.z) {
								updatePos = true;
							}
						} else if (actor->_beta == LBAAngles::ANGLE_270) { // left
							if (processActor.x >= actor->_animStep.x) {
								updatePos = true;
							}
						}

						if (updatePos) {
							processActor = actor->_animStep;

							actor->_workFlags.bIsSpriteMoving = 0;
							actor->_srot = 0;
						}
					}
				}
			}

			if (actor->_flags.bCanBePushed) {
				processActor += actor->_animStep;

				if (actor->_flags.bUseMiniZv) {
					processActor.x = ((processActor.x / (SIZE_BRICK_XZ / 4)) * (SIZE_BRICK_XZ / 4));
					processActor.z = ((processActor.z / (SIZE_BRICK_XZ / 4)) * (SIZE_BRICK_XZ / 4));
				}

				actor->_animStep = IVec3();
			}
		}
	} else { // 3D actor
		if (actor->_anim != -1) {
			const AnimData &animData = _engine->_resources->_animData[actor->_anim];

			bool keyFramePassed = false;
			BodyData &bodyData = actor->_entityDataPtr->getBody(actor->_body);
			if (bodyData.isAnimated()) {
				keyFramePassed = setInterDepObjet(actor->_frame, animData, &bodyData._animTimerData);
			}

			actor->_workFlags.bIsRotationByAnim = _engine->isLBA2() ? (_animMasterRot & 1) != 0 : _animMasterRot != 0;
			if (_engine->isLBA2()) {
				actor->_workFlags.bANIM_MASTER_GRAVITY = (_animMasterRot & 2) != 0;
			}

			actor->_beta = ClampAngle(actor->_beta + _animStepBeta - actor->_animStepBeta);
			actor->_animStepBeta = _animStepBeta;

			if (_engine->isLBA2()) {
				const IVec3 step = _animStep - actor->_animStep;
				const IVec2 delta = _engine->_renderer->rotate(step.x, step.z, actor->_beta);
				processActor = actor->posObj() + IVec3(delta.x, step.y, delta.y);
			} else {
				const IVec2 delta = _engine->_renderer->rotate(_animStep.x, _animStep.z, actor->_beta);
				_animStep.x = delta.x;
				_animStep.z = delta.y;
				processActor = actor->posObj() + _animStep - actor->_animStep;
			}

			actor->_animStep = _animStep;

			actor->_workFlags.bAnimEnded = 0;
			actor->_workFlags.bAnimNewFrame = 0;

			if (keyFramePassed) {
				actor->_frame++;
				actor->_workFlags.bAnimNewFrame = 1;
				if (_engine->isLBA2()) {
					actor->_workFlags.bIsBlinking = 0;
				}

				// if actor have animation actions to process
				processAnimActions(actorIdx);

				int16 numKeyframe = actor->_frame;
				if (numKeyframe == (int16)animData.getNbFramesAnim()) {
					actor->_workFlags.bIsHitting = 0;
					if (_engine->isLBA2()) {
						actor->_workFlags.bIsDoingSuperHit = 0;
						actor->_workFlags.bWAIT_SUPER_HIT = 0;
						actor->_workFlags.bOK_RENVOIE = 0;
						actor->_workFlags.bLEFT_JUMP = 0;
						actor->_workFlags.bRIGHT_JUMP = 0;
					}

					if (actor->_flagAnim == AnimType::kAnimationTypeRepeat) {
						actor->_frame = animData.getLoopFrame();
					} else {
						actor->_genAnim = actor->_nextGenAnim;
						actor->_anim = searchAnim(actor->_genAnim, actorIdx);

						if (actor->_anim == -1) {
							actor->_anim = searchAnim(AnimationTypes::kStanding, actorIdx);
							actor->_genAnim = AnimationTypes::kStanding;
						}

						actor->_ptrAnimAction = _currentActorAnimExtraPtr;

						actor->_flagAnim = AnimType::kAnimationTypeRepeat;
						actor->_frame = 0;
						actor->_hitForce = 0;
					}

					processAnimActions(actorIdx, true);

					actor->_workFlags.bAnimEnded = 1;
				}

				actor->_animStepBeta = LBAAngles::ANGLE_0;

				actor->_animStep = IVec3();
			}
		}
	}

	if (_engine->isLBA2() && actor->_move == ControlMode::kBuggyManual) {
		_engine->_buggy->doAnimBuggy(*actor, processActor);
	} else if (_engine->isLBA2() && actor->_move == ControlMode::kWagon) {
		_engine->_wagon->move(*actor, processActor);
	}
	Collision* collision = _engine->_collision;
	const int32 oldCarryBy = actor->_carryBy;
	const bool oldAnimMasterGravity = actor->_workFlags.bANIM_MASTER_GRAVITY;
	// classic CheckCarryBy - actor carrier vs decor carrier (CARRY_BY_DECORS)
	if (actor->_carryBy != -1) {
		if (actor->_carryBy & CARRY_BY_DECORS) {
			_engine->_grid->exterior().checkCarryByDecor(_engine, *actor, processActor);
		} else {
			const ActorStruct *standOnActor = _engine->_scene->getActor(actor->_carryBy);
			processActor -= standOnActor->_oldPos;
			processActor += standOnActor->posObj();

			if (!collision->checkZvOnZv(actorIdx, actor->_carryBy)) {
				actor->_carryBy = -1; // no longer standing on other actor
			}
		}
	}

	// actor falling Y speed
	if (actor->_workFlags.bIsFalling) {
		processActor = oldPos;
		processActor.y += _engine->_stepFalling; // add step to fall
	}

	if (_engine->isLBA2() && IS_HERO(actorIdx) && actor->_genAnim == AnimationTypes::kTopLadder && _engine->_scene->_flagClimbing) {
		processActor.y = MIN<int32>(processActor.y, actor->_cropBottom);
	}
	if (_engine->isLBA2() && actor->_flags.bCanDrown) {
		const int code = _engine->_grid->lba2FloorCode(*actor, processActor) >> 4;
		if (code >= kLba2ConveyorWest && code <= kLba2ConveyorSouth) {
			static const IVec2 directions[] = {IVec2(-1, 0), IVec2(1, 0), IVec2(0, -1), IVec2(0, 1)};
			static const int angles[] = {LBAAngles::ANGLE_270, LBAAngles::ANGLE_90, LBAAngles::ANGLE_180, LBAAngles::ANGLE_0};
			const int index = code - kLba2ConveyorWest;
			const int step = 640 * _engine->timerTick() / 1000;
			processActor.x += directions[index].x * step;
			processActor.z += directions[index].y * step;
			if (actor->_flags.bSprite3D) {
				actor->_beta = angles[index];
			}
			if (!_engine->isLBA2Demo1996() && !_engine->_sound->isSamplePlaying(Samples::Lba2Conveyor)) {
				_engine->_sound->mixSample(Samples::Lba2Conveyor, 0x1000, 1, 80 * 255 / 127);
			}
		}
	}

	if (lba2 && IS_HERO(actorIdx) && actor->_workFlags.bSKATING && _engine->_scene->isOutsideScene()) {
		const Exterior &exterior = _engine->_grid->exterior();
		if (exterior.isSteep(processActor.x, processActor.z)) {
			setSkateAngle(*actor, exterior.getSkateBeta(_engine, processActor, processActor));
			initAnim(_genAnimSkate, AnimType::kAnimationTypeRepeat, AnimationTypes::kStanding, actorIdx);
			processActor.y = exterior.altitude(processActor.x, processActor.z, actor->_brickSound >> 4);
		} else {
			cancelSkating(*actor);
		}
	}

	// actor collisions with bricks
	uint32 col1 = 0; 	/** Cause damage in current processed actor */
	if (_engine->_scene->isOutsideScene() && actor->_flags.bComputeCollisionWithBricks) {
		// classic DoAnimExt brick/decor path (EXTFUNC.CPP)
		Exterior &exterior = _engine->_grid->exterior();
		const int gameCode = actor->_brickSound >> 4;
		int32 height = 0;

		if (actor->_carryBy == -1) {
			const ShapeType oldCol = exterior.groundCollision(_engine, oldPos, gameCode, height);
			if (oldCol != ShapeType::kNone) {
				processActor.y = height; // ReajustPosExt
			}
		}
		if (actor->_flags.bComputeCollisionWithObj) {
			collision->checkObjCol(actorIdx);
		}
		if (actor->_workFlags.bIsFalling && actor->_carryBy != -1) {
			collision->receptionObj(actorIdx);
		}

		const IVec3 memoPos = processActor;
		exterior.resetDecorsCol();
		if (exterior.doCornerReajustDecors(_engine, *actor, processActor, oldPos)) {
			if (exterior.doCornerReajustDecors(_engine, *actor, processActor, oldPos)) {
				const BoundingBox &zv = actor->_boundingBox;
				if (exterior.collidesWithDecor(_engine,
				                               IVec3(processActor.x + zv.mins.x, processActor.y + zv.mins.y + 1, processActor.z + zv.mins.z),
				                               IVec3(processActor.x + zv.maxs.x, processActor.y + zv.maxs.y, processActor.z + zv.maxs.z))) {
					processActor.x = oldPos.x;
					processActor.z = oldPos.z;
				}
			}
		}

		// classic IsObjCol after decor push - restore if ejected into another actor
		if ((memoPos.x != processActor.x || memoPos.y != processActor.y || memoPos.z != processActor.z) &&
		    actor->_flags.bComputeCollisionWithObj) {
			const IVec3 mins = processActor + actor->_boundingBox.mins;
			const IVec3 maxs = processActor + actor->_boundingBox.maxs;
			for (int32 n = 0; n < _engine->_scene->_nbObjets; ++n) {
				if (n == actorIdx) {
					continue;
				}
				const ActorStruct *other = _engine->_scene->getActor(n);
				if (other->_body == -1 || other->_carryBy == actorIdx) {
					continue;
				}
				const IVec3 omins = other->posObj() + other->_boundingBox.mins;
				const IVec3 omaxs = other->posObj() + other->_boundingBox.maxs;
				if (mins.x < omaxs.x && maxs.x > omins.x && mins.y < omaxs.y && maxs.y > omins.y &&
				    mins.z < omaxs.z && maxs.z > omins.z) {
					processActor = oldPos;
					break;
				}
			}
		}

		ShapeType col = exterior.groundCollision(_engine, processActor, gameCode, height);
		actor->setCollision(col);
		if (col != ShapeType::kNone) {
			if (col == ShapeType::kSolid) {
				if (actor->_workFlags.bIsFalling) {
					collision->receptionObj(actorIdx);
					processActor.y = height;
				} else if ((!actor->_workFlags.bANIM_MASTER_GRAVITY || actor->_workFlags.bFLY_JETPACK) && actor->_carryBy == -1) {
					int32 unusedHeight = 0;
					if (exterior.groundCollision(_engine, IVec3(processActor.x, processActor.y, oldPos.z), gameCode, unusedHeight) != ShapeType::kNone) {
						if (exterior.groundCollision(_engine, IVec3(oldPos.x, processActor.y, processActor.z), gameCode, unusedHeight) != ShapeType::kNone) {
							if (!(actor->_flags.bObjFallable) && actor->_workFlags.bANIM_MASTER_GRAVITY) {
								processActor.y = height;
							} else {
								return; // classic validepos = FALSE; goto findoanimext
							}
						} else {
							processActor.x = oldPos.x;
						}
					} else {
						processActor.z = oldPos.z;
					}
				}
			} else {
				if (actor->_workFlags.bIsFalling) {
					collision->receptionObj(actorIdx);
				}
				if (actor->_carryBy == -1) {
					processActor.y = height;
				}
			}
			actor->_workFlags.bIsFalling = 0;
		} else if (actor->_flags.bObjFallable && actor->_carryBy == -1) {
			col = exterior.groundCollision(_engine, processActor - IVec3(0, 1, 0), gameCode, height);
			if (col != ShapeType::kNone) {
				if (actor->_workFlags.bIsFalling) {
					collision->receptionObj(actorIdx);
				}
				processActor.y = height;
			} else if (!actor->_workFlags.bANIM_MASTER_GRAVITY) {
				if (!actor->_workFlags.bIsFalling) {
					const int32 savedY = processActor.y;
					processActor.y -= DEMI_BRICK_Y;
					collision->checkObjCol(actorIdx);
					if (actor->_objCol == -1) {
						processActor.y = savedY;
					}
				}
				if (actor->_objCol == -1) {
					// classic: !WorldColBrickExt(y - SIZE_BRICK_Y/2) && !SKATING
					// && (CodeJeu>>4)==0 && (steep || left carrier || ...)
					const ShapeType under = exterior.groundCollision(_engine, processActor - IVec3(0, SIZE_BRICK_Y / 2, 0), gameCode, height);
					const bool mayFall = under == ShapeType::kNone && !actor->_workFlags.bSKATING &&
					                     (actor->_brickSound >> 4) == 0 &&
					                     (exterior.isSteep(processActor.x, processActor.z) || oldCarryBy != -1 ||
					                      oldAnimMasterGravity || actor->_workFlags.bIsFalling ||
					                      actor->_workFlags.bFLY_JETPACK || actor->_workFlags.bCHECK_FALLING);
					if (mayFall) {
						if (!actor->_workFlags.bIsFalling) {
							if (IS_HERO(actorIdx)) {
								_engine->_scene->_startYFalling = processActor.y;
							}
							actor->_workFlags.bIsFalling = 1;
							initAnim(AnimationTypes::kFall, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
						}
					} else {
						processActor.y = height;
						collision->checkObjCol(actorIdx);
					}
				} else if (actor->_workFlags.bIsFalling) {
					collision->receptionObj(actorIdx);
				}
			}
		} else if (actor->_workFlags.bIsFalling) {
			collision->receptionObj(actorIdx);
		}
	} else if (actor->_flags.bComputeCollisionWithBricks) {
		ShapeType col = _engine->_grid->worldColBrick(oldPos);

		if (col != ShapeType::kNone) {
			if (col == ShapeType::kSolid) {
				processActor.y = (processActor.y / SIZE_BRICK_Y) * SIZE_BRICK_Y + SIZE_BRICK_Y; // go upper
				actor->_posObj.y = processActor.y;
			} else {
				collision->reajustPos(processActor, col);
			}
		}

		if (actor->_flags.bComputeCollisionWithObj) {
			collision->checkObjCol(actorIdx);
		}

		if (actor->_carryBy != -1 && actor->_workFlags.bIsFalling) {
			collision->receptionObj(actorIdx);
		}

		collision->setCollisionPos(processActor);

		if (IS_HERO(actorIdx) && !actor->_flags.bComputeLowCollision) {
			// check hero collisions with bricks
			col1 |= collision->doCornerReajustTwinkel(actor, actor->_boundingBox.mins.x, actor->_boundingBox.mins.y, actor->_boundingBox.mins.z, 1);
			col1 |= collision->doCornerReajustTwinkel(actor, actor->_boundingBox.maxs.x, actor->_boundingBox.mins.y, actor->_boundingBox.mins.z, 2);
			col1 |= collision->doCornerReajustTwinkel(actor, actor->_boundingBox.maxs.x, actor->_boundingBox.mins.y, actor->_boundingBox.maxs.z, 4);
			col1 |= collision->doCornerReajustTwinkel(actor, actor->_boundingBox.mins.x, actor->_boundingBox.mins.y, actor->_boundingBox.maxs.z, 8);
		} else {
			// check other actors collisions with bricks
			col1 |= collision->doCornerReajust(actor, actor->_boundingBox.mins.x, actor->_boundingBox.mins.y, actor->_boundingBox.mins.z, 1);
			col1 |= collision->doCornerReajust(actor, actor->_boundingBox.maxs.x, actor->_boundingBox.mins.y, actor->_boundingBox.mins.z, 2);
			col1 |= collision->doCornerReajust(actor, actor->_boundingBox.maxs.x, actor->_boundingBox.mins.y, actor->_boundingBox.maxs.z, 4);
			col1 |= collision->doCornerReajust(actor, actor->_boundingBox.mins.x, actor->_boundingBox.mins.y, actor->_boundingBox.maxs.z, 8);
		}

		// process wall hit while running
		if (col1 && !actor->_workFlags.bIsFalling && IS_HERO(actorIdx) && _engine->_actor->_heroBehaviour == HeroBehaviourType::kAthletic && actor->_genAnim == AnimationTypes::kForward) {
			IVec2 destPos = _engine->_renderer->rotate(actor->_boundingBox.mins.x, actor->_boundingBox.mins.z, actor->_beta + LBAAngles::ANGLE_315 + LBAAngles::ANGLE_180);

			destPos.x += processActor.x;
			destPos.y += processActor.z;

			if (destPos.x >= 0 && destPos.y >= 0 && destPos.x <= SCENE_SIZE_MAX && destPos.y <= SCENE_SIZE_MAX) {
				if (_engine->_grid->worldColBrick(destPos.x, processActor.y + SIZE_BRICK_Y, destPos.y) != ShapeType::kNone && _engine->_cfgfile.WallCollision) { // avoid wall hit damage
					_engine->_extra->initSpecial(actor->_posObj.x, actor->_posObj.y + 1000, actor->_posObj.z, ExtraSpecialType::kHitStars);
					initAnim(AnimationTypes::kBigHit, AnimType::kAnimationAllThen, AnimationTypes::kStanding, actorIdx);

					if (IS_HERO(actorIdx)) {
						_engine->_movements->_lastJoyFlag = true;
					}

					actor->addLife(-1);
				}
			}
		}

		col = _engine->_grid->worldColBrick(processActor);
		actor->setCollision(col);

		if (col != ShapeType::kNone) {
			if (col == ShapeType::kSolid) {
				if (actor->_workFlags.bIsFalling) {
					collision->receptionObj(actorIdx);
					processActor.y = (collision->_collision.y * SIZE_BRICK_Y) + SIZE_BRICK_Y;
				} else {
					if (IS_HERO(actorIdx) && _engine->_actor->_heroBehaviour == HeroBehaviourType::kAthletic && actor->_genAnim == AnimationTypes::kForward && _engine->_cfgfile.WallCollision) { // avoid wall hit damage
						_engine->_extra->initSpecial(actor->_posObj.x, actor->_posObj.y + 1000, actor->_posObj.z, ExtraSpecialType::kHitStars);
						initAnim(AnimationTypes::kBigHit, AnimType::kAnimationAllThen, AnimationTypes::kStanding, actorIdx);
						_engine->_movements->_lastJoyFlag = true;
						actor->addLife(-1);
					}

					// no Z coordinate issue
					if (_engine->_grid->worldColBrick(processActor.x, processActor.y, oldPos.z) != ShapeType::kNone) {
						if (_engine->_grid->worldColBrick(oldPos.x, processActor.y, processActor.z) != ShapeType::kNone) {
							return;
						} else {
							processActor.x = oldPos.x;
						}
					} else {
						processActor.z = oldPos.z;
					}
				}
			} else {
				if (actor->_workFlags.bIsFalling) {
					collision->receptionObj(actorIdx);
				}

				collision->reajustPos(processActor, col);
			}

			if (actor->_workFlags.bIsFalling) {
				debugC(1, TwinE::kDebugCollision, "Actor %d reset falling", actorIdx);
			}
			actor->_workFlags.bIsFalling = 0;
		} else {
			if (actor->_flags.bObjFallable && actor->_carryBy == -1) {
				col = _engine->_grid->worldColBrick(processActor.x, processActor.y - 1, processActor.z);

				if (col != ShapeType::kNone) {
					if (actor->_workFlags.bIsFalling) {
						collision->receptionObj(actorIdx);
					}

					collision->reajustPos(processActor, col);
				} else if (lba2 && !actor->_flags.bSprite3D && !actor->_workFlags.bANIM_MASTER_GRAVITY &&
					_engine->_grid->worldColBrick(processActor.x, processActor.y - SIZE_BRICK_Y / 2, processActor.z) != ShapeType::kNone) {
					processActor.y = (collision->_collision.y + 1) * SIZE_BRICK_Y;
					collision->checkObjCol(actorIdx);
				} else {
					if (lba2 ? !actor->_workFlags.bANIM_MASTER_GRAVITY : !actor->_workFlags.bIsRotationByAnim) {
						debugC(1, TwinE::kDebugCollision, "Actor %d is falling", actorIdx);
						const bool newFall = !actor->_workFlags.bIsFalling;
						actor->_workFlags.bIsFalling = 1;

						if (IS_HERO(actorIdx) && (lba2 ? newFall : _engine->_scene->_startYFalling == 0)) {
							_engine->_scene->_startYFalling = processActor.y;
							int32 y = processActor.y - 1 - SIZE_BRICK_Y;
							while (y > 0 && ShapeType::kNone == _engine->_grid->worldColBrick(processActor.x, y, processActor.z)) {
								y -= SIZE_BRICK_Y;
							}

							y = (y + SIZE_BRICK_Y) & ~(SIZE_BRICK_Y - 1);
							int32 fallHeight = processActor.y - y;

							if (fallHeight <= (2 * SIZE_BRICK_Y) && actor->_genAnim == AnimationTypes::kForward) {
								actor->_workFlags.bWasWalkingBeforeFalling = 1;
							} else {
								initAnim(AnimationTypes::kFall, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
							}
						} else {
							initAnim(AnimationTypes::kFall, AnimType::kAnimationTypeRepeat, AnimationTypes::kNoAnim, actorIdx);
						}
					}
				}
			}
		}

		// if under the map, than die
		if (collision->_collision.y == -1) {
			actor->setLife(0);
		}
	} else {
		if (actor->_flags.bComputeCollisionWithObj) {
			collision->checkObjCol(actorIdx);
		}
	}

	if (col1) {
		actor->setBrickCausesDamage();
	}

	if (_engine->_scene->isOutsideScene()) {
		const uint8 buggy = _engine->_buggy->NumBuggy;
		if (!(buggy & BUGGY_PRESENT) || (buggy & ~BUGGY_PRESENT) != actorIdx) {
			const bool hit = IS_HERO(actorIdx) && (actor->_genAnim == AnimationTypes::kHit ||
				actor->_genAnim == AnimationTypes::kHit2 || actor->_genAnim == AnimationTypes::kBigHit);
			const int min = DEMI_BRICK_XZ + (hit ? 10 : 0);
			const int max = 64 * SIZE_BRICK_XZ - min;
			if (IS_HERO(actorIdx) && !hit) {
				_engine->_scene->_heroOutX = processActor.x < min || processActor.x > max;
				_engine->_scene->_heroOutZ = processActor.z < min || processActor.z > max;
			}
			processActor.x = CLIP<int32>(processActor.x, min, max);
			processActor.z = CLIP<int32>(processActor.z, min, max);
		}
	} else {
		processActor.x = CLIP<int32>(processActor.x, 0, SCENE_SIZE_MAX);
		processActor.z = CLIP<int32>(processActor.z, 0, SCENE_SIZE_MAX);
		if (!lba2 || !actor->_flags.bHasZBuffer) {
			processActor.y = MAX<int32>(0, processActor.y);
		}
	}

	if (actor->_workFlags.bSKATING && IS_HERO(actorIdx) && _engine->_scene->isOutsideScene()) {
		if (ABS(processActor.x - oldPos.x) >= 10 || ABS(processActor.y - oldPos.y) >= 10 || ABS(processActor.z - oldPos.z) >= 10) {
			_timerSkating = _engine->timerRef + 500;
		} else if (_engine->timerRef > _timerSkating) {
			cancelSkating(*actor);
		}
	}
	actor->_posObj = processActor;
}

} // namespace TwinE
