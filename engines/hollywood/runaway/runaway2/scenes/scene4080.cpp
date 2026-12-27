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

#include "hollywood/runaway/runaway2/engine.h"

#include "common/system.h"

namespace Hollywood {
namespace Runaway2 {

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"STAIRS", {382, 182}, {419, 194}, 301, 302, 0, 3, 4, 4, "GO UP STAIRS"},
	{"FIRE EXTINGUISHER", {689, 268}, {712, 261}, 303, 304, 1, 0, 1, 2, nullptr},
	{"MONITOR", {597, 375}, {569, 358}, 305, 306, 1, 1, 1, 2, "TURN ON MONITOR"},
	{"SEA-LOCK CHAMBER", {}, {1050, 391}, 307, 308, 0, 0, 1, 2, "OPEN SEA-LOCK CHAMBER"},
	{"SEA-LOCK CAPSULE", {}, {1428, 452}, 309, 310, 0, 0, 1, 2, "OPEN SEA-LOCK CAPSULE"},
	{"SEA-LOCK CAPSULE", {}, {1650, 474}, 311, 312, 0, 0, 1, 2, "OPEN SEA-LOCK CAPSULE"},
	{"SWIM FINS", {}, {1807, 300}, 313, 314, -1, 0, 1, 2, nullptr},
	{"DEAN", {455, 448}, {225, 506}, 315, 316, 0, 1, 3, 3, nullptr},
	{"CAMILLE", {455, 448}, {632, 560}, 317, 318, 0, 1, 3, 3, nullptr},
	{"SIGN", {}, {173, 453}, 319, 320, 0, 0, 1, 2, nullptr},
	{"OXYGEN TANKS", {}, {1772, 300}, 321, 322, 0, 0, 1, 2, nullptr},
	{"DIVING GOGGLES", {}, {1807, 300}, 323, 324, 0, 0, 1, 2, nullptr},
	{"WEIGHT BELT", {}, {1772, 300}, 325, 326, 0, 0, 1, 2, nullptr},
	{"BOX", {1747, 309}, {1772, 300}, 327, 328, 1, 1, 1, 2, "TAKE SOMETHING OUT OF THE BOX"},
	{"MINI-SUB", {}, {1428, 452}, 333, 334, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kJugs, 8, 330, "GIVE # TO @"},
	{kSketchPad, 8, 329, "GIVE # TO @"},
	{kJugs, 9, 331, "RETURN WINE JUGS TO CAMILLE"},
	{kMarker, 10, 332, nullptr},
	{0, 8, 1, "GIVE # TO @"},
	{0, 9, 1, "GIVE # TO @"}
};

const Response kResponses[] = {
	{301, 1}, {332, 32}
};

