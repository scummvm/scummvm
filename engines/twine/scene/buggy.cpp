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

#include "twine/scene/buggy.h"
#include "twine/audio/sound.h"
#include "twine/renderer/renderer.h"
#include "twine/scene/actor.h"
#include "twine/scene/animations.h"
#include "twine/scene/gamestate.h"
#include "twine/scene/grid.h"
#include "twine/scene/movements.h"
#include "twine/scene/scene.h"
#include "twine/shared.h"
#include "twine/twine.h"

#define MAX_SAMPLE_PITCH 11000
#define MIN_SAMPLE_PITCH2 5000
#define MAX_SAMPLE_PITCH2 8500
#define MAX_SPEED 3800
#define TEMPO_GEAR 1200 // speed change
#define SAMPLE_BUGGY 109

namespace TwinE {

void Buggy::initBuggy(uint8 numobj, uint32 flaginit) {
	S_BUGGY *ptb = &ListBuggy[0];
	ActorStruct *ptrobj = _engine->_scene->getActor(numobj);

	// So that the objects follow their tracks without being interrupted
	// by the buggy (too bad, it will be pushed)
	ptrobj->_flags.bCanBePushed = true;
	ptrobj->_flags.bCanDrown = true;

	if (flaginit == 2               // we force the repositioning of the buggy
		|| (flaginit && !NumBuggy)) // first initialization
									// because the empty buggy cannot be Twinsen
	{
		ptb->Cube = _engine->_scene->_numCube; // Port-Ludo (Desert)

		ptb->X = ptrobj->_posObj.x;
		ptb->Y = ptrobj->_posObj.y;
		ptb->Z = ptrobj->_posObj.z;

		ptb->Beta = ptrobj->_beta;

		_engine->_actor->initBody(BodyType::btNormal, numobj);

		NumBuggy = (uint8)(numobj | BUGGY_PRESENT);
	} else if (NumBuggy) {
		if (_engine->_scene->getActor(OWN_ACTOR_SCENE_INDEX)->_move != ControlMode::kBuggyManual && _engine->_scene->getActor(OWN_ACTOR_SCENE_INDEX)->_move != ControlMode::kBuggy) {
			int32 x, y;

			if (_engine->_scene->_numCube == ptb->Cube) {
				ptrobj->_posObj.x = ptb->X;
				ptrobj->_posObj.y = ptb->Y;
				ptrobj->_posObj.z = ptb->Z;

				ptrobj->_beta = ptb->Beta;

				_engine->_actor->initBody(BodyType::btNormal, numobj);
			} else if (_engine->_scene->loadSceneCubeXY(ptb->Cube, &x, &y)) {
				x -= _engine->_scene->_currentCubeX;
				y -= _engine->_scene->_currentCubeY;

				ptrobj->_posObj.x = ptb->X + x * 32768;
				ptrobj->_posObj.y = ptb->Y;
				ptrobj->_posObj.z = ptb->Z + y * 32768;

				ptrobj->_beta = ptb->Beta;

				ptrobj->_flags.bNoShadow = 1;
				ptrobj->_flags.bIsBackgrounded = 1;
				ptrobj->_flags.bNoElectricShock = 1;
				ptrobj->_flags.bHasZBuffer = 1;

				_engine->_actor->initBody(BodyType::btNormal, numobj);
			} else {
				_engine->_actor->initBody(BodyType::btNone, numobj);
			}

			_engine->_movements->clearRealAngle(ptrobj);
		} else {
			_engine->_actor->initBody(BodyType::btNone, numobj);
		}

		NumBuggy = (uint8)(numobj | BUGGY_PRESENT);
	} else {
		_engine->_actor->initBody(BodyType::btNone, numobj);
	}
}

void Buggy::resetBuggy() {
	for (S_BUGGY &vehicle : ListBuggy) {
		vehicle = S_BUGGY();
	}
	NumBuggy = 0;
	Gear = TimerGear = 0;
	_aiming = false;
}

void Buggy::takeBuggy() {
	if (!IsBuggyPresent() || NUM_BUGGY >= _engine->_scene->_nbObjets || _engine->isLBA2Demo1996()) {
		return;
	}
	ActorStruct &hero = *_engine->_scene->_sceneHero;
	const ActorStruct &parked = *_engine->_scene->getActor(NUM_BUGGY);
	S_BUGGY &vehicle = ListBuggy[0];
	vehicle.SpeedRot = 1024;
	vehicle.LastTimer = _engine->timerRef;
	vehicle.X = parked._posObj.x;
	vehicle.Y = parked._posObj.y;
	vehicle.Z = parked._posObj.z;
	hero._posObj = parked.posObj();
	hero._beta = vehicle.Beta;
	_engine->_movements->clearRealAngle(&hero);
	hero._workFlags.bMANUAL_INTER_FRAME = true;
	hero._flags.bHasZBuffer = true;
	_engine->_actor->setBehaviour(HeroBehaviourType::kBUGGY);
	_engine->_actor->initBody(BodyType::btNone, NUM_BUGGY);
	if (hero.SampleAlways) {
		_engine->_sound->stopSample(hero.SampleAlways);
	}
	hero.SampleAlways = SAMPLE_BUGGY;
	hero.SampleVolume = 20;
	Gear = TimerGear = 0;
	_aiming = false;
	_engine->_sound->stopSample(SAMPLE_BUGGY);
	_engine->_sound->mixSample3D(SAMPLE_BUGGY, 4096, -1, hero.posObj(), OWN_ACTOR_SCENE_INDEX, 40);
}

void Buggy::leaveBuggy(HeroBehaviourType behaviour) {
	ActorStruct &hero = *_engine->_scene->_sceneHero;
	S_BUGGY &vehicle = ListBuggy[0];
	_engine->_sound->stopSample(SAMPLE_BUGGY);
	hero.SampleAlways = 0;
	vehicle.X = hero._posObj.x;
	vehicle.Y = hero._posObj.y;
	vehicle.Z = hero._posObj.z;
	vehicle.Beta = hero._beta;
	vehicle.Cube = _engine->_scene->_numCube;
	hero._move = ControlMode::kManual;
	hero._workFlags.bMANUAL_INTER_FRAME = false;
	hero._flags.bHasZBuffer = false;
	hero._genBody = BodyType::btTunic;
	_engine->_actor->setBehaviour(behaviour);
	if (IsBuggyPresent() && NUM_BUGGY < _engine->_scene->_nbObjets) {
		ActorStruct &parked = *_engine->_scene->getActor(NUM_BUGGY);
		parked._posObj = hero.posObj();
		parked._beta = vehicle.Beta;
		parked._brickSound = hero._brickSound;
		_engine->_movements->clearRealAngle(&parked);
		_engine->_actor->initBody(BodyType::btNormal, NUM_BUGGY);
		_engine->_actor->posObjectAroundAnother(NUM_BUGGY, OWN_ACTOR_SCENE_INDEX);
	}
}

void Buggy::doAnimBuggy(const ActorStruct &actor, IVec3 &position) {
	if (actor._workFlags.bIsFalling || actor._workFlags.bANIM_MASTER_GRAVITY ||
		!_engine->_scene->isOutsideScene()) {
		return;
	}
	S_BUGGY &vehicle = ListBuggy[0];
	Renderer &renderer = *_engine->_renderer;
	const Exterior &terrain = _engine->_grid->exterior();
	const IVec2 movement = renderer.rotate(0, vehicle.SpeedInc * 1024, actor._beta);
	position.x = actor._posObj.x + movement.x / 1024;
	position.z = actor._posObj.z + movement.y / 1024;
	const int ground = terrain.altitude(position.x, position.z, -1);
	const int wheelX[] = {-400, 400, 400, -400};
	const int wheelZ[] = {400, 400, -350, -350};
	for (int i = 0; i < 4; ++i) {
		const IVec2 offset = renderer.rotate(wheelX[i], wheelZ[i], actor._beta);
		const int x = position.x + offset.x;
		const int z = position.z + offset.y;
		const int height = terrain.altitude(x, z, -1);
		const int y = ground + (height >= 0 ? height : 0);
		S_ONE_WHEEL &wheel = vehicle.Wheel[i];
		const int distance = getDistance3D(wheel.X, wheel.Y, wheel.Z, x, y, z);
		const int circumference = (i < 2 ? 260 : 360) * 31415 / 1000;
		wheel.Angle = ClampAngle(wheel.Angle + (vehicle.Speed < 0 ? -1 : 1) * (4096 * 10 * distance) / circumference);
		wheel.X = x;
		wheel.Y = y;
		wheel.Z = z;
	}

	auto heightAt = [&](int x, int z) {
		const IVec2 offset = renderer.rotate(x, z, actor._beta);
		const int height = terrain.altitude(position.x + offset.x, position.z + offset.y, -1);
		return height >= 0 ? height : ground;
	};
	const int front = heightAt(0, 400);
	const int rear = heightAt(0, -400);
	const int left = heightAt(-400, 0);
	const int right = heightAt(400, 0);
	vehicle.Alpha = 1024 - _engine->_movements->getAngle(0, front, 800, rear);
	vehicle.Gamma = _engine->_movements->getAngle(left, 0, right, 800);
}

void Buggy::applyBodyPose(BodyData &body) const {
	if (body.getNumBones() <= 14) {
		return;
	}
	const S_BUGGY &vehicle = ListBuggy[0];
	BoneFrame &chassis = *body.getBoneState(1);
	chassis.type = BoneType::TYPE_ROTATE;
	chassis.x = vehicle.Alpha;
	chassis.z = vehicle.Gamma;
	body.getBoneState(3)->y = vehicle.BetaWheel;
	body.getBoneState(6)->y = vehicle.BetaWheel;
	const int wheelBones[] = {7, 4, 11, 9};
	for (int i = 0; i < 4; ++i) {
		body.getBoneState(wheelBones[i])->x = vehicle.Wheel[i].Angle;
	}
	body.getBoneState(12)->z = -vehicle.BetaWheel;
	body.getBoneState(14)->y = vehicle.BetaWheel;
}

void Buggy::moveBuggy(ActorStruct *actor) {
	S_BUGGY &vehicle = ListBuggy[0];
	Input &input = *_engine->_input;
	Movements &movements = *_engine->_movements;
	const int now = _engine->timerRef;
	const int elapsed = MAX(0, now - vehicle.LastTimer);
	vehicle.LastTimer = now;
	const bool grounded = !actor->_workFlags.bIsFalling && !actor->_workFlags.bANIM_MASTER_GRAVITY;
	movements.setActionNormal(grounded && input.toggleActionIfActive(TwinEActionType::SpecialAction) ? 2 : 0);
	if (!grounded) {
		vehicle.SpeedInc = 0;
		return;
	}

	const bool aiming = input.isActionActive(TwinEActionType::ThrowMagicBall);
	const bool forward = !aiming && input.isActionActive(TwinEActionType::MoveForward);
	const bool backward = !aiming && input.isActionActive(TwinEActionType::MoveBackward);
	if (aiming != _aiming) {
		_aiming = aiming;
		const bool mage = _engine->_gameState->_tabInv[4].idObj3D != 0;
		_engine->_actor->initBody(aiming ? (mage ? BodyType::btMageTir : BodyType::btTunicTir) : BodyType::btTunic, OWN_ACTOR_SCENE_INDEX);
	}
	const AnimationTypes animation = aiming ? AnimationTypes::kThrowBall :
		forward ? AnimationTypes::kForward : backward ? AnimationTypes::kBackward : AnimationTypes::kStanding;
	_engine->_animations->initAnim(animation, AnimType::kAnimationTypeRepeat, AnimationTypes::kStanding, OWN_ACTOR_SCENE_INDEX);

	if (forward) {
		vehicle.Speed += elapsed * 4;
		if (Gear < 0) {
			Gear = 0;
		}
		if (!TimerGear) {
			TimerGear = now + TEMPO_GEAR;
		} else if (now > TimerGear && Gear < 2) {
			++Gear;
			TimerGear = now + TEMPO_GEAR;
		}
	} else if (backward) {
		vehicle.Speed -= elapsed * 12;
		Gear = -1;
		TimerGear = 0;
	} else {
		vehicle.Speed = vehicle.Speed >= 0 ? MAX(0, vehicle.Speed - elapsed * 7) : MIN(0, vehicle.Speed + elapsed * 7);
		Gear = TimerGear = 0;
	}
	vehicle.Speed = CLIP(vehicle.Speed, -2000, MAX_SPEED);
	vehicle.SpeedInc = vehicle.Speed * elapsed / 1000;

	const int turn = (int)input.isActionActive(TwinEActionType::TurnLeft) -
		(int)input.isActionActive(TwinEActionType::TurnRight);
	vehicle.BetaWheel = aiming ? 0 : turn * 300;
	if (actor->_workFlags.bSKATING) {
		vehicle.Speed = 3000;
		vehicle.SpeedInc = vehicle.Speed * elapsed / 1000;
	} else if (vehicle.Speed && !aiming) {
		const int rot = turn * vehicle.SpeedRot * vehicle.SpeedInc / ABS(vehicle.Speed);
		actor->_beta = ClampAngle(actor->_beta + rot);
	}
	movements.clearRealAngle(actor);
	if (!_engine->_sound->isSamplePlaying(SAMPLE_BUGGY)) {
		_engine->_sound->mixSample3D(SAMPLE_BUGGY, 4096, -1, actor->posObj(), OWN_ACTOR_SCENE_INDEX, 40);
	}
	int pitch = MAX_SAMPLE_PITCH2;
	if (Gear == -1) {
		pitch = boundRuleThree(3000, MAX_SAMPLE_PITCH2, MAX_SPEED, ABS(vehicle.Speed));
	} else if (Gear == 0) {
		pitch = boundRuleThree(3000, MAX_SAMPLE_PITCH, MAX_SPEED, ABS(vehicle.Speed));
		if (pitch >= MAX_SAMPLE_PITCH) {
			TimerGear = 1;
		}
	} else if (Gear == 1) {
		pitch = boundRuleThree(MAX_SAMPLE_PITCH2, MIN_SAMPLE_PITCH2, TEMPO_GEAR, TimerGear - now);
	}
	_engine->_sound->setSamplePitch(SAMPLE_BUGGY, pitch);
}

} // namespace TwinE
