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

byte RunawayEngine::breakers() const {
	if (!flag(kSeenBreakers))
		return kBarPower | kRestaurantPower | kMainPower | kHousePower | kShopPower;
	return flag(kBreakerSwitches);
}

const char *RunawayEngine::chapterTwoItem(byte id) const {
	if (id == kCigarHolder && (has(kChalk) || flag(kGaveChalk)))
		return "CHALK MOULD";
	if (id == kCigarHolder && flag(kChalkMould))
		return flag(kChalkMould) == 1 ? "CIGAR HOLDER WITH SAP" : "CIGAR HOLDER WITH TALCUM POWDER";
	static const char *const names[] = {
		"",
		"LITTLE DEMON",
		"METAL DETECTOR",
		"STEEL CABLE",
		"PHOTO STAND TOKEN",
		"CHALKBOARD",
		"PHOTOGRAPH OF PIGNON",
		"AOLANI",
		"BEER BOTTLE",
		"ROPE",
		"HAWAIIAN PHOTO SOUVENIR",
		"BOGUS LEG",
		"TOOL BOX",
		"BUTTER",
		"CIGAR HOLDER",
		"CHALK",
		"PAPER WITH COORDINATES",
		"GPS",
		"TALCUM POWDER",
		"BOOK OF SPELLS",
		"TURTLE SHELL",
		"DOCTORED PHOTO",
	};
	return id < ARRAYSIZE(names) ? names[id] : "";
}

void RunawayEngine::inspectChapterTwo(Item item) {
	showItem(item);
	uint variant = 0;
	switch (item) {
	case kLittleDemon:
		if (!flag(kGotToken))
			variant = randomVariant(2);
		else
			variant = flag(kGavePhoto) == 2 ? 4 : 2 + randomVariant(2);
		break;
	case kSteelCable:
		if (randomVariant(2))
			variant = flag(kBrokeBoard) ? 2 : 1;
		break;
	case kAolani:
		if (flag(kAskedHut) != 2)
			sayGlobal(157);
		variant = 1;
		break;
	case kCigarHolder:
		variant = flag(kChalkMould) ? 1 + flag(kChalkMould) : randomVariant(2);
		break;
	case kMetalDetector: case kBogusLeg: case kToolBox: case kButter: case kTalc:
		variant = randomVariant(2);
		break;
	default:
		break;
	}
	sayGlobal(150 + item, variant);
	hideItem(false);
}

void RunawayEngine::makeChalk() {
	sayGlobal(173, 2);
	sayGlobal(173, 3);
	changeFlag(kChalkMould, 0);
	showItem(kChalk);
	sayGlobal(173, 4);
	hideItem();
}

void RunawayEngine::combineChapterTwo(Item first, Item second) {
	// Only the metal detector's reply depends on which item was selected first.
	if (first == kMetalDetector) {
		sayGlobal(174);
		return;
	}

	if (first > second)
		SWAP(first, second);

	if (first == kLittleDemon && (second == kRope || second == kSteelCable))
		sayGlobal(176);
	else if ((first == kChalkboard && second == kAolani) || (first == kLittleDemon && second == kChalkboard) ||
			((first == kLittleDemon || first == kAolani) && (second == kChalk || second == kCoordinates || second == kSpellBook)))
		sayGlobal(175);
	else if (first == kCigarHolder && second == kTalc) {
		if (!flag(kKnowsChalk)) {
			sayGlobal(32, 1);
		} else if (has(kChalk) || flag(kGaveChalk) || flag(kChalkMould) == 2) {
			sayGlobal(173, 5);
			if (has(kChalk) || flag(kGaveChalk))
				sayGlobal(173, 6);
		} else {
			sayGlobal(173);
			sayGlobal(173, 1);
			if (flag(kChalkMould) == 1)
				makeChalk();
			else
				changeFlag(kChalkMould, 2);
		}
	} else if (first == kCoordinates && second == kGPS) {
		if (flag(kVisitedGraves)) {
			sayGlobal(32, 1);
		} else {
			// Brian enters the coordinates in the inventory. The middle part
			// plays twice, reversing between passes without repeating the ends.
			_commands.push({kPortraitPose, 2});
			sayGlobal(172);
			animate(kPortraitAnimation, 1, 9);
			_commands.push({kInventoryEffect, 20, 204});
			animate(kPortraitAnimation, 10, 29);
			animate(kPortraitAnimation, 28, 11);
			animate(kPortraitAnimation, 10, 43);
			animate(kPortraitAnimation, 0, 0);
			_commands.push({kPortraitPose, 0});
			sayGlobal(172, 1);
			_commands.push({kPortraitPose, 2});
			sayGlobal(172, 2);
			goTo(3161);
		}
	} else
		refuseItem();
}

