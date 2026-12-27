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

#include "hollywood/runaway/runaway1/presentation.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {
namespace {

const uint kRecordingFadeTime = 500;

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"EXIT", {1175, 831}, {1100, 825}, 301, 302, 0, -1, 1, 4, "LEAVE"},
	{"ADJACENT ROOM", {343, 828}, {260, 820}, 303, 304, 0, 0, 1, 4, "GO TO THE #"},
	{"LADDER", {909, 832}, {923, 820}, 305, 306, 1, 1, 1, 4, "CLIMB #"},
	{"SURVEILLANCE CAMERA", {677, 478}, {690, 870}, 307, 308, 0, 0, 1, 2, "TEAR APART #"},
	{"BRIEFCASE", {674, 863}, {674, 845}, 309, 310, 0, 0, 1, 2, "OPEN #"},
	{"CHAIR", {617, 830}, {580, 845}, 311, 312, 0, 0, 1, 2, "SIT ON THE #"},
	{"COMPUTER", {617, 830}, {590, 845}, 313, 314, 0, 0, 1, 2, "FOOL AROUND WITH THE COMPUTER"},
	{"TABLE", {1197, 859}, {1215, 844}, 315, 316, 1, 1, 1, 2, "RUMMAGE THROUGH ITEMS ON THE TABLE"},
	{"BOXES", {217, 849}, {195, 830}, 317, 318, 1, 1, 1, 2, "OPEN #"},
	{"DOORMAT", {136, 532}, {100, 550}, 319, 320, 0, 1, 1, 2, nullptr},
	{"BUCKET", {304, 505}, {304, 550}, 321, 322, 1, 1, 1, 2, "LOOK INSIDE #"},
	{"STATUE", {}, {615, 270}, 323, 324, 0, 0, 1, 2, "CLIMB TO THE TOP OF THE STATUE"},
	{"ADJACENT PLATFORM", {}, {645, 655}, 325, 326, 0, 0, 1, 2, "LIFT #"},
	{"CONTROLS", {763, 689}, {775, 675}, 327, 328, 1, 1, 1, 2, "USE #"},
};

const ItemAction kItems[] = {
	{kCard, 7, 346, nullptr},
	{kSunglasses, 4, 340, "PUT SUNGLASSES ONTO THE SURVEILLANCE CAMERA"},
	{kRing, 5, 344, "OPEN @ WITH #"},
	{kRing, 7, 345, nullptr},
	{kSocketCam, 4, 341, "PLACE THE SOCKET-CAM ONTO THE SURVEILLANCE CAMERA"},
	{kSocketCam, 9, 349, "PUT THE SOCKET-CAM BACK IN THE BOX"},
	{kDuctTape, 4, 342, "IMMOBILIZE THE CAMERA WITH DUCT TAPE"},
	{kWhip, 12, 347, "SPANK THE STATUE"},
	{kAdelina, 8, 351, "LEAVE BAG ALONG WITH THE OTHERS"},
	{kStrongBag, 8, 350, "LEAVE BAG ALONG WITH THE OTHERS"},
	{kProbes, 14, 348, "USE DENTAL INSTRUMENTS TO TURN ON THE MOTORIZED CATWALK"},
	{kDuctTape, 3, 352, nullptr},
	{kDuctTape, 5, 352, nullptr},
	{kDuctTape, 6, 352, nullptr},
	{kDuctTape, 7, 352, nullptr},
	{kDuctTape, 9, 352, nullptr},
	{kDuctTape, 11, 352, nullptr},
	{kDuctTape, 12, 352, nullptr},
	{kDuctTape, 13, 352, nullptr},
	{kDuctTape, 14, 352, nullptr},
};

void climbLadder(RunawayEngine &vm) {
	vm.animate(16, 0, 98);
	vm.animate(20, 0, 16);
	vm.changeFlag(kUpperPlatform);
	vm.setPosition(973, 639, 1);
}

void descendLadder(RunawayEngine &vm) {
	vm.animate(18, 0, 55);
	vm.changeFlag(kUpperPlatform, 0);
	vm.setPosition(909, 832, vm.skippingExit() ? 5 : 1);
	if (!vm.skippingExit())
		vm.panTo(379, 344, 1440);
}