const Topic kTopics[] = {
	{0, 0, 0, 15, 255, true, true},
	{0, 1, 0, 17, 255, false, true},
	{0, 2, 0, 20, 20, false, true},
	{0, 3, 10, 22, 22, false, true},
	{0, 4, 11, 23, 23, false, true},
	{0, 5, 11, 24, 24, false, true},
	{0, 6, 0, 25, 255, false, true},
	{0, 7, 0, 27, 27, false, true},
	{0, 8, 255, 29, 29, true, false},
	{10, 0, 20, 40, 40, true, false},
	{10, 1, 20, 42, 40, true, false},
	{10, 2, 20, 43, 43, true, false},
	{10, 3, 20, 44, 43, true, false},
	{11, 0, 11, 50, 50, true, true},
	{11, 1, 21, 51, 51, false, true},
	{11, 2, 21, 52, 52, false, true},
	{11, 3, 11, 53, 53, true, true},
	{11, 4, 0, 54, 54, true, false},
	{20, 0, 20, 60, 60, true, true},
	{20, 1, 20, 61, 61, true, true},
	{20, 2, 20, 62, 62, true, true},
	{20, 3, 20, 63, 63, true, true},
	{20, 4, 0, 64, 64, true, false},
	{21, 0, 21, 70, 70, true, true},
	{21, 1, 21, 71, 71, true, true},
	{21, 2, 21, 72, 72, true, true},
	{21, 3, 11, 73, 73, true, false}
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 302: vm.approach(382, 182, 7); vm.goTo(4132); break;
	case 303:
		if (!vm.flag(kSawExtinguisher)) {
			vm.say(3);
			vm.approach(689, 268, 4);
			vm.say(3, 1);
			vm.setFlag(kSawExtinguisher);
		} else {
			vm.say(3, vm.randomVariant(5) ? 2 + vm.randomVariant(2) : 0);
		}
		break;
	case 304:
		if (!vm.flag(kSawExtinguisher))
			vm.say(3);
		vm.say(4, vm.flag(kSawExtinguisher) == 2 ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawExtinguisher, 2);
		break;
	case 305:
		vm.say(5, vm.flag(kSawMonitor) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawMonitor);
		break;
	case 306:
		if (!vm.flag(kSawMonitor)) {
			vm.say(5);
			vm.delay(500);
			vm.say(6);
			vm.setFlag(kSawMonitor);
		} else {
			vm.say(6, vm.randomVariant(2));
		}
		break;
	case 307: case 308: case 317: case 333: case 334:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 309: case 311:
		vm.say(9, vm.flag(kSawCapsule) ? vm.randomVariant(3) : action == 311);
		vm.setFlag(kSawCapsule);
		break;
	case 310: case 312:
		if (vm.flag(kCleaning)) {
			if (!vm.flag(kTriedCapsule)) {
				vm.say(10, 2);
				vm.say(10, 3);
				vm.setFlag(kTriedCapsule);
			} else {
				vm.say(10, 2 + vm.randomVariant(2));
			}
		} else if (vm.randomVariant(3)) {
			vm.say(10, vm.randomVariant(2));
		} else {
			vm.sayGlobal(32, vm.randomVariant(2));
		}
		break;
	case 313:
		if (vm.flag(kCleaning)) {
			vm.say(13, vm.flag(kSawFins) == 2 && vm.randomVariant(2) ? vm.randomVariant(2) : 2);
			vm.setFlag(kSawFins, 2);
		} else if (!vm.flag(kSawFins)) {
			vm.approach(1747, 309, 1);
			vm.say(13, 1);
			vm.setFlag(kSawFins);
		} else {
			vm.say(13, vm.randomVariant(4) != 0);
		}
		break;
	case 314: case 322: case 323: vm.say(action - 300, vm.flag(kCleaning) ? 2 : vm.randomVariant(2)); break;
	case 315:
		if (!vm.flag(kAskedAdventure)) {
			vm.say(15, vm.randomVariant(2));
		} else {
			vm.say(15, vm.flag(kSawDeanAtWork) ? vm.randomVariant(3) : 2);
			vm.setFlag(kSawDeanAtWork);
		}
		break;
	case 316:
		vm.say(80, 10);
		if (vm.flag(kDeanGreeting) && !vm.randomVariant(4)) {
			vm.reply(90, 11);
			vm.setFlag(kDeanGreeting, 2);
		} else {
			vm.reply(90, 10);
			if (!vm.flag(kDeanGreeting))
				vm.setFlag(kDeanGreeting);
		}
		vm.converse();
		break;
	case 318:
		vm.say(18);
		vm.reply(vm.randomVariant(2) ? 0 : 18, 1);
		vm.approach(455, 448, 5);
		vm.reply(18, 2);
		vm.converse();
		break;
	case 319: vm.say(19, vm.randomVariant(3)); break;
	case 320: vm.say(20, vm.flag(kTearSign) ? 2 : vm.flag(kAskedAdventure) && !vm.flag(kGotArticle)); break;
	case 321: vm.say(21, vm.randomVariant(2) + vm.flag(kCleaning)); break;
	case 324:
		// The original requests the missing line 40814080. Use the fins'
		// equivalent response about taking the gear before diving.
		if (!vm.flag(kCleaning))
			vm.say(24);
		else if (vm.randomVariant(2))
			vm.say(14, 2);
		else
			vm.say(22, 2);
		break;
	case 325:
		vm.say(25, vm.flag(kSawBelt) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawBelt);
		break;
	case 326:
		if (vm.randomVariant(2)) {
			vm.say(26, 1);
			if (vm.flag(kCleaning)) {
				vm.delay(200);
				vm.say(26, 2);
			}
		} else {
			vm.say(26);
		}
		break;
	case 327:
		if (!vm.flag(kSawBox))
			vm.moveHead(RunawayHeadMovement::kDown, 1);
		vm.say(27, vm.flag(kSawBox) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawBox);
		break;
	case 328:
		if (vm.has(kHose)) {
			vm.say(28, 7);
		} else if (vm.flag(kJoinedTubes) && vm.flag(kDivePlan)) {
			if (!vm.has(kCaseKey)) {
				vm.say(28, 7);
				vm.say(28, 8);
				break;
			}
			vm.say(28, 5);
			vm.reach(4, 3);
			vm.queueTake(kTubes);
			vm.changeFlag(kUsedTies);
			vm.receive(kHose, 28, 6);
			vm.checkDive(kHose);
		} else if (vm.has(kTubes)) {
			vm.say(28, 4);
		} else if (vm.has(kTube)) {
			vm.say(28, 2);
			vm.reach(4, 3);
			vm.queueTake(kTube);
			vm.receive(kTubes, 28, 3);
		} else {
			if (!vm.flag(kSawBox)) {
				vm.moveHead(RunawayHeadMovement::kDown, 1);
				vm.say(27);
			}
			vm.say(28);
			vm.reach(4, 3);
			vm.setFlag(kSawBox);
			vm.receive(kTube, 28, 1);
		}
		break;
	case 329:
		if (!vm.has(kMarker)) {
			vm.say(29);
			break;
		}
		vm.say(29, 1);
		vm.say(16, vm.restoredContentEnabled() ? vm.randomVariant(2) : 0);
		vm.approach(455, 448, 6);
		vm.say(29, 2);
		vm.reply(29, 3);
		vm.say(29, 4);
		vm.fadeRoom(500, false);
		vm.delay(1000);
		vm.animate(25, 0, 0);
		vm.music(7, 1000, 0);
		vm.reply(50, 10, 47);
		vm.fadeRoom(500, true);
		// Brian changes the cue card after Dean finishes each pair of lines.
		for (uint i = 0; i < 2; ++i) {
			vm.reply(50, 20 + i * 4);
			vm.reply(50, 21 + i * 4);
			vm.animate(25, 0, 4);
			vm.effect(155 + i);
			vm.animate(25, 5, 13);
			vm.animate(25, 0, 0);
		}
		vm.reply(29, 6);
		vm.reply(29, 7);
		vm.reply(29, 8, 47);
		vm.music(1, 3000, 3000);
		vm.animate(25, 25, 39);
		vm.reply(29, 9, 47);
		vm.animate(21, 171, 178);
		vm.reply(29, 10);
		vm.animate(21, 189, 214);
		vm.delay(420);
		vm.footstep(7, 300, 100);
		vm.delay(360);
		vm.footstep(7, 200, 100);
		vm.delay(360);
		vm.effect(150);
		vm.reply(29, 11);
		vm.say(29, 12);
		vm.effect(151);
		vm.delay(800);
		vm.reply(29, 13);
		if (vm.restoredContentEnabled())
			vm.reply(29, 14);
		vm.animate(25, 50, 65);
		vm.changeFlag(kGotArticle);
		vm.receive(kArticle, 29, 15);
		vm.setPosition(762, 542, 4);
		vm.checkDive(kArticle);
		break;
	case 330: vm.sayGlobal(vm.flag(kJugContents) ? 2 : 300); break;
	case 331: vm.sayGlobal(304, vm.flag(kJugContents) != 0); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene4080 = {
	kSeaLock, 1884, 600, 47, {0, 0, 860, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterSeaLock(uint entry) {
	if (entry == 4080) {
		_position = Common::Point(382, 182);
		_facing = 3;
		_roomTimer = 0;
		if (!flag(kMetDean)) {
			approach(532, 282, 4);

			// Brian watches the first take before interrupting the crew.
			animate(21, 105, 105);
			reply(50, randomVariant(3));
			animate(21, 111, 116);
			animate(21, 0, 0);
			delay(3000);
			music(7, 1000, 0);
			reply(50, 10 + randomVariant(3), kCamilleColor);
			delay(2000);
			for (uint line = 20; line < 28; line += 2) {
				reply(50, line);
				animate(21, 11, 18, true);
				reply(50, line + 1);
				animate(21, 24, 28);
				animate(21, 0, 0);
			}

			const uint mistake = 30 + 2 * randomVariant(4);
			reply(50, mistake);
			animate(21, 30, 38);
			music(1, 3000, 3000);
			reply(50, mistake + 1);
			animate(23, 21, 22);
			animate(23, 41, 44);
			const uint question = 40 + 2 * randomVariant(3);
			reply(50, question);
			reply(50, question + 1, kCamilleColor);
			animate(21, 49, 64, true);
			reply(50, 50 + randomVariant(3));
			animate(21, 71, 81);
			reply(50, 60 + randomVariant(3));
			animate(23, 55, 62);

			approach(455, 448, 3);
			say(0);
			reply(0, 1);
			approach(455, 448, 5);
			for (uint i = 0; i <= 3; ++i) {
				say(80, i);
				reply(90, i);
			}
			_nextFilmLine = 80;
			_roomTimer = 20000 + randomVariant(10000);
			setFlag(kMetDean);
			converse();
		} else {
			approach(483, 275, 4);
		}
		return;
	}

	_position = Common::Point(1460, 494);
	_facing = 1;
	if (entry == 4081) {
		fadeRoom(0, false);
		animate(45, 0, 0);
		reply(60, 0, 30);
		fadeRoom(500, true);
		reply(60, 1, 47);
		animate(45, 0, 45);
		animate(45, 46, 91, true);
		reply(60, 2);
		setPosition(512, 494, 1);
		animate(39, 7, 0, true);
		reply(60, 3);
		animate(39, 1, 7, true);
		say(60, 4);
		reply(60, 5);
		animate(43, 0, 34);
		setPosition(1460, 494, 1);
		animate(43, 35, 72, true);
		reply(60, 6, 30);
		animate(43, 73, 201, true);
		reply(60, 7);
		queueTake(kHelmet);
		queueTake(kArticle);
		setFlag(kMagnetRequest);
	} else {
		static const byte firstFrame[] = {35, 55, 65, 45};
		animate(43, firstFrame[entry - 4082], firstFrame[entry - 4082], true);
		fadeRoom(500, true);
		animate(43, firstFrame[entry - 4082], 201);
	}
	fadeRoom(500, false);
	switch (entry) {
	case 4081: goTo(4161); break;
	case 4082: goTo(4162); break;
	case 4083: goTo(has(kBroomPiece) ? 4164 : 4163); break;
	case 4084:
		if (!flag(kNeedMagnets)) {
			setFlag(kBlockedDoor, 0);
			setFlag(kHatchesOpen, 0);
		}
		goTo(flag(kNeedMagnets) ? 4166 : 4165);
		break;
	case 4085: goTo(4167); break;
	}
}

void RunawayEngine::talkToDean(const Topic &topic) {
	switch (topic.question) {
	case 15:
		if (flag(kAskedDeanAboutDive) && !randomVariant(4)) {
			// The English release files Dean's short reply under Brian's row.
			reply(_audio.findLine(40890160) < 0 ? 80 : 90, 16);
		} else {
			reply(90, 15);
		}
		setFlag(kAskedDeanAboutDive);
		break;
	case 17:
		if (flag(kAskedGrassick) && randomVariant(4)) {
			reply(90, 18);
			break;
		}
		reply(90, 17);
		reply(90, 18);
		reply(90, 19);
		setFlag(kAskedGrassick);
		break;
	case 20:
		reply(70, 20, kCamilleColor);
		reply(90, 21);
		break;
	case 23: setFlag(kAskedArticle); break;
	case 25:
		reply(90, flag(kAskedDeanAboutJoshua) && randomVariant(4) ? 26 : 25);
		setFlag(kAskedDeanAboutJoshua);
		break;
	case 27:
		say(80, 28);
		reply(90, 20);
		reply(70, 20, kCamilleColor);
		reply(90, 28);
		break;
	case 40: case 42: case 43: case 44: say(80, 41); break;
	case 51: setFlag(kAskedLunch); break;
	case 29:
		if (flag(kAskedLunch) && !flag(kAskedAdventure)) {
			approach(838, 505, 4);
			say(80, 35);
			setFlag(kAskedAdventure);
		}
		break;
	}
}

// Later takes run independently of Brian. Dean rehearses between takes and
// interrupts his introduction at a different cue card each time.
void RunawayEngine::updateFilmCrewDialogue(uint elapsed) {
	if (flag(kGotArticle) || _inventory)
		return;
	if (_npcTalking || _dialogue || _animation || _heldAnimation || !_commands.empty() || _speechIndex >= 0) {
		if (_backgroundLine >= 0)
			stopBackgroundDialogue();
		if (_nextFilmLine && _nextFilmLine != 80) {
			if (_nextFilmLine >= 20 && _nextFilmLine <= 40)
				_audio.crossfadeMusic(1, 3000, 3000);
			_nextFilmLine = 80;
			_roomTimer = 20000 + randomVariant(10000);
		}
		return;
	}
	if (_backgroundLine >= 0)
		return;
	if (_roomTimer) {
		_roomTimer -= MIN<uint32>(elapsed, _roomTimer);
		if (_nextFilmLine == 80 && _roomTime % 80 < elapsed && !randomVariant(150))
			startBackgroundDialogue(40850700 + 10 * randomVariant(5), 46);
		return;
	}

	switch (_nextFilmLine) {
	case 0:
		startBackgroundDialogue(40850000 + 10 * randomVariant(3), 46);
		_roomTimer = 3000;
		_nextFilmLine = 10;
		break;
	case 10:
		_audio.crossfadeMusic(7, 1000, 0);
		startBackgroundDialogue(40850100 + 10 * randomVariant(3), kCamilleColor);
		_roomTimer = 2000;
		_nextFilmLine = 20;
		break;
	case 20:
		startBackgroundDialogue(40850200, 46, 2 * (1 + randomVariant(4)));
		_nextFilmLine = 30;
		break;
	case 30:
		startBackgroundDialogue(40850300 + 20 * randomVariant(4), 46, 2);
		_nextFilmLine = 40;
		break;
	case 40:
		_audio.crossfadeMusic(1, 3000, 3000);
		startBackgroundDialogue(40850400 + 20 * randomVariant(3), 46, 2, kCamilleColor);
		_nextFilmLine = 50;
		break;
	case 50:
		startBackgroundDialogue(40850500 + 10 * randomVariant(3), 46);
		_nextFilmLine = 60;
		break;
	case 60:
		startBackgroundDialogue(40850600 + 10 * randomVariant(3), 46);
		_roomTimer = 20000 + randomVariant(10000);
		_nextFilmLine = 80;
		break;
	case 80:
		startBackgroundDialogue(40850800 + 10 * randomVariant(2), 46);
		_nextFilmLine = 0;
		break;
	}
}

void RunawayEngine::advanceSeaLock() {
	// Follow the conversation from the capsules to Dean and back.
	if (_entry == 4081) {
		if (_animation == 45 && _animationFrame >= 46)
			_camera.x = (91 - _animationFrame) * 860 / 45;
		else if (_animation == 43 && _animationFrame < 35)
			_camera.x = _animationFrame * 860 / 35;
		return;
	}
	if (_entry != 4080 || flag(kGotArticle) || _animation || _heldAnimation)
		return;

	// Dean turns away from the camera and Camille turns to listen to Brian.
	if (_npcTalking) {
		if (_npcFrame < 137)
			_npcFrame = 165;
		else if (_npcFrame == 148)
			_npcFrame = 137;
		else if (_npcFrame > 137)
			--_npcFrame;

		if (_overlayFrame < 89)
			_overlayFrame = 89;
		else if (_overlayFrame < 92)
			++_overlayFrame;
	} else {
		if (_npcFrame == 137)
			_npcFrame = 148;
		else if (_npcFrame == 165 || _npcFrame == 94)
			_npcFrame = 81;
		else
			++_npcFrame;

		if (_overlayFrame > 89)
			--_overlayFrame;
		else if (_overlayFrame == 89 || _overlayFrame == 87 || _overlayFrame == 70)
			_overlayFrame = 62;
		else if (_overlayFrame == 62) {
			if (!randomVariant(30))
				_overlayFrame = randomVariant(2) ? 63 : 71;
		} else {
			++_overlayFrame;
		}
	}
}

void RunawayEngine::drawFilmCrew(uint anim, uint frame, uint mouth) {
	const bool filming = _backgroundLine >= 0 && _speechIndex < 0 && !_npcTalking && !anim;
	const byte speaker = filming ? _backgroundColor : _npcSpeaking ? _speechColor : 0;
	if (filming) {
		mouth = _audio.mouth(_roomTime - _backgroundStart, true);
		const uint line = (_audio.lineId(_backgroundLine) / 10) % 100;
		if (line < 70) {
			anim = 21;
			if (line < 10)
				frame = 105;
			else if (line < 30)
				frame = line % 2 && line >= 20 ? 18 : 0;
			else if (line < 60) {
				anim = line >= 40 && line < 50 ? 23 : 21;
				frame = anim == 23 ? 44 : line >= 50 ? 64 : 38;
			} else
				frame = 81;
		}
	}
	const uint deanMouth = speaker == 46 ? mouth : 0;
	const uint camilleMouth = speaker == kCamilleColor ? mouth : 0;
	uint body = _npcFrame;
	uint head = body == 137 ? body + deanMouth : body;
	uint camille = _overlayFrame == 92 ? 92 + camilleMouth : _overlayFrame;

	// The close-ups of Dean's head and torso only share frame numbers during turns.
	static const byte lowerCamera[] = {21, 22, 41, 42, 43, 44};
	if (anim == 21) {
		body = frame;
		if (frame < 30 || frame == 105 || (frame >= 111 && frame <= 116)) {
			head = deanMouth;
			if (frame == 105)
				camille = 44;
			else if (frame >= 111)
				camille = lowerCamera[116 - frame];
			else
				camille = camilleMouth ? 30 + camilleMouth : 0;
		} else {
			head = frame;
			if (frame == 38 || frame == 178)
				head += deanMouth;
			else if (frame >= 49 && frame <= 64)
				head = 38 + deanMouth;
			camille = frame <= 38 ? 0 : frame == 214 ? 62 : 44;
		}
	} else if (anim == 23) {
		body = frame <= 44 ? 38 : 81;
		head = body == 38 ? body + deanMouth : body;
		camille = frame == 44 ? 44 + camilleMouth : frame;
	} else if (anim == 25) {
		// Brian changes cue cards while Dean repeats his introduction.
		if (frame < 50) {
			body = 0;
			if (frame > 0 && frame <= 13)
				body = frame <= 8 ? 10 + frame : 15 + frame;
			head = deanMouth;
			if (frame < 25)
				camille = camilleMouth ? 30 + camilleMouth : 0;
			else if (frame < 31)
				camille = lowerCamera[frame - 25];
			else
				camille = 44 + camilleMouth;
		} else {
			body = head = 214;
			camille = 62;
		}
	}
	drawGraphic(19, head);
	drawGraphic(21, body);
	drawGraphic(23, camille);
}

void RunawayEngine::drawSeaLock() {
	drawGraphic(17, _roomTime / 40);
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (_entry != 4080) {
		// The left capsule stays at frame 35 until both doors start closing.
		const uint capsule = anim == 43 ? frame : 0;
		const uint light = capsule <= 35 ? 6 : capsule < 40 ? capsule - 29 : 1;
		drawGraphic(28, _roomTime / 80);
		drawGraphic(10, capsule > 72);
		drawGraphic(11, capsule > 72);
		drawGraphic(41, MAX(35U, capsule));
		if (anim == 45)
			drawGraphic(45, frame);
		else
			drawGraphic(43, capsule);
		drawGraphic(13, light);
		drawGraphic(15, light);
		if (_entry == 4081) {
			drawGraphic(37, _npcSpeaking && _speechColor == 46 ? mouth : 0);
			drawGraphic(39, anim == 39 ? frame : 7);
		}
	} else {
		const byte zone = walkZone(_position);
		const bool behindMonitor = zone >= 9 && zone <= 11;
		const bool behindDoors = (!behindMonitor && _position.y < 467) ||
			(_position.x > 1330 && _position.x < 1760 && _position.y < 463);
		if (!behindMonitor)
			drawGraphic(28, _roomTime / 80);
		if (!behindDoors) {
			drawGraphic(10);
			drawGraphic(11);
		}
		if (anim == 21 && frame >= 171)
			drawGraphic(25, 39 + (_npcSpeaking ? 0 : mouth));
		else if (anim == 21 || anim == 23)
			drawBrian();
		else
			drawActor();

		// The railing masks Brian on the stairs, but the film crew is in front of it.
		if (_position.x < 435 && _position.y < 268)
			drawGraphic(6);
		if (_position.x < 690 && _position.y < 323)
			drawGraphic(7);
		if (behindMonitor)
			drawGraphic(28, _roomTime / 80);
		if (zone == 1 || (zone == 3 && _position.y < 362))
			drawGraphic(9);
		if (behindDoors) {
			drawGraphic(10);
			drawGraphic(11);
		}
		if (zone != 7 && _position.x > 700 && _position.x < 1350)
			drawGraphic(12);
		drawGraphic(13);
		drawGraphic(15);
		if (!flag(kGotArticle))
			drawFilmCrew(anim, frame, mouth);
	}
	drawGraphic(8, 0, -_camera.x);
	drawGraphic(4, 0, 900 - _camera.x);
	drawGraphic(5, 0, -_camera.x / 4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
