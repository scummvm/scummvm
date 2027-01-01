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

#include "common/scummsys.h"
#include "common/str-enc.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "engines/achievements.h"
#include "hollywood/runaway/runaway1/scenes/scene5100.h"
#include "hollywood/runaway/strings.h"

namespace Hollywood {
namespace {

enum Speaker { kStud = 1, kLula, kStudJarReply };
const uint kStudSwayStart = 161;
const uint kStudSwayEnd = 251;

bool isStudSpeaker(byte person) {
	return person == kStud || person == kStudJarReply;
}

const byte kStudFrames[] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
	16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
	48, 49, 50, 51, 52, 53, 54, 55, 55, 55, 55, 55, 55, 55, 55, 55,
	55, 55, 55, 55, 55, 55, 55, 55, 55, 55, 55, 55, 56, 57, 58, 59,
	60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75,
	76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91,
	92, 92, 92, 92, 92, 92, 92, 92, 92, 92, 92, 92, 92, 92, 92, 92,
	92, 92, 91, 90, 89, 88, 87, 86, 85, 84, 83, 82, 81, 80, 79, 78,
	77, 76, 75, 74, 73, 72, 71, 70, 69, 68, 67, 66, 65, 64, 63, 62,
	61, 60, 59, 58, 57, 56, 55, 55, 55, 55, 55, 55, 55, 55, 55, 55,
	55, 55, 55, 55, 55, 55, 55, 55, 55, 55, 55, 54, 53, 52, 99, 100,
	101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116,
	117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132,
	133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148,
	149, 150, 150, 150, 150, 150, 150, 150, 150, 150,
	150, 150, 150, 150, 150, 150, 150, 150, 150, 150
};

// The four throws reuse different ranges of the can animation.
const byte kCanThrows[][2] = {{0, 19}, {21, 40}, {42, 71}, {72, 88}};

struct StudSound {
	uint16 step;
	uint16 cue;
	byte volume;
	int16 x;
};

// Native 0x48f440 plays these during Stud's idle loop; step 229 is his can landing in the barrel.
const StudSound kStudSounds[] = {
	{12, 41, 80, 500}, {26, 40, 85, 500}, {55, 47, 90, 512}, {96, 46, 85, 450},
	{166, 47, 90, 512}, {208, 42, 85, 512}, {229, 45, 100, 990}
};

const RunawayHotspot kHotspots[] = {
	{0, 0, 0, {0, 0}, {0, 0}, {0, 0}},
	{1279, 267, 0, {301, 302}, {0, 1}, {1449, 255}, 4, false, false, true}, // 1: Path.
	{1259, 354, 7, {303, 304}, {1, 0}, {1101, 298}}, // 2: Barn Doors.
	{0, 0, 0, {305, 306}, {1, 1}, {274, 484}}, // 3: Bottle.
	{1279, 267, 4, {1, 302}, {0, 1}, {0, 0}, 4, true}, // 4: Window.
	{164, 581, 0, {307, 308}, {1, 0}, {164, 570}}, // 5: Motorcycle.
	{0, 0, 7, {309, 310}, {1, 1}, {490, 493}, 3, true}, // 6: Stud.
	{0, 0, 4, {311, 312}, {0, 0}, {1329, 514}}, // 7: Remains Of Rocking Chair.
	{0, 0, 7, {313, 314}, {0, 1}, {29, 503}}, // 8: Piece Of Metal.
	{0, 0, 1, {315, 316}, {1, 0}, {335, 525}}, // 9: Barrel.
	{0, 0, 4, {317, 318}, {0, 0}, {993, 558}}, // 10: Barrel.
	{0, 0, 7, {319, 320}, {0, 0}, {1101, 298}}, // 11: Helicopter.
	{253, 418, 4, {321, 322}, {0, 0}, {245, 491}}, // 12: Can.
	{0, 0, 1, {323, 324}, {1, 0}, {786, 403}}, // 13: Bucket.
	{253, 418, 4, {1, 325}, {0, 0}, {253, 600}, 0, false, true}, // 14: Outside.
	{1053, 403, 3, {329, 329}, {1, 1}, {490, 493}, 0, false, true}, // 15: Stud (peek around the corner).
	{0, 0, 0, {0, 0}, {0, 0}, {0, 0}}, // 16: Beer Can.
	{0, 0, 0, {0, 0}, {0, 0}, {0, 0}}, // 17: Peanut Butter.
	{0, 0, 0, {0, 0}, {0, 0}, {0, 0}}, // 18: Foot Rest.
};

const RunawayResponse kResponses[] = {
	{5100, 301, 2, 0}, // Look at the path.
	{5100, 308, 16, 0}, // Use the motorcycle.
	{5100, 311, 18, 0}, // Look at the ants.
	{5100, 312, 19, 0}, // Use the ants.
	{5100, 316, 22, 0}, // Use the left barrel.
	{5100, 318, 24, 0}, // Use the right barrel.
	{5100, 319, 25, 0}, // Look at the helicopter.
	{5100, 320, 26, 0}, // Use the helicopter.
	{5100, 322, 8, 0}, // Take the beer can.
	{5100, 324, 28, 0}, // Use the bucket.
};

const RunawayItemAction kItemActions[] = {
	{5100, 2, 5, 327, true}, // Pry the footrest off the motorcycle.
	{5100, 2, 6, 330, false}, // Threaten Stud with the crowbar (restored content).
	{5100, 9, 6, 16, false}, // Offer the sleeping pill directly to Stud.
	{5100, 9, 12, 328, true}, // Put the sleeping pill in Stud's beer.
};

} // End of anonymous namespace