bool RunawayEngine::playChapterTwoMovie(uint number) {
#ifdef USE_BINK
	Cutscene scene(*this);
	if (_room->id == kHighway) {
		if (!playTitle(_graphics[number], false)) {
			_commands.clear();
			return shouldQuit() || loadRoom(3191);
		}
		_audio.roomSound();
		return true;
	}
	if (_room->id == kColonel)
		return scene.colonelReply(number) || scene.skipped();
	if (number == 35 || number == 38 || number == 39)
		_audio.stopRoomSound();
	const bool result = scene.chapterTwoMovie(number) || scene.skipped();
	if (number == 31 && scene.skipped())
		_audio.playMusic(13);
	return result;
#else
	return false;
#endif
}

#ifdef USE_BINK
bool RunawayEngine::Cutscene::chapterTwoMovie(uint number) {
	_scene = _vm.speechRoom();
	_musicBank = "RESOURCE.M02";
	_effectsBank = "RESOURCE.S02";
	switch (number) {
	case 28:
		return openMovie("C28.001") && play(1, 784);
	case 30:
		return openMovie("C30.001") && play(1, 335);
	case 31: {
		static const Face faces[] = {{Common::Rect(563, 80, 651, 154), Common::Rect(), 31}};
		_poses = faces;
		if (!openMovie("C31.001") || !openFaces("C31.000") || !closeUp(1, 11, 0))
			return false;
		say(12);
		if (!closeUp(1, 13, 0))
			return false;
		say(14);
		say(_vm.flag(kLostAolani) ? 16 : 15, 24);
		// Both tracks run during the movie. The second fades up when control returns to the room.
		_audio.playMusic(12);
		_audio.crossfadeMusic(13, 6000, 3000);
		return play(1, 166);
	}
	case 34:
		if (!openMovie("C34.001") || !play(1, 11))
			return false;
		say(20);
		return !_skipped;
	case 35: {
		static const Face faces[] = {
			{Common::Rect(393, 302, 689, 577), Common::Rect(415, 216, 585, 289), 12},
			{Common::Rect(771, 225, 791, 244), Common::Rect(), 12},
			{Common::Rect(369, 242, 387, 259), Common::Rect(369, 232, 379, 240), 24}
		};
		static const Cue hut[] = {
			{275, 5010, 12}, {321, 5013, 24}, {496, 5014, 24}, {496, 5015, 12}, {496, 5016, 24},
			{496, 5017, 12}, {496, 5018, 24}, {496, 5019, 12}, {496, 5000, 22}, {496, 5020, 12}, {496, 5021, 24}
		};
		static const Cue conscience[] = {
			{1151, 5030, 39}, {1197, 5031, 39}, {1355, 5032, 40}, {1451, 5033, 39},
			{1491, 5034, 40}, {1557, 5035, 39}, {1676, 5036, 40}
		};
		static const Cue haircut[] = {
			{1882, 5050, 24}, {1951, 5051, 12}, {2031, 5052, 24}, {2031, 5053, 12}, {2031, 5054, 24},
			{2031, 5055, 24}, {2031, 5056, 12}, {2031, 5057, 24}, {2031, 5058, 12}, {2031, 5059, 24},
			{2031, 5060, 24}, {2031, 5061, 24}, {2031, 5062, 12}
		};
		static const Cue disguise[] = {
			{2361, 5070, 24}, {2361, 5071, 12}, {2361, 5072, 24}, {2361, 5073, 12},
			{2361, 5074, 24}, {2361, 5075, 24}, {2361, 5076, 12}
		};
		static const Cue goodbye[] = {{2534, 5077, 24}};
		static const Cue kiss[] = {{2736, 5080, 12}, {2768, 5081, 24}};
		_poses = faces;
		if (!openMovie("C35.001") || !openFaces("C35.000") || !play(1, 948, hut, ARRAYSIZE(hut)))
			return false;
		waitLine();
		if (!play(949, 1780, conscience, ARRAYSIZE(conscience)))
			return false;
		waitLine();
		if (!closeUp(1780, 5037, 0))
			return false;
		say(5038, 24);
		if (!play(1846, 2329, haircut, ARRAYSIZE(haircut)))
			return false;
		waitLine();
		if (!play(2330, 2527, disguise, ARRAYSIZE(disguise)))
			return false;
		waitLine();
		if (!play(2528, 2666, goodbye, ARRAYSIZE(goodbye)))
			return false;
		waitLine();
		if (!closeUp(2666, 5078, 1) || !closeUp(2666, 5079, 2) || !play(2731, 2808, kiss, ARRAYSIZE(kiss)))
			return false;
		waitLine();
		return !_skipped;
	}
	case 36:
		if (!openMovie("C36.001") || !play(1, 13))
			return false;
		if (_vm.flag(kSawPignon)) {
			say(9069, 18);
			say(8069);
		} else {
			say(8067);
			say(9067, 18);
		}
		return play(14, 16);
	case 38:
		return openMovie("C38.001") && play(1, 119);
	case 39: {
		static const Face faces[] = {{Common::Rect(408, 146, 463, 185), Common::Rect(409, 134, 443, 145), 33}};
		static const Cue book[] = {{2, 1811, 33}};
		static const Cue spell[] = {{68, 1813, 33}, {103, 1814, 33}};
		static const Cue lemons[] = {{186, 1815, 33}};
		static const Cue knife[] = {{224, 1816, 33}};
		static const Cue revival[] = {{279, 1823, 22}, {338, 1817, 12}};
		static const Cue goodbye[] = {{351, 1821, 12}};
		// The separate shot of Kai's book loops for the duration of his lines.
		auto readBook = [this]() {
			if (!openMovie("C39.002"))
				return false;
			do {
				if (!play(1, 40))
					return false;
			} while (_vm._speechIndex >= 0);
			return openMovie("C39.001");
		};
		_poses = faces;
		if (!openMovie("C39.001") || !openFaces("C39.000", 11) || !play(1, 66, book, ARRAYSIZE(book)))
			return false;
		waitLine();
		startLine(1812, 33);
		if (!readBook() || !play(67, 148, spell, ARRAYSIZE(spell)) || !readBook() || !play(149, 212, lemons, ARRAYSIZE(lemons)))
			return false;
		waitLine();
		if (!play(223, 278, knife, ARRAYSIZE(knife)) || !readBook() || !play(279, 348, revival, ARRAYSIZE(revival)))
			return false;
		waitLine();
		if (!closeUp(348, 1818, 0))
			return false;
		say(1819);
		if (!closeUp(348, 1820, 0) || !play(349, 376, goodbye, ARRAYSIZE(goodbye)))
			return false;
		waitLine();
		say(1822, 33);
		return !_skipped;
	}
	case 40: {
		static const Cue cues[] = {{11, 12, 12}, {12, 13, 12}};
		if (!openMovie("C40.001") || !play(1, 226, cues, ARRAYSIZE(cues)))
			return false;
		waitLine();
		return !_skipped;
	}
	case 320: {
		static const Cue cues[] = {{1, 2605, 12}, {45, 2606, 12}, {61, 2607, 12}, {184, 2608, 12},
			{218, 2609, 12}, {219, 2610, 12}, {326, 2611, 12}, {415, 2612, 12}};
		return openMovie("C32.001") && play(1, 434, cues, ARRAYSIZE(cues));
	}
	case 321: {
		static const Cue cues[] = {{437, 3001, 12}, {522, 3002, 12}, {597, 3003, 12}};
		return openMovie("C32.001") && play(437, 601, cues, ARRAYSIZE(cues));
	}
	case 290:
		return openMovie("C29.001") && play(1, 96);
	case 291:
		if (!openMovie("C29.001") || !play(97, 97))
			return false;
		say(3908);
		say(3909, 24);
		return play(98, 212);
	default:
		return false;
	}
}
#endif

void RunawayEngine::chooseChapterTwoTopic(const Topic &topic) {
	_page = topic.next;
	_room->scene.chooseTopic(*this, topic);
	if (_page != 255)
		converse(255);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