void usePlatform(RunawayEngine &vm) {
	vm.animate(24, 0, 40);
	vm.goTo(vm.skippingExit() ? 7041 : 7040);
}

void useChair(RunawayEngine &vm) {
	vm.approach(617, 830, 5);
	vm.animate(38, 0, 29);
}

void useComputer(RunawayEngine &vm) {
	if (vm.has(kAmoebaChart)) {
		vm.say(14, 9);
	} else if (vm.flag(kTriedGlove)) {
		vm.say(14, 3);
		vm.delay(1000);
		vm.say(14, 4);
		useChair(vm);
		vm.say(14, 5);
		vm.animate(38, 74, 79);
		vm.delay(1000);
		vm.animate(38, 101, 127);
		vm.receive(kAmoebaChart, 14, 7);
		vm.animate(38, 40, 73);
		vm.say(14, 8);
		vm.setFlag(kUsedComputer, 2);
	} else if (vm.flag(kUsedComputer)) {
		vm.say(14, 2 + vm.randomVariant(2));
	} else {
		vm.say(14);
		useChair(vm);
		vm.animate(38, 74, 76);
		vm.animate(38, 78, 100);
		vm.animate(38, 79, 78);
		vm.animate(38, 76, 74);
		vm.animate(38, 29, 29);
		vm.say(14, 1);
		vm.animate(38, 40, 73);
		vm.say(14, 2);
		vm.setFlag(kUsedComputer);
	}
}

