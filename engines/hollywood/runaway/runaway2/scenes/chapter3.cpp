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

#include "hollywood/runaway/runaway2/cutscene.h"

namespace Hollywood {
namespace Runaway2 {

void RunawayEngine::talkBehindExit() {
	// The guards share a shuffled set of exchanges with the coliseum.
	if (!_guardTopics) {
		_guardTopics = 0x1ff;
		if (!flag(kVisitedColiseum))
			_guardTopics &= ~(1 << 6);
	}
	uint topic;
	do {
		topic = randomVariant(9);
	} while (!(_guardTopics & (1 << topic)));
	_guardTopics &= ~(1 << topic);
	startBackgroundDialogue(22100 + topic * 100, 34, 2, 17);
}

const char *RunawayEngine::chapterThreeItem(byte id) const {
	static const char *const names[] = {
		"", "CATALYZING GLOVE", "CARD", "NEURALIZER", "SUNGLASSES", "MARBLES", "ENVELOPE", "RING",
		"SOCKET CAM", "DUCT TAPE", "AMOEBA CHART", "WALKIE-TALKIE", "WHIP", "BOTTLE OF STENCHAZOL",
		"GLOVE", "ADELINA", "ULTRA-STRONG BAG", "PROBES"
	};
	if (id == kNeuralizer && flag(kExaminedNeuralizer))
		return "MARBLE CARRYING CASE";
	return id < ARRAYSIZE(names) ? names[id] : "";
}

uint RunawayEngine::chapterThreeFrame(byte id) const {
	if (id == kEnvelope && flag(kOpenedEnvelope))
		return 17;
	if (id == kStrongBag && flag(kSwappedSpider))
		return 18;
	if (id == kProbes && flag(kUnlockedPlatform))
		return 19;
	return id - 1;
}

void RunawayEngine::inspectChapterThree(Item item) {
	showItem(item);
	switch (item) {
	case kCatalyzingGlove:
		if (!flag(kTriedGlove))
			sayGlobal(200, randomVariant(2));
		else
			sayGlobal(200, randomVariant(5) ? 1 + randomVariant(2) : 0);
		break;
	case kCard:
		sayGlobal(201, flag(kUsedCard) ? randomVariant(2) : 0);
		break;
	case kNeuralizer:
		if (!flag(kErasedMemory))
			sayGlobal(202);
		else if (!flag(kPlacedMarbles))
			sayGlobal(202, 1);
		else if (!flag(kExaminedNeuralizer)) {
			sayGlobal(202, 2);
			setFlag(kExaminedNeuralizer);
		} else {
			sayGlobal(202, 3);
		}
		break;
	case kSunglasses:
		sayGlobal(203, !flag(kErasedMemory) ? 0 : has(kAmoebaChart) ? 2 : 1);
		break;
	case kEnvelope:
		if (!flag(kOpenedEnvelope)) {
			sayGlobal(205);
			hideItem(false);
			effect(145);
			delay(2000);
			changeFlag(kOpenedEnvelope);
			showItem(kRing, 3);
			sayGlobal(205, 1);
			hideItem(false);
			replyGlobal(205, 3, 12);
			delay(2000);
			replyGlobal(205, 4, 24);
			showItem(kEnvelope, 2);
			sayGlobal(205, 6);
			hideItem(false);
			movie(47);
			sayGlobal(205, 8);
			return;
		}
		sayGlobal(205, 9);
		break;
	case kRing: sayGlobal(206, flag(kOpenedBriefcase)); break;
	case kSocketCam: sayGlobal(207, randomVariant(2)); break;
	case kDuctTape: sayGlobal(208, flag(kCameraLoop) ? randomVariant(2) : 0); break;
	case kAmoebaChart: sayGlobal(209, !flag(kCoveVisits) && randomVariant(10) >= 7); break;
	case kWhip: sayGlobal(211, randomVariant(2)); break;
	case kStenchazol:
		sayGlobal(212, flag(kOpenedStenchazol) ? 1 + randomVariant(2) : flag(kDroveOffSoldiers) ? 3 : 0);
		break;
	case kWorkGlove: sayGlobal(213, randomVariant(2)); break;
	case kAdelina: sayGlobal(214, randomVariant(3)); break;
	case kStrongBag: sayGlobal(215, flag(kSwappedSpider) + randomVariant(2)); break;
	case kProbes:
		if (!flag(kUnlockedPlatform)) {
			sayGlobal(218, randomVariant(2));
		} else {
			sayGlobal(218, flag(kExaminedProbes) ? randomVariant(3) : 2);
			setFlag(kExaminedProbes);
		}
		break;
	default:
		sayGlobal(199 + item);
		break;
	}
	hideItem(false);
}

void RunawayEngine::combineChapterThree(Item first, Item second) {
	if ((first == kStenchazol && second == kProbes) || (first == kProbes && second == kStenchazol)) {
		if (flag(kOpenedStenchazol)) {
			sayGlobal(29);
			return;
		}
		showItem(kStenchazol);
		sayGlobal(216);
		if (!flag(kDroveOffSoldiers)) {
			delay(1000);
			sayGlobal(216, 1);
		}
		hideItem(false);
		effect(146);
		delay(1000);
		sayGlobal(216, 2);
		effect(147);
		delay(500);
		showItem(kStenchazol, 1);
		sayGlobal(216, 3);
		hideItem(false);
		setFlag(kOpenedStenchazol);
	} else {
		refuseItem();
	}
}

bool RunawayEngine::playChapterThreeMovie(uint number) {
#ifdef USE_BINK
	_audio.stopRoomSound();
	bool result;
	{
		Cutscene scene(*this);
		result = scene.chapterThreeMovie(number) || scene.skipped();
		if (number == 504)
			_gloveSound.stop();
	}
	_audio.roomSound();
	return result;
#else
	return false;
#endif
}

#ifdef USE_BINK

bool RunawayEngine::Cutscene::chapterThreeMovie(uint number) {
	_scene = _vm.speechRoom();
	_musicBank = "RESOURCE.M03";
	_effectsBank = "RESOURCE.S03";
	switch (number) {
	case 370: case 371: case 372: case 373: case 374: case 375: {
		if (number == 370 && !_vm.playTitle(_vm._graphics[14], false))
			return true;
		if (!openColonelMovie())
			return false;
		switch (number) {
		case 370: return closeUp(78, 1, 0) && play(1, _vm._npcHold);
		case 371: return closeUp(39, 12, 1);
		case 372:
			if (!play(39, 39))
				return false;
			say(32, 12);
			return closeUp(39, 33, 1) && play(40, 78) && closeUp(78, 34, 0);
		case 373:
			if (!closeUp(78, 42, 0))
				return false;
			wait(725);
			return closeUp(78, 43, 0);
		case 374: return closeUp(78, 50, 0);
		default: return play(79, 151) && closeUp(151, 53, 2);
		}
	}
	case 41: {
		Cue cues[3];
		uint count = 0;
		cues[count++] = {2, 4401, 12};
		if (_vm.restoredContentEnabled())
			cues[count++] = {482, 4408, 12}; // The display changes to CARD ACTIVATED.
		cues[count++] = {521, 4402, 12};
		return openMovie("G41.001") && play(1, 608, cues, count) &&
			openMovie("G41.002") && play(1, 240);
	}
	case 413: {
		const Cue cues[] = {{168, (uint16)(902 + _vm.randomVariant(2)), 12}};
		return openMovie("G41.003") && play(1, 240, cues, ARRAYSIZE(cues));
	}
	case 421: case 422:
		return openMovie(number == 421 ? "G42.001" : "G42.002") && play(1, 413);
	case 43: {
		static const Face faces[] = {{Common::Rect(690, 186, 948, 419), {}, 18}};
		_poses = faces;
		_scene = kHummers;
		music(15, 128);
		return openMovie("G43.001") && openFaces("G43.000", 64) && play(1, 197) && closeUp(197, 2006, 0);
	}
	case 44: {
		static const Cue cues[] = {{41, 9000, 29}, {131, 9001, 29}};
		return openMovie("G44.001") && play(1, 486, cues, ARRAYSIZE(cues));
	}
	case 451: {
		static const Cue cues[] = {{396, 4801, 12}};
		return openMovie("G45.001") && play(1, 429, cues, ARRAYSIZE(cues));
	}
	case 452: {
		const uint frame = _vm.flag(kVisitedHead) ? 2 : 1;
		if (!openMovie("G45.002") || !play(frame, frame))
			return false;
		const bool repeat = frame == 1 && _vm.flag(kTriedPlatform) && _vm.randomVariant(100) >= 30;
		say(2700 + (frame == 2 ? 2 : repeat));
		return !_skipped;
	}
	case 46: {
		static const Face faces[] = {
			{Common::Rect(474, 279, 494, 303), {}, 12},
			{Common::Rect(276, 277, 312, 309), Common::Rect(285, 266, 308, 274), 41}
		};
		_poses = faces;
		static const Cue start[] = {{146, 0, 41}, {718, 3, 41}};
		static const Cue end[] = {{1126, 12, 41}, {1126, 13, 12}};
		if (!openMovie("G46.001") || !openFaces("G46.000", 11) || !play(1, 1082, start, ARRAYSIZE(start)))
			return false;
		for (uint i = 4; i <= 11; ++i) {
			if (!closeUp(1082, i, i == 11 || i % 2 == 0 ? 1 : 0))
				return false;
		}
		return play(1093, 1478, end, ARRAYSIZE(end));
	}
	case 47: {
		_scene = 0;
		static const Cue cues[] = {{289, 2057, 24}};
		music(11, 128);
		return openMovie("G47.001") && play(1, 448, cues, ARRAYSIZE(cues));
	}
	case 481:
		return openMovie("G48.001") && play(1, 186);
	case 482: case 483:
		return openMovie(number == 482 ? "G48.002" : "G48.003") && play(1, 104);
	case 49: {
		static const Cue cues[] = {{26, 1102, 12}, {121, 1103, 12}};
		return openMovie("G49.001") && play(1, 151, cues, ARRAYSIZE(cues));
	}
	case 50:
		ambient(64, 64);
		if (!openMovie("G50.001") || !play(1, 101))
			return false;
		if (!_vm.flag(kUsedBall) && !_vm.has(kAmoebaChart))
			effect(68, 204);
		if (!_vm.flag(kUsedBall) && (!openMovie("G50.003") || !play(1, 66)))
			return false;
		if (_vm.has(kAmoebaChart)) {
			_vm._gloveMovie.reset(new Video::BinkDecoder());
			if (!_vm.openMovie(*_vm._gloveMovie, "DATAVG50.002") ||
					_vm._gloveMovie->getWidth() != _screen.w || _vm._gloveMovie->getHeight() != kRunawayViewportHeight)
				return false;
			_vm._gloveMovie->start();
			if (!_vm.flag(kUsedBall))
				_audio.play(_effectsBank, 68, Audio::Mixer::kSFXSoundType, _vm._gloveSound, 204, true);
			return true;
		}
		if (_vm.flag(kUsedBall) && (!openMovie("G50.002") || !play(1, 40)))
			return false;
		return openMovie("G50.004") && play(1, 43);
	case 504:
		_vm._gloveMovie.reset();
		_vm._gloveFrame = nullptr;
		return openMovie("G50.004") && play(1, 43);
	case 51: {
		_scene = 0;
		static const Cue cues[] = {{3, 2316, 28}};
		return openMovie("G51.001") && play(1, 248, cues, ARRAYSIZE(cues));
	}
	case 52:
		return openMovie("G52.001") && play(1, 248);
	case 53: {
		_scene = kOpening;
		static const Cue cues[] = {{161, 408, 28}};
		return openMovie("G53.001") && play(1, 279, cues, ARRAYSIZE(cues));
	}
	case 54: {
		_scene = 0;
		static const Cue cues[] = {{1, 2328, 36}, {118, 2351, 28}, {349, 2327, 28}};
		return openMovie("G54.001") && play(1, 355, cues, ARRAYSIZE(cues));
	}
	case 55: {
		static const Face faces[] = {
			{Common::Rect(390, 194, 436, 244), {}, 36},
			{Common::Rect(562, 193, 598, 250), {}, 28}
		};
		_poses = faces;
		static const Cue first[] = {{12, 5018, 36}, {13, 5019, 28}, {141, 5020, 12}, {336, 5025, 28}};
		static const Cue second[] = {{1, 5026, 12}};
		static const Cue last[] = {
			{186, 5027, 12}, {216, 5028, 29}, {384, 5029, 12}, {453, 5030, 12}, {731, 5031, 12},
			{887, 5035, 12}, {931, 5036, 29}, {985, 5037, 12}, {1057, 5038, 45}
		};
		if (!openMovie("G55A.001") || !openFaces("G55A.000", 10) ||
				!closeUp(1, 5015, 0) || !closeUp(1, 5016, 1) || !play(11, 11))
			return false;
		say(5017, 18);
		if (!play(12, 494, first, ARRAYSIZE(first)) || !openMovie("G55B.001") || !play(1, 40, second, ARRAYSIZE(second)))
			return false;
		static const Face escape[] = {{Common::Rect(390, 135, 606, 380), Common::Rect(397, 150, 594, 197), 12}};
		_poses = escape;
		return openMovie("G55C.001") && openFaces("G55C.000") && play(1, 1120, last, ARRAYSIZE(last)) &&
			closeUp(1120, 5039, 0) && play(1185, 1239);
	}
	default:
		return false;
	}
}

#endif

} // End of namespace Runaway2
} // End of namespace Hollywood