const RunawayRoom kRunawayScene5100 = {
	5100, 1880, 700, kHotspots, ARRAYSIZE(kHotspots), {{100, 100, 100}, {100, 95, 90}, {60, 55, 50}, {90, 85, 80}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}},
	Common::Point(1279, 267),
	kResponses, ARRAYSIZE(kResponses),
	kItemActions, ARRAYSIZE(kItemActions),
	nullptr, 0
};

namespace Runaway {

Scene5100::Scene5100(RunawayAudio &audio, RunawayInventory &inventory, const RunawayStrings &strings, RunawayGameType game) :
	RunawayRoomScene(audio, inventory, strings, game),
	_hangarSpeech(audio, _random) {
	_speechColors[kStud] = _speechColors[kStudJarReply] = 26;
	_speechColors[kLula] = 28;
}

byte Scene5100::actionCursor(byte id) const {
	return id == 2 ? (_desert.barnDoor == 1 ? 4 : 0) : RunawayRoomScene::actionCursor(id);
}

void Scene5100::setCameraX(int x) {
	// Keep the guard out of view until Brian enters or watches the spiked beer.
	if (!_desert.insideBarn && _desert.guard != 2 && _roomAction != 468 && _roomAction != 478) {
		x = _background.w - kRunawayScreenWidth;
	}
	RunawayRoomScene::setCameraX(x);
}

const char *Scene5100::actionCaptionVariant(byte id, bool look, byte item) const {
	if (!item && id == 2) {
		if (look && _desert.barnDoor) {
			return "inside";
		}
		if (!look && _desert.barnDoor) {
			return _desert.barnDoor == 2 ? "open" : "enter";
		}
	}
	return nullptr;
}

bool Scene5100::loadCustomResources() {
	_hangarSpeech.reset();
	return _beerAnimation.load(_archive, 4, 1) &&
		_footrestAnimation.load(_archive, 7, 27) &&
		_canAnimation.load(_archive, 8, 89) &&
		_studAnimation.load(_archive, 9, 151) &&
		_drowsyStudAnimation.load(_archive, 12, 126) &&
		_lulaAnimation.load(_archive, 16, 79);
}

bool Scene5100::adjustCustomWalkTargetToFloorMask(Common::Point &target) const {
	if (_desert.insideBarn) {
		target = Common::Point(253, 418);
		return true;
	}
	target.x = CLIP<int>(target.x, _desert.guard == 2 ? 141 : 1053, 1471);
	return false;
}

byte Scene5100::actorWalkZone() const {
	// The one-pixel-wide corridors can fall between Brian's rounded positions.
	for (int distance = 0; distance < _background.h; ++distance) {
		const int above = _position.y - distance, below = _position.y + distance;
		if (above >= 0 && above < _background.h) {
			const byte zone = _originalMaps[_mask[above * _background.w + _position.x]];
			if (zone)
				return zone;
		}
		if (below >= 0 && below < _background.h) {
			const byte zone = _originalMaps[_mask[below * _background.w + _position.x]];
			if (zone)
				return zone;
		}
	}
	return 0;
}

float Scene5100::actorHeight() const {
	if (_position.x < 480 && _position.y < 450)
		return 385;
	if (_position.y > 550)
		return 455;
	return _position.y * 0.668016195f + 87.591095f;
}

int Scene5100::sceneViewportYOffset() const {
	// The walk area extends 100 pixels below the painted hangar exterior.
	return 0;
}

void Scene5100::setupActorDepth(RunawayActor::RenderParams &params) const {
	const bool behindHangar = _desert.guard != 2 && actorWalkZone() == 3;
	params.depthY[1] = behindHangar ? 599 : 0;
	params.depthY[2] = behindHangar ? 599 : 303;
	params.depthY[3] = behindHangar ? 599 : 446;
	params.depthY[4] = 699;
}

RunawayRoomScene::ActionResult Scene5100::dispatchCustomSceneAction(uint16 action) {
	switch (action) {
	case 1: // The window and exit have no look response.
		break;
	case 302: // Go to the desert overview.
		leaveDesertRoom(5010);
		break;
	case 303: // Look through the barn doors.
		if (!_desert.barnDoor) {
			Common::Array<byte> frames;
			frames.push_back(1);
			for (uint i = 1; i <= 18; ++i) {
				frames.push_back(i);
			}
			for (uint i = 0; i < 12; ++i) {
				frames.push_back(18);
			}
			for (int i = 17; i >= 1; --i) {
				frames.push_back(i);
			}
			say(3);
			beginRoomAnimation(action, 11, 19, frames.data(), frames.size());
		} else {
			say(3, _desert.barnDoor == 1 ? 3 : 4);
		}
		break;
	case 1303: // Describe the hangar after peeking inside.
		_desert.barnDoor = 1;
		say(3, 1);
		say(3, 2);
		break;
	case 304: // Enter the hangar.
		say(4, _desert.barnDoor);
		if (_desert.barnDoor != 2) {
			deferDesertAction(404);
		}
		break;
	case 404: // Walk behind the barn doors.
		_desert.barnDoor = 1;
		_desert.insideBarn = 1;
		if (!applyCustomBackgroundPatches()) {
			error("Cannot load Runaway hangar interior");
		}
		updateMaps();
		walkHangar(Common::Point(680, 355), 0);
		deferDesertAction(414);
		break;
	case 414: // Approach Stud from inside the hangar.
		walkHangar(Common::Point(253, 418), 4);
		break;
	case 305: // Look at the peanut butter jar.
		say(10, _desert.peanutButter != 0);
		if (!_desert.peanutButter) {
			_desert.peanutButter = 1;
		}
		break;
	case 306: // Take the peanut butter jar.
		if (!_desert.peanutButter) {
			dispatchCustomSceneAction(305);
		}
		say(11);
		deferDesertAction(406);
		break;
	case 406: // Reach for the peanut butter jar.
		if (_desert.guard == 2) {
			_studStep = 240;
			_waitForStudSway = true;
		}
		beginActorAnimation(action, 76, 11, 8);
		break;
	case 1406: // Collect the jar and attract Stud's attention.
		_jarConversation = true;
		pickUp(19, 11, 1);
		_desert.peanutButter = 2;
		say(12, 0, false, kStudJarReply);
		deferDesertAction(416);
		return kBackgroundChanged;
	case 416: // Approach Stud to ask about the jar.
		walkTo(Common::Point(_hotspots[6].x, _hotspots[6].y), 7);
		deferDesertAction(426);
		break;
	case 426: // Learn about the ants from Stud.
		say(11, 2);
		say(12, 1, false, kStudJarReply);
		say(11, 3);
		say(12, 2, false, kStud);
		say(11, 4);
		say(12, 3, false, kStud);
		walkTo(_position, 1, true);
		deferDesertAction(436);
		break;
	case 436: // Brian looks at the broken rocking chair while Stud talks about it.
		say(12, 4, false, kStud);
		walkTo(_position, 7, true);
		deferDesertAction(446);
		break;
	case 446: // Face Stud again for Brian's reply.
		say(11, 5);
		deferDesertAction(456);
		break;
	case 456: // Finish learning about the ant trick from Stud.
		_jarConversation = false;
		_inventory.desert().antTrickKnown = 1;
		break;
	case 307: { // Look at the motorcycle.
		const byte variation = _random.getRandomBit();
		say(15, variation);
		if (variation) {
			_desert.motorcycleSeen = 1;
		}
		break;
	}
	case 309: // Look at Stud.
		say(5, _desert.insideBarn ? _random.getRandomNumber(3) : 4 + _random.getRandomBit());
		break;
	case 310: // Talk to Stud.
		say(6, !_desert.insideBarn);
		break;
	case 330: // Threaten the drugged Stud with the crowbar (restored content).
		if (_desert.guard == 2 && _restoredContent) {
			say(12, 7, false, 1);
		} else {
			executeItemAction(defaultItemAction(2, 6));
		}
		break;
	case 313: // Look at the loose footrest.
		if (!_desert.footrestSeen) {
			say(20);
			_desert.footrestSeen = 1;
		} else {
			say(172, 0, true);
		}
		break;
	case 314: // Take the footrest.
		if (!_desert.footrestSeen) {
			dispatchCustomSceneAction(313);
		}
		pickUp(21, 18, 0, true);
		_desert.footrest = 2;
		return kBackgroundChanged;
	case 315: // Look at the left barrel.
		say(21, _random.getRandomBit());
		break;
	case 317: // Look at the right barrel.
		say(23, _random.getRandomNumber(2));
		break;
	case 321: // Look at the beer can.
		say(7, _desert.beerSeen != 0);
		_desert.beerSeen = 1;
		break;
	case 323: // Look at the bucket.
		say(27, _random.getRandomBit());
		break;
	case 325: // Leave the hangar through the side entrance.
		walkHangar(Common::Point(680, 355), 0);
		deferDesertAction(425);
		break;
	case 425: // Walk outside the barn doors.
		walkHangar(Common::Point(1348, 332), 5);
		deferDesertAction(435);
		break;
	case 435: // Restore the exterior hangar map.
		_desert.insideBarn = 0;
		return kBackgroundChanged;
	case 327: // Pry the footrest off the motorcycle.
		if (_desert.footrest) {
			say(17, 2);
		} else {
			if (!_desert.motorcycleSeen) {
				say(15, 1);
				_desert.motorcycleSeen = 1;
			}
			say(17);
			byte brian[99] = {}, footrest[99] = {};
			for (uint i = 1; i < 78; ++i) {
				brian[i] = i - 1;
			}
			for (uint i = 78; i < 88; ++i) {
				brian[i] = 87 - i;
			}
			static const byte wobble[] = {1, 2, 3, 2, 1};
			for (uint i = 0; i < ARRAYSIZE(wobble); ++i) {
				footrest[59 + i] = wobble[i];
			}
			for (uint i = 73; i < ARRAYSIZE(footrest); ++i) {
				footrest[i] = i - 72;
			}
			beginRoomAnimation(action, 14, 77, brian, ARRAYSIZE(brian));
			setRoomAnimationOverlay(7, 27, footrest, ARRAYSIZE(footrest));
		}
		break;
	case 1327: // Finish loosening the footrest.
		_desert.footrest = 1;
		say(17, 1);
		return kBackgroundChanged;
	case 328: // Put the sleeping pill in Stud's beer.
		if (!_desert.guard) {
			say(9);
			_desert.guardWeaknessKnown = 1;
		} else if (_desert.guard == 1) {
			say(9, 1);
			deferDesertAction(548);
		}
		break;
	case 548: // Wait for the current can to land before reaching for the beer.
		if (_hangarThrowing) {
			_hangarThrowing = false;
			beginRoomAnimationRange(558, 8, 89, _hangarShotFrame, kCanThrows[_hangarShot][1], false, 60);
		} else {
			deferDesertAction(568);
		}
		break;
	case 1558: // The current throw has finished; Stud is still distracted.
	case 568: // Reach out and put the sleeping pill in the beer.
		beginRoomAnimation(328, 13, 38);
		break;
	case 1328: // Finish spiking Stud's beer.
		_inventory.remove(9);
		say(9, 2);
		deferDesertAction(578);
		break;
	case 578: // Glance at Stud before retreating.
		say(9, 3);
		deferDesertAction(428);
		break;
	case 428: // Retreat through the hangar after spiking the beer.
		walkHangar(Common::Point(680, 355), 0);
		deferDesertAction(438);
		break;
	case 438: // Return to the path while Stud comes back.
		walkHangar(Common::Point(1279, 267), 3);
		deferDesertAction(448);
		break;
	case 448: // Restore Stud at his post and approach the hiding place.
		_desert.guard = 0;
		_desert.insideBarn = 0;
		walkHangar(Common::Point(1053, 403), 3);
		deferDesertAction(458);
		return kBackgroundChanged;
	case 458: // Hide while waiting for the sleeping pill to work.
		say(9, 4);
		deferDesertAction(459);
		break;
	case 459: // Stud is already drinking as Brian peeks around the corner.
		_studStep = 129;
		_studElapsed = 0;
		beginRoomAnimationRange(458, 10, 29, 0, 18, true, 60);
		break;
	case 1458: { // Watch Stud finish the spiked beer.
		const uint count = 250 - _studStep;
		const Common::Array<byte> brian(count, 18);
		_panElapsed = 0;
		beginRoomAnimation(468, 9, 151, kStudFrames + _studStep, count);
		setRoomAnimationOverlay(10, 29, brian.data(), count);
		break;
	}
	case 1468: // Stud notices that the beer has made him dizzy.
		say(12, 6, false, kStud);
		holdRoomAnimation(478, 10, 29, 18);
		break;
	case 1478: { // Let the sleeping pill take effect.
		byte brian[112];
		memset(brian, 18, sizeof(brian));
		_desert.guard = 2;
		beginRoomAnimationRange(488, 12, 126, 0, 110, true, 60);
		_actionFrames.insert_at(0, 0);
		setRoomAnimationOverlay(10, 29, brian, ARRAYSIZE(brian));
		return kBackgroundChanged;
	}
	case 1488: // Emerge from the hiding place.
		beginRoomAnimationRange(498, 10, 29, 18, 28, true, 60);
		break;
	case 1498: // Approach the now harmless guard.
		walkTo(Common::Point(656, 600), 7);
		deferDesertAction(508);
		break;
	case 508: // Hear Stud's threats and decide to open the hangar.
		say(9, 5);
		_waitForStudSway = true;
		say(12, 5, false, kStud);
		say(9, 6);
		say(9, 7);
		deferDesertAction(518);
		break;
	case 518: // Approach the barn doors.
		walkTo(Common::Point(1259, 354), 7);
		deferDesertAction(528);
		break;
	case 528: // Open the hangar and mark the helicopter ready.
		_audio.playEffect(49);
		_desert.barnDoor = 2;
		_inventory.desert().helicopterReady = 1;
		AchMan.setAchievement("com.bulkypix.runaway.016");
		reviewDesertPlan(3);
		return kBackgroundChanged;
	case 340: // Abandon the distraction and return to cover outside.
		say(13);
		// Fall through.
	case 500: // Retreat when Lula and Stud finish their five throws.
		if (action == 500) {
			say(13, 2);
		}
		_pendingHotspot = 0;
		walkHangar(Common::Point(1279, 267), 3);
		deferDesertAction(510);
		break;
	case 510: // Let Stud resume guarding the hangar after a failed attempt.
		_desert.guard = 0;
		_desert.insideBarn = 0;
		walkHangar(Common::Point(1322, 339), 5);
		if (_hangarShotCount < 5) {
			deferDesertAction(520);
		}
		return kBackgroundChanged;
	case 520: // Confirm Stud's return after abandoning the distraction.
		say(13, 1);
		break;
	case 400: // Arrive with Lula and the concealed walkie-talkie.
		_desert.visited[6] = 1;
		_desert.insideBarn = 1;
		_desert.guard = 0;
		_hangarIntroduction = true;
		_position = Common::Point(253, 418);
		_walkPath.reset(_position);
		_facing = 4;
		_camera = Common::Point(0, 0);
		if (!_desert.lulaDistractedGuard) {
			say(94, 0, false, 1);
			say(95, 0, false, 2);
			holdRoomAnimation(405, 15, 16, 0);
		} else {
			say(95, 5, false, 2);
			say(94, 5, false, 1);
			say(95, 6, false, 2);
			holdRoomAnimation(440, 15, 16, 0);
		}
		return kBackgroundChanged;
	case 1405: // Brian coaches Lula over the radio.
	case 1425: // Give Lula her second radio cue.
		say(81, action == 1425);
		_hangarRadioStart = _now;
		holdRoomAnimation(action == 1405 ? 410 : 430, 15, 16, 0);
		break;
	case 1410: // Lula lowers her hand after each of Brian's instructions.
	case 1430: { // Lula lowers her hand after the second cue.
		const byte brian[12] = {};
		beginRoomAnimationRange(action == 1410 ? 420 : 435, 16, 79, 11, 0);
		setRoomAnimationOverlay(15, 16, brian, ARRAYSIZE(brian));
		break;
	}
	case 1420: // Compliment Stud's shooting and suggest a challenge.
		say(95, 1, false, 2);
		say(94, 1, false, 1);
		holdRoomAnimation(425, 15, 16, 0);
		break;
	case 1435: // Convince Stud to leave his post for the competition.
		say(95, 2, false, 2);
		say(94, 2, false, 1);
		say(95, 3, false, 2);
		holdRoomAnimation(440, 15, 16, 0);
		break;
	case 1440: { // Put away the radio as Lula walks off during Stud's reply.
		say(94, _desert.lulaDistractedGuard ? 6 : 3, false, 1);
		byte brian[60];
		for (uint i = 0; i < ARRAYSIZE(brian); ++i) {
			brian[i] = MIN<uint>(12 + i, 15);
		}
		beginRoomAnimationRange(450, 16, 79, 19, 78, true, 60);
		_actionParallel = true;
		setRoomAnimationOverlay(15, 16, brian, ARRAYSIZE(brian));
		break;
	}
	case 1450: // Stud follows Lula away from his beer.
		_audio.playFootstep(2, _random.getRandomBit(), 100, 100);
		_desert.guard = 1;
		beginRoomAnimation(460, 17, 52, nullptr, 0, false);
		return kBackgroundChanged;
	case 1460: // Lula demonstrates her shooting on the first visit.
		_audio.playFootstep(2, _random.getRandomBit(), 100, 100);
		if (_desert.lulaDistractedGuard) {
			deferDesertAction(490);
		} else {
			say(95, 4, false, 2);
			deferDesertAction(470);
		}
		break;
	case 1470: // Stud responds with a throw of his own.
		say(94, 4, false, 1);
		deferDesertAction(480);
		break;
	case 470: // Start Lula's demonstration throw.
	case 480: // Start Stud's answering throw.
		chooseCanThrow();
		beginRoomAnimationRange(action, 8, 89, _hangarShotFrame, kCanThrows[_hangarShot][1], false, 60);
		break;
	case 1480: // Finish the demonstration before returning control to Brian.
		deferDesertAction(490);
		break;
	case 490: // Give Brian five throws to spike the unattended beer.
		_hangarIntroduction = false;
		_desert.lulaDistractedGuard = 1;
		_hangarShotCount = 0;
		_hangarThrowing = false;
		say(14);
		startHangarSpeech(95, 10);
		break;
	case 600: // Notice the guard after reaching the corner on the first visit.
		say(0);
		deferDesertAction(610);
		break;
	case 610: // Peek around the corner on the first visit.
	case 329: { // Step out and back when trying to walk past Stud.
		byte frames[30];
		for (uint i = 0; i < ARRAYSIZE(frames); ++i) {
			frames[i] = i <= 18 ? i : i - 1;
		}
		beginRoomAnimation(action, 10, 29, frames, ARRAYSIZE(frames));
		break;
	}
	case 1329: // Decide against trying to pass Stud.
		say(1, _random.getRandomBit());
		break;
	case 1610: // Comment on Stud after peeking around the corner.
		say(0, 1);
		break;
	default:
		return kUnhandled;
	}
	return kHandled;
}

void Scene5100::runCustomEntrySequence() {
	if (_entryScene == 5101) {
		execute(400);
		return;
	}
	if (_entryScene == 5100) {
		if (!_desert.guard) {
			_studState = 0;
			_studStep = 130;
			_studElapsed = 0;
		}
		walkHangar(Common::Point(1053, 403), 3);
		if (!_desert.visited[6]) {
			_desert.visited[6] = 1;
			deferDesertAction(600);
		}
	}
}

Common::U32String Scene5100::hotspotName(byte id) const {
	if (id == 3 && _desert.peanutButter) {
		return RunawayRoomScene::hotspotName(17);
	}
	if (id == 8 && _desert.footrestSeen) {
		return RunawayRoomScene::hotspotName(18);
	}
	if (id == 12 && _desert.beerSeen) {
		return RunawayRoomScene::hotspotName(16);
	}
	return RunawayRoomScene::hotspotName(id);
}

bool Scene5100::applyCustomBackgroundPatches() {
	const uint mask = _desert.insideBarn ? 23 : _desert.guard == 2 ? 26 : 1;
	return loadRunawayWalkMap(_archive, _background.w, _background.h, _mask, _originalMaps, _walkRoutes, mask, mask + 2) &&
		(_desert.barnDoor != 2 || applyPatch(5)) && (_desert.peanutButter != 2 || applyPatch(6));
}

void Scene5100::applyCustomHotspotState() {
	_hotspots.assign(kHotspots, kHotspots + ARRAYSIZE(kHotspots));
	if (_desert.insideBarn) {
		_hotspots[6].x = 253;
		_hotspots[6].y = 418;
		_hotspots[6].facing = 4;
		_hotspots[14].action[1] = _desert.guard == 1 ? 340 : 325;
	} else if (_desert.guard == 2) {
		static const Common::Point positions[] = {
			{0, 0}, {1279, 267}, {1259, 354}, {271, 598}, {1279, 267},
			{164, 581}, {656, 600}, {1326, 459}, {164, 581}, {261, 595},
			{992, 460}, {1259, 354}, {253, 418}, {736, 444}
		};
		for (uint i = 1; i < ARRAYSIZE(positions); ++i) {
			_hotspots[i].x = positions[i].x;
			_hotspots[i].y = positions[i].y;
		}
	}
	for (uint i = 0; i < 256; ++i) {
		if (_desert.guard != 2 && _maps[i] == 3) {
			_maps[i] = 0;
		}
		byte &id = _maps[256 + i];
		if (((id == 4 || id == 12) && _desert.guard == 2) || (id == 8 && _desert.footrest != 1)) {
			id = 0;
		}
		if (id == 3 && _desert.peanutButter == 2) {
			id = 0;
		}
		if (id == 7 && _desert.peanutButter != 2) {
			id = 0;
		}
		if (id == 6 && _desert.guard == 1) {
			id = 14;
		}
	}
}

void Scene5100::walkHangar(Common::Point target, byte facing) {
	// Scripted entrances cross the floor that is blocked while the guard watches.
	walkTo(target, facing, false, true);
}

bool Scene5100::prepareSpeech(byte person) {
	if (_desert.guard == 2 && isStudSpeaker(person)) {
		if (_waitForStudSway && _studStep != kStudSwayEnd)
			return false;
		_waitForStudSway = false;
		_studStep = kStudSwayStart;
		_studElapsed = 0;
	}
	return true;
}

uint Scene5100::studFrame() const {
	if (_roomAction == 468 && drawingRoomAnimation()) {
		return _actionFrames[_actionStep];
	}
	if (_roomAction == 478) {
		return 150;
	}
	if (_desert.guard == 2) {
		// The drowsy idle rocks from frame 110 down to 65 and back again.
		return _studState == 2 ? 65 + ABS((int)_studStep - 206) : 110;
	}
	return kStudFrames[_studStep];
}

void Scene5100::updateStud(uint32 delta) {
	if (_studState != _desert.guard) {
		_studState = _desert.guard;
		_studStep = _desert.guard == 2 ? kStudSwayStart : 0;
		_studElapsed = 0;
	}
	if (_desert.guard == 1 || _hangarIntroduction || _roomAction == 468 || _roomAction == 478 ||
			_roomAction == 488 || _hospitalExit.scene || _inventoryOpen || isStudSpeaker(speaker()) ||
			(_jarConversation && !_waitForStudSway) || !_hangarSpeech.subtitle().empty()) {
		return;
	}
	_studElapsed += delta;
	while (_studElapsed >= 80) {
		_studElapsed -= 80;
		if (_desert.guard == 2) {
			// Finish the current sway before Stud raises his head to reply.
			if (_preparingSpeech && _studStep == kStudSwayEnd)
				return;
			if (++_studStep > kStudSwayEnd) {
				_studStep = kStudSwayStart;
				if (!speaking() && !_roomAction) {
					startHangarSpeech(93, _random.getRandomNumber(5));
					return;
				}
			}
		} else {
			_studStep = (_studStep + 1) % ARRAYSIZE(kStudFrames);
			playStudSound(_studStep);
			// Native 0x48f440 gives Stud a chance to speak after drinking or throwing.
			if ((_studStep == 129 || _studStep == 259) && !speaking() && !_roomAction && !_random.getRandomBit()) {
				startHangarSpeech(_studStep == 129 ? 91 : 92, _random.getRandomNumber(2));
				return;
			}
		}
	}
}

void Scene5100::playStudSound(uint step) {
	for (uint i = 0; i < ARRAYSIZE(kStudSounds); ++i) {
		if (step == kStudSounds[i].step)
			_audio.playEffectAt(kStudSounds[i].cue, Common::Point(kStudSounds[i].x, 200), kStudSounds[i].volume);
	}
}

void Scene5100::chooseCanThrow() {
	const byte previous = _hangarShot;
	do {
		_hangarShot = _random.getRandomNumber(ARRAYSIZE(kCanThrows) - 1);
	} while (_hangarShot == previous);
	_hangarShotFrame = kCanThrows[_hangarShot][0];
}

void Scene5100::startHangarSpeech(uint16 cue, byte variation) {
	_hangarCue = _text.stageCue(cue, variation);
	_hangarLine = 0;
	if (_hangarCue.valid()) {
		showHangarSpeechLine(_speechColors[cue == 95 ? kLula : kStud]);
	}
}

void Scene5100::showHangarSpeechLine(byte color) {
	const Common::U32String text(_text.largeTextRecord(_hangarCue.textRecordId + _hangarLine), _strings.codePage());
	const uint16 sample = _hangarCue.voiceSampleId + _hangarLine;
	if (_desert.guard == 1) {
		// Lula and Stud call from offscreen while Brian can still be speaking.
		const Common::Point position(_hangarShotCount ? _audio.listenerPosition() - 1500 : 0, 200);
		_hangarSpeech.startBackground(text, sample, _now, color, 2, position);
	} else {
		_hangarSpeech.start(text, sample, false, _now, color);
	}
}

void Scene5100::handleAnimationFrameHook() {
	static const AnimationFootstep lulaSteps[] = {
		{26, 800}, {35, 700}, {44, 600}, {53, 500}, {62, 400}, {71, 300}
	};
	static const AnimationFootstep studSteps[] = {
		{19, 512}, {30, 500}, {37, 400}, {44, 300}, {51, 200}
	};
	if (_roomAction == 327 && _actionStep == 58) {
		// The crowbar hits just before the footrest starts to wobble.
		_audio.playEffectAt(50, Common::Point(195, 200));
	} else if (_roomAction == 328 && _actionStep == 21) {
		_audio.playEffect(39, 80);
	}
	if (_roomAction == 450) {
		playAnimationFootsteps(_actionFrames[_actionStep], 2, lulaSteps, ARRAYSIZE(lulaSteps));
	} else if (_roomAction == 460) {
		playAnimationFootsteps(_actionStep, 2, studSteps, ARRAYSIZE(studSteps));
	}
	if ((_roomAction == 329 || _roomAction == 458 || _roomAction == 498 || _roomAction == 610) &&
			(_actionFrames[_actionStep] == 10 || _actionFrames[_actionStep] == 28)) {
		const byte volume = CLIP<int>((int)(actorHeight() * 100 / 455), 0, 100);
		_audio.playFootstep(2, _random.getRandomBit(), volume, _position.x);
	}
	if (_roomAction == 470 || _roomAction == 480 || _roomAction == 558) {
		const byte frame = _actionFrames[_actionStep];
		if (frame == 9 || frame == 32 || frame == 70 || frame == 84) {
			_audio.playEffect(43 + _random.getRandomNumber(2));
		}
	}
	if (_roomAction == 468) {
		playStudSound(_studStep + _actionStep);
	}
	if (_roomAction == 488 && _actionStep == 27) {
		_audio.playEffect(48, 75);
	}
}

void Scene5100::drawRoomComposite(Graphics::ManagedSurface &viewport) {
	const uint frame = studFrame();
	const bool guardAnimation = drawingRoomAnimation() && (_roomAction == 460 || _roomAction == 468 || _roomAction == 488);
	const bool studLine = isStudSpeaker(speaker());
	const bool studSpeaking = studLine || (_desert.guard != 1 && !_hangarSpeech.subtitle().empty());
	const byte studMouth = studLine ? speechFrame() : _hangarSpeech.frame(_now);
	if (!guardAnimation) {
		if (_desert.guard == 2) {
			const uint mouth = speaker() == kStudJarReply ? 111 : 118;
			const uint pose = studSpeaking ? mouth + studMouth % 6 : frame;
			_drowsyStudAnimation.draw(viewport, pose, _camera.x, -_camera.y);
		} else if (!_desert.guard) {
			uint pose = _hangarIntroduction ? 92 : frame;
			if (studSpeaking) {
				pose = 92 + studMouth % 6;
			}
			_studAnimation.draw(viewport, pose, _camera.x, -_camera.y);
		}
	}
	if (_desert.guard != 2 && (_desert.guard || _hangarIntroduction || (frame >= 82 && frame <= 92))) {
		_beerAnimation.draw(viewport, 0, _camera.x, -_camera.y);
	} else if (!_desert.guard && studSpeaking) {
		// The talking frames contain the can even after Stud has thrown it.
		const Common::Rect beer(225, 284, 269, 337);
		viewport.blitFrom(_background, beer, Common::Point(beer.left - _camera.x, beer.top - _camera.y));
	}
	if (_desert.footrest < 2 && (!drawingRoomAnimation() || _roomAction != 327)) {
		_footrestAnimation.draw(viewport, _desert.footrest ? 26 : 0, _camera.x, -_camera.y);
	}
}

void Scene5100::drawRoomAnimation(Graphics::ManagedSurface &viewport) {
	if (_hangarIntroduction && _actionHoldSpeech) {
		static const byte mouth[] = {18, 13, 14, 15, 16, 17};
		const bool coaching = _roomAction == 410 || _roomAction == 430;
		// After Lula speaks, she keeps her closed-mouth pose for Stud's reply.
		uint lulaFrame = _roomAction == 405 ? 0 : mouth[0];
		if (coaching)
			lulaFrame = MIN<uint32>(12, (_now - _hangarRadioStart) / 80);
		else if (speaker() == 2)
			lulaFrame = mouth[speechFrame() % ARRAYSIZE(mouth)];
		_actionAnimation.draw(viewport, coaching ? speechFrame() : 0, _camera.x, -_camera.y);
		drawRoomComposite(viewport);
		_lulaAnimation.draw(viewport, lulaFrame, _camera.x, -_camera.y);
		return;
	}
	const bool lula = _roomAction == 420 || _roomAction == 435 || _roomAction == 450;
	const bool stud = _roomAction == 468 || _roomAction == 488;
	if (lula || stud) {
		// Brian's radio/peeking overlay belongs behind the other characters.
		_secondaryAnimation.draw(viewport, _secondaryFrames[_actionStep], _camera.x, -_camera.y);
	} else if (_actionHidesActor) {
		RunawayRoomScene::drawRoomAnimation(viewport);
	}
	if (stud) {
		_actionAnimation.draw(viewport, _actionFrames[_actionStep], _camera.x, -_camera.y);
	}
	drawRoomComposite(viewport);
	if (lula || !_actionHidesActor) {
		// Lula, the departing Stud and the flying cans are in front of the props.
		_actionAnimation.draw(viewport, _actionFrames[_actionStep], _camera.x, -_camera.y);
	}
}

void Scene5100::advanceCustomGameplayLoop(uint32 delta) {
	if (_roomAction == 468 && drawingRoomAnimation()) {
		_panElapsed += delta;
		setCameraX(_camera.x - 16 * (int)(_panElapsed / 10));
		_panElapsed %= 10;
	}
	if (!_hangarSpeech.subtitle().empty() && _hangarSpeech.finished(_now)) {
		if (++_hangarLine < MAX<uint>(1, _hangarCue.continuationCount)) {
			showHangarSpeechLine(_hangarSpeech.subtitleColor());
		} else {
			stopAmbientSpeech();
		}
	}
	updateStud(delta);
	const uint frame = studFrame();
	// Stud discards the spiked can before the pill takes effect.
	byte canHotspot = _desert.guard == 2 ? 0 : 12;
	if (!_desert.guard && (frame < 82 || frame > 92)) {
		canHotspot = 14;
	}
	for (uint i = 0; i < 256; ++i) {
		if (_originalMaps[256 + i] == 12) {
			_maps[256 + i] = canHotspot;
		}
	}
	if (_desert.guard != 1 || _hangarIntroduction || _hospitalExit.scene || _inventoryOpen) {
		return;
	}
	if (!_hangarThrowing) {
		if (_roomAction || _headMovement.active() || !_hangarSpeech.subtitle().empty())
			return;
		chooseCanThrow();
		_hangarShotElapsed = 0;
		_hangarThrowing = true;
		return;
	}
	_hangarShotElapsed += delta;
	while (_hangarShotElapsed >= 40) {
		_hangarShotElapsed -= 40;
		if (++_hangarShotFrame > kCanThrows[_hangarShot][1]) {
			_hangarThrowing = false;
			// A throw already in the air can land while Brian is spiking the beer or leaving.
			if (_roomAction)
				return;
			if (++_hangarShotCount == 5) {
				execute(500);
				return;
			}
			startHangarSpeech(_hangarShotCount & 1 ? 94 : 95, 7 + _random.getRandomNumber(4));
			return;
		}
		if (_hangarShotFrame == 9 || _hangarShotFrame == 32 || _hangarShotFrame == 70 || _hangarShotFrame == 84) {
			_audio.playEffect(43 + _random.getRandomNumber(2));
		}
	}
}

const RunawayHotspot *Scene5100::hotspot(byte id) const {
	return id && id < _hotspots.size() ? &_hotspots[id] : nullptr;
}

void Scene5100::drawCustomBackgroundComposite(Graphics::ManagedSurface &viewport) {
	if (!drawingRoomAnimation() && actorWalkZone() != 7) {
		drawRoomComposite(viewport);
	}
}

void Scene5100::drawCustomForegroundComposite(Graphics::ManagedSurface &viewport) {
	if (!drawingRoomAnimation() && actorWalkZone() == 7) {
		drawRoomComposite(viewport);
	}
	if (_desert.guard == 1 && !_hangarIntroduction && _hangarThrowing) {
		_canAnimation.draw(viewport, _hangarShotFrame, _camera.x, -_camera.y);
	}
}

void Scene5100::stopAmbientSpeech() {
	if (!_hangarSpeech.subtitle().empty()) {
		_hangarSpeech.stop();
	}
	_hangarCue = SceneSpeechCue();
	_hangarLine = 0;
}

const Common::U32String &Scene5100::subtitle() const {
	if (!_sequence.active() && !speaking()) {
		return _hangarSpeech.subtitle();
	}
	return RunawayRoomScene::subtitle();
}

byte Scene5100::subtitleColor() const {
	if (!_sequence.active() && !speaking()) {
		return _hangarSpeech.subtitleColor();
	}
	return RunawayRoomScene::subtitleColor();
}

} // End of namespace Runaway
} // End of namespace Hollywood