void installCamera(RunawayEngine &vm, bool tape) {
	if (vm.flag(kCameraLoop) || (tape && !vm.flag(kPlannedLoop))) {
		vm.say(42, vm.flag(kCameraLoop));
		return;
	}
	if (!vm.flag(kPlannedLoop)) {
		vm.getIdea();
		vm.say(41);
		vm.delay(1000);
	}
	if (!vm.has(kDuctTape)) {
		vm.say(41, vm.flag(kPlannedLoop) ? 2 : 1);
		vm.setFlag(kPlannedLoop);
		return;
	}
	if (!tape) {
		vm.say(41, vm.flag(kPlannedLoop) ? 6 : 3);
		vm.receive(kDuctTape, 41, 4);
	}
	vm.say(41, 5);
	if (!vm.flag(kUpperPlatform)) {
		vm.approach(909, 832, 1);
		climbLadder(vm);
	}
	vm.approach(677, 478, 4);
	vm.say(41, 7);
	vm.animate(32, 0, 143);
	vm.animate(32, 144, 220, true);
	vm.say(41, 10);
	vm.setPosition(677, 478, 4);
	vm.approach(973, 639, 5);
	// Five minutes pass while the camera records the room.
	vm.delay(kRecordingFadeTime);
	vm.setPosition(1107, 495, 5);
	vm.delay(kRecordingFadeTime);
	vm.approach(677, 478, 4);
	vm.say(41, 11);
	vm.animate(32, 0, 62);
	vm.animate(32, 222, 255);
	vm.animate(32, 152, 220);
	vm.changeFlag(kCameraLoop);
	vm.queueTake(kSocketCam);
	vm.setPosition(677, 478, 4);
	vm.say(41, 14);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(1, 1);
		break;
	case 302:
		if (!vm.flag(kCameraLoop)) {
			vm.approach(1175, 831, 0xff, false);
			const uint warning = vm.randomVariant(4);
			vm.reply(warning ? 2 : 0, warning ? warning : 24, 36);
			vm.approach(1055, 890, 5);
		} else {
			if (!vm.flag(kVisitedCrypt))
				vm.say(2, 4);
			vm.approach(1175, 831, 0xff, false);
			vm.goTo(7052);
		}
		break;
	case 303:
		vm.say(3, !vm.flag(kVisitedBallRoom) ? 0 : !vm.flag(kPlacedMarbles) ? 1 : vm.flag(kTriedGlove) ? 3 : 2);
		break;
	case 304:
		if (!vm.flag(kCameraLoop) && vm.flag(kTriedAdjacentRoom)) {
			vm.say(4, 7 + vm.randomVariant(2));
			break;
		}
		if (!vm.flag(kCameraLoop)) {
			vm.say(4);
			vm.approach(343, 828, 7);
		} else if (!vm.flag(kVisitedBallRoom) && !vm.flag(kVisitedCrypt)) {
			vm.say(2, 4);
		}
		vm.animate(12, 0, 62);
		if (vm.flag(kCameraLoop)) {
			vm.goTo(7061);
		} else {
			vm.reply(4, 2, 36);
			vm.animate(14, 0, 56);
			vm.setPosition(343, 828, 3);
			vm.approach(423, 836, 3);
			vm.animate(36, 41, 75);
			vm.reply(4, 3, 36);
			vm.animate(36, 0, 21);
			vm.reply(4, 4, 36);
			vm.animate(36, 22, 40);
			vm.reply(4, 5, 36);
			vm.animate(36, 22, 40);
			vm.approach(423, 836, 4);
			vm.say(4, 6);
			vm.delay(500);
			vm.say(4, 7);
			vm.setFlag(kTriedAdjacentRoom);
		}
		break;
	case 305:
		if (!vm.flag(kSawTempleLadder))
			vm.moveHead(RunawayHeadMovement::kUp, 3);
		vm.say(5, vm.flag(kSawTempleLadder) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawTempleLadder);
		break;
	case 306:
		if (!vm.flag(kClimbedLadder)) {
			vm.say(6);
			vm.setFlag(kClimbedLadder);
		}
		if (vm.flag(kUpperPlatform))
			descendLadder(vm);
		else
			climbLadder(vm);
		break;
	case 307:
		if (vm.flag(kCameraLoop)) {
			vm.say(7, vm.flag(kSawSurveillance) ? 2 + vm.randomVariant(2) : 2);
			vm.setFlag(kSawSurveillance);
		} else {
			vm.say(7, vm.randomVariant(2));
		}
		break;
	case 308: {
		const uint choice = vm.randomVariant(100);
		if (vm.flag(kCameraLoop)) {
			if (choice < 66)
				vm.sayGlobal(choice < 33 ? 2 : 4);
			else
				vm.sayGlobal(14, vm.randomVariant(3));
		} else {
			if (!vm.flag(kTriedSurveillance) || choice < 33)
				vm.say(8);
			else
				vm.sayGlobal(choice < 66 ? 2 : 4);
			vm.setFlag(kTriedSurveillance);
		}
		break;
	}
	case 309:
		if (vm.flag(kOpenedBriefcase)) {
			vm.movie(413);
		} else {
			vm.approach(674, 863, 0);
			vm.say(9, vm.randomVariant(2));
		}
		break;
	case 310:
		if (vm.flag(kOpenedBriefcase))
			vm.say(10, 1 + vm.randomVariant(2));
		else if (vm.flag(kTriedBriefcase) && vm.randomVariant(2))
			vm.sayGlobal(8);
		else
			vm.say(10);
		vm.setFlag(kTriedBriefcase);
		break;
	case 311:
		vm.say(11, (vm.flag(kSawChair) || vm.flag(kUsedComputer)) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawChair);
		break;
	case 312:
		vm.say(12, MIN<uint>(2, vm.flag(kSatInChair)));
		if (vm.flag(kSatInChair) >= 2) {
			useChair(vm);
			vm.say(12, 3);
			vm.animate(38, 40, 73);
			vm.setFlag(kSawChair);
			vm.setFlag(kSatInChair, 0);
		} else {
			vm.setFlag(kSatInChair, vm.flag(kSatInChair) + 1);
		}
		break;
	case 313:
		vm.say(13, vm.has(kAmoebaChart) ? 2 : 0);
		if (!vm.has(kAmoebaChart) && !vm.flag(kSawComputer)) {
			vm.delay(1000);
			vm.say(13, 1);
			vm.setFlag(kSawComputer);
		}
		break;
	case 314:
		useComputer(vm);
		break;
	case 315:
		vm.say(15, vm.flag(kSawTable) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawTable);
		break;
	case 316:
		if (!vm.flag(kTookBag)) {
			if (!vm.flag(kSawTable))
				vm.say(15);
			vm.say(16);
			vm.reach(5, 2);
			vm.receive(kStrongBag, 16, 1);
			vm.setFlag(kSawTable);
			vm.setFlag(kTookBag);
		} else {
			vm.say(16, vm.templeActions().table);
			vm.templeActions().table = 2 + vm.randomVariant(2);
		}
		break;
	case 317: case 318:
		if (!vm.flag(kTookCamera)) {
			if (action == 318) {
				vm.moveHead(RunawayHeadMovement::kDown, 1);
				vm.say(18);
			}
			vm.moveHead(RunawayHeadMovement::kDown, 3);
			vm.say(17);
			vm.reach(4, 0);
			vm.receive(kSocketCam, 17, 1, 2);
			vm.setFlag(kTookCamera);
		} else if (action == 318) {
			vm.say(18, vm.templeActions().boxes);
			vm.templeActions().boxes = 1 + vm.randomVariant(2);
		} else if (vm.flag(kTookCamera) == 1) {
			vm.say(17, 2);
			vm.setFlag(kTookCamera, 2);
		} else {
			vm.say(17, 2 + vm.randomVariant(2));
		}
		break;
	case 319:
		vm.say(19, vm.flag(kTookTape) ? 1 + vm.randomVariant(2) : vm.flag(kSawMat) ? 3 : 0);
		vm.setFlag(kSawMat);
		break;
	case 320:
		if (!vm.flag(kTookTape)) {
			vm.say(20);
			vm.reach(5, 0);
			vm.changeFlag(kTookTape);
			vm.receive(kDuctTape, 20, vm.flag(kPlannedLoop) ? 2 : 1);
		} else if (vm.randomVariant(2)) {
			vm.say(20, 3);
		} else {
			vm.sayGlobal(11);
		}
		break;
	case 321: case 322:
		if (!vm.flag(kSawBucket)) {
			vm.moveHead(RunawayHeadMovement::kDown, 4);
			vm.say(21);
			vm.setFlag(kSawBucket);
		} else if (action == 321) {
			vm.say(21, vm.randomVariant(2));
		}
		if (action == 322) {
			if (!vm.flag(kTriedBucket))
				vm.delay(500);
			vm.say(22, vm.flag(kTriedBucket) ? vm.randomVariant(2) : 0);
			vm.setFlag(kTriedBucket);
		}
		break;
	case 323:
		if (vm.flag(kEnteredMouth)) {
			const uint roll = vm.randomVariant(100);
			vm.say(23, roll < 20 ? 0 : roll < 40 ? 1 : 2);
		} else {
			vm.say(23, vm.randomVariant(2));
		}
		break;
	case 324:
		if (vm.flag(kVisitedHead)) {
			const uint roll = vm.randomVariant(100);
			vm.say(24, roll < 40 ? 0 : roll < 60 ? 1 : 2);
		} else {
			vm.say(24, vm.randomVariant(2));
		}
		break;
	case 325:
		vm.say(25, vm.flag(kSawPlatform) && vm.flag(kVisitedHead));
		vm.setFlag(kSawPlatform);
		break;
	case 326:
		vm.say(26);
		break;
	case 327:
		vm.movie(452);
		if (!vm.flag(kVisitedHead) && !vm.flag(kTriedPlatform))
			vm.changeFlag(kLookedControls);
		vm.changeFlag(kSawPlatform);
		break;
	case 328:
		if (vm.flag(kUnlockedPlatform)) {
			usePlatform(vm);
		} else {
			vm.say(28, vm.flag(kTriedPlatform));
			vm.setFlag(kTriedPlatform);
		}
		vm.changeFlag(kSawPlatform);
		break;
	case 340:
		vm.say(40);
		break;
	case 341: case 342:
		installCamera(vm, action == 342);
		break;
	case 343:
		vm.say(43, vm.randomVariant(2));
		break;
	case 344:
		if (vm.flag(kOpenedBriefcase)) {
			vm.say(43, 1);
			break;
		}
		vm.say(44);
		vm.animate(46, 0, 17);
		vm.movie(41);
		vm.changeFlag(kOpenedBriefcase);
		vm.reach(5, 3);
		vm.receive(kSunglasses, 44, 3);
		vm.receive(kCard, 44, 4);
		vm.receive(kCatalyzingGlove, 44, 5);
		vm.receive(kNeuralizer, 44, 6);
		vm.say(44, 7);
		break;
	case 345:
		if (vm.flag(kOpenedBriefcase))
			vm.say(45);
		else
			vm.sayGlobal(25 + vm.randomVariant(2));
		break;
	case 346: case 347:
		vm.say(action - 300);
		break;
	case 348:
		if (vm.flag(kUnlockedPlatform)) {
			vm.say(48, 2);
			break;
		}
		vm.approach(763, 689, 1);
		vm.say(48);
		vm.movie(451);
		vm.setFlag(kUnlockedPlatform);
		usePlatform(vm);
		break;
	case 349: case 350:
		vm.sayGlobal(21);
		break;
	case 351:
		vm.sayGlobal(2);
		break;
	case 352:
		vm.sayGlobal(233, vm.flag(kCameraLoop));
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene7020 = {
	kTemple, 1476, 944, 50, {0, 0, 452, 344},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

const Hotspot kUnlockedControls = {"CONTROLS", {763, 689}, {775, 675}, 327, 328, 1, 1, 4, 4, "CLIMB UP TO THE STATUE'S MOUTH"};

void RunawayEngine::setTempleLevel(bool upper) {
	setFlag(kUpperPlatform, upper);
	_roomTimer = upper && !flag(kCameraLoop) ? (30 + randomVariant(30)) * 1000 : 0;
}

void RunawayEngine::walkToTempleHotspot(byte id, uint action, int approach) {
	const Hotspot &spot = kHotspots[id];
	// Some actions switch between turning in place and walking up to the
	// object as the puzzle progresses.
	if (action == 302 && flag(kCameraLoop) && !flag(kVisitedCrypt))
		approach = 0;
	else if ((action == 304 && flag(kCameraLoop)) || (action == 309 && flag(kOpenedBriefcase)) ||
			(action == 344 && !flag(kOpenedBriefcase)))
		approach = 1;
	else if ((action == 305 && flag(kSawTempleLadder)) || (action == 315 && flag(kSawTable)) ||
			(action == 316 && flag(kTookBag)) || (id == 9 && flag(kTookCamera)) ||
			(action == 320 && flag(kTookTape)) || (id == 11 && flag(kSawBucket)) ||
			(action == 328 && flag(kTriedPlatform) && !flag(kUnlockedPlatform)))
		approach = 0;

	if (approach == 1) {
		static const byte facing[] = {0, 0, 7, 1, 4, 0, 5, 5, 1, 7, 5, 4, 0, 0, 1};
		if (id == 3 && flag(kUpperPlatform))
			walk(Common::Point(973, 639), 5, true);
		else
			walk(spot.approach, facing[id], true);
	} else {
		walk(_position, approach < 0 ? 0xff : runawayFacingTo(_position, spot.lookAt), true);
	}
}

void RunawayEngine::enterTemple(uint entry) {
	switch (entry) {
	case 7020:
		setPosition(804, 864, 1);
		movie(46);
		say(0, 20);
		say(0, 21);
		approach(804, 864, 4);
		say(0, 22);
		approach(804, 864, 1);
		say(0, 23);
		approach(1097, 831, 1);
		reply(0, 24, 36);
		say(0, 25);
		approach(1097, 831, 5);
		say(0, 26);
		reply(0, 27, 36);
		say(0, 28);
		reply(0, 29, 36);
		say(0, 30);
		useChair(*this);
		reply(0, 31, 36);
		say(0, 32);
		goTo(7110);
		break;
	case 7021:
		_position = Common::Point(1175, 831);
		_facing = 5;
		approach(965, 860, 5);
		break;
	case 7022:
		setPosition(343, 828, 3);
		animate(14, 0, 56);
		setPosition(343, 828, 3);
		if (flag(kCubeOpen) && flag(kUsedCard) == 1) {
			say(0, 50);
			approach(343, 828, 7);
			say(0, 51);
			approach(343, 828, 4);
			say(0, 52);
		}
		changeFlag(kCubeOpen, 0);
		setFlag(kUsedBall, 0);
		break;
	case 7023:
		setPosition(763, 689, 1);
		break;
	case 7024:
		setPosition(617, 830, 5);
		animate(38, 29, 29);
		say(0, 40);
		animate(38, 40, 73);
		break;
	}
}

void RunawayEngine::checkTempleTimer(uint elapsed) {
	if (!_roomTimer || !canSaveGameStateCurrently() || _inventory)
		return;
	_roomTimer -= MIN<uint32>(elapsed, _roomTimer);
	if (_roomTimer || flag(kCameraLoop) || !flag(kUpperPlatform))
		return;

	static const byte warnings[] = {0, 3, 4};
	const bool warned = flag(kWarnedUpstairs);
	reply(70, warned ? warnings[randomVariant(ARRAYSIZE(warnings))] : 0, 36);
	if (!warned)
		say(70, 1);
	approach(973, 639, 5);
	say(70, warned && randomVariant(2) ? 5 : 2);
	descendLadder(*this);
	setFlag(kWarnedUpstairs);
}

void RunawayEngine::updateTempleCamera() {
	// Brian climbs out of the lower view and descends out of the upper one.
	if (_animation == 16 || _animation == 20) {
		const int frame = _animation == 16 ? _animationFrame : 98;
		_camera.x = MIN(425, 379 + frame);
		_camera.y = MAX(87, 344 - frame * 6);
	} else if (_panDuration && _camera.y > 150 && !_walk.active() && _facing == 1)
		walk(_position, 5, true);
}

void RunawayEngine::advanceTemple() {
	// The surveillance camera pauses in the middle and at both ends of its arc.
	if (_animation == 32 && _overlay != 2 && (_animationFrame < 130 || _animationFrame >= 222)) {
		// Bring it to the centre before Brian reaches it, then hold it still.
		if (_npcFrame < 48)
			++_npcFrame;
		else if (_npcFrame > 48)
			--_npcFrame;
	} else if (_npcHold) {
		--_npcHold;
	} else {
		_npcFrame += _npcDirection;
		if (_npcFrame == 0 || _npcFrame == 96)
			_npcDirection = -_npcDirection;
		if (_npcFrame % 48 == 0)
			_npcHold = 5 + randomVariant(20);
	}
}

void RunawayEngine::drawTemple() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (flag(kTookTape))
		drawGraphic(11);
	const bool scripted = anim && anim != kReachAnimation;
	const bool behindDesk = !scripted && _position.y < 835;
	const uint camera = flag(kCameraLoop) || _overlay == 2 ? 48 : _overlay ? 30 : 28;
	if (scripted)
		drawGraphic(camera, _npcFrame);
	if (anim == 24) {
		drawGraphic(23);
		drawGraphic(26, frame);
	}
	if (_overlayFrame)
		drawGraphic(34, _overlayFrame);

	if (behindDesk)
		drawActor();
	if (anim != 38)
		drawGraphic(40, 1);
	if (behindDesk)
		drawGraphic(5);
	const uint briefcase = !flag(kOpenedBriefcase) ? 0 : has(kNeuralizer) ? 2 : 1;
	drawGraphic(42, briefcase);
	if (briefcase)
		drawGraphic(44, 1 + (_roomTime / 80) % 120);
	if (!behindDesk)
		drawActor();

	if (_position.y < 843)
		drawGraphic(6);
	if (!scripted && _position.y < 870)
		drawGraphic(22);
	// The one-pixel catwalk paths have gaps between steps. Keep the
	// current route's railings in front of Brian throughout each leg.
	const byte zone = anim == 32 ? 14 : anim == 18 ? 15 : walkZone(_position);
	if (zone == 14)
		drawGraphic(7);
	if (zone > 14)
		drawGraphic(8);
	if (zone > 21)
		drawGraphic(9);
	if (zone > 27)
		drawGraphic(10);
	drawGraphic(4, 0, -_camera.x / 4);
	if (!scripted)
		drawGraphic(camera, _npcFrame);
	if (_overlay == 1 && _commandDelay) {
		const uint time = MIN<uint>(_commandDelay, kRecordingFadeTime);
		dimRunawayViewport(_screen, _position.x == 973 ? time : kRecordingFadeTime - time, kRecordingFadeTime);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
