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

namespace Hollywood {
namespace Runaway2 {

void RunawayEngine::playHoundTune() {
	// The first seven parts can also be heard from the passage. The eighth
	// waits for Brian to enter the office. Later refrains never repeat in a row.
	const uint part = flag(kHoundTune);
	if (part < 7 || (part == 7 && _room->id == kOffice)) {
		_audio.playHumming(20 + part);
		setFlag(kHoundTune, part + 1);
		setFlag(kHoundRefrain, 0);
	} else {
		const bool refrain = !flag(kHoundRefrain) && randomVariant(2);
		_audio.playHumming(refrain ? 26 + randomVariant(3) : 20 + randomVariant(6));
		setFlag(kHoundRefrain, refrain);
	}
}

const char *RunawayEngine::chapterSixItem(byte id) const {
	static const char *const names[] = {
		"", "BOTTLE O' GROG", "SUNFLOWER SEEDS", "NAIL", "PAPERWEIGHT", "LETTER-OPENER",
		"CERTIFICATE FOR PIRATES OF LOW MORAL STANDING", "BOARD FROM WINDOW SILL", "GOLDEN IDOL",
		"DEMON DOG", "SEVEN-TAILED DRAGON'S TONGUE", "VOUCHER FOR HUGE TREASURE", "FUNNEL", "BAR OF SOAP"
	};
	if (id == kNail && flag(kTwoNails))
		return "PAIR OF NAILS";
	return id < ARRAYSIZE(names) ? names[id] : "";
}

uint RunawayEngine::chapterSixFrame(byte id) const {
	if (id == kGrog && !flag(kFullGrog)) return 13;
	if (id == kSeeds && flag(kFiveSeeds)) return 14;
	if (id == kNail && flag(kTwoNails)) return 15;
	if (id == kCertificate && flag(kSignedCertificate)) return 16;
	if (id == kDemonDog && flag(kCleanDog)) return 17;
	return id - 1;
}

void RunawayEngine::receive(Item item, uint row, uint variant, uint pose) {
	showItem(item, pose);
	say(row, variant);
	hideItem();
}

void RunawayEngine::inspectChapterSix(Item item) {
	uint row = 349 + item;
	uint variant = randomVariant(2);
	switch (item) {
	case kGrog:
		if (flag(kFullGrog))
			variant = 2;
		else if (flag(kPiratesGone))
			variant = 1;
		else if (variant)
			row = 19;
		break;
	case kSeeds:
		if (flag(kFiveSeeds)) variant = 2;
		break;
	case kNail:
		if (flag(kTwoNails)) variant += 2;
		break;
	case kPaperweight:
		if (!flag(kFree)) variant = 2;
		else if (!flag(kGuardGone)) variant = 0;
		break;
	case kLetterOpener: variant = flag(kFree) ? randomVariant(3) : 0; break;
	case kCertificate:
		if (flag(kSignedCertificate)) variant = 2;
		break;
	case kBoard: variant = variant ? 1 : 2 * randomVariant(2); break;
	case kDemonDog:
		if (flag(kCleanDog)) variant += 2;
		break;
	case kDragonTongue:
		if (!flag(kGuardGone)) variant = 0;
		break;
	default: break;
	}
	showItem(item);
	sayGlobal(row, variant);
	hideItem(false);
}

Combination RunawayEngine::chapterSixCombination(Item first, Item second) const {
	// Keep the original action numbers together with the cursor text for each pair.
	const Item a = MIN(first, second), b = MAX(first, second);
	if (a == kDemonDog && b == kSoap)
		return {70, first == kDemonDog && _strings.language() == Common::EN_ANY ? "UNLEASH RAGE ON DEMON DOG" : "LATHER UP DEMON DOG"};
	if (b == kDemonDog && (a == kPaperweight || a == kNail || a == kLetterOpener || a == kBoard))
		return {68, "UNLEASH RAGE ON DEMON DOG"};
	if (a == kDemonDog || b == kDemonDog)
		return {second == kDragonTongue ? 67u : 69u, first == kDemonDog ? "GIVE @ TO #" : "GIVE # TO @"};
	if (a == kPaperweight && b == kBoard)
		return {71, "USE # WITH @"};
	if (a == kGrog && (b == kSeeds || b == kNail || b == kCertificate || b == kVoucher))
		return {b == kSeeds || b == kNail ? 64u : 65u, first == kGrog ? "PUT @ IN #" : "PUT # IN @"};

	// The soap has replies for these tools, but uses the default verb.
	if (a == kPaperweight || b == kPaperweight || a == kBoard || b == kBoard) {
		const bool toolFirst = first == kPaperweight || first == kBoard;
		return {63, b == kSoap ? "USE # WITH @" : toolFirst ? "SMASH @ WITH #" : "SMASH # WITH @"};
	}
	if (a == kLetterOpener || b == kLetterOpener)
		return {66, b == kSoap ? "USE # WITH @" : first == kLetterOpener ? "STAB @ WITH #" : "STAB # WITH @"};
	if (a == kDragonTongue || b == kDragonTongue)
		return {67, b == kSoap ? "USE # WITH @" : first == kDragonTongue ? "TIE @ WITH #" : "TIE # WITH @"};
	return {1, "USE # WITH @"};
}

void RunawayEngine::chapterSixItemResponse(uint action) {
	switch (action) {
	case 1:
		refuseItem();
		break;
	case 63:
		sayGlobal(363, randomVariant(2) ? 0 : 1 + randomVariant(2));
		break;
	case 64: case 67:
		if (action == 64 || randomVariant(2)) {
			sayGlobal(20);
			sayGlobal(20, 1 + randomVariant(3));
		} else {
			sayGlobal(14, randomVariant(3));
		}
		break;
	case 65:
		if (randomVariant(2))
			sayGlobal(365, randomVariant(2));
		else
			sayGlobal(14, randomVariant(3));
		break;
	case 66:
		sayGlobal(randomVariant(2) ? 2 : 25);
		break;
	case 68:
		sayGlobal(368, randomVariant(2));
		break;
	case 69:
		if (randomVariant(2))
			sayGlobal(10);
		else
			sayGlobal(14, randomVariant(3));
		break;
	case 70:
		sayGlobal(370, flag(kCleanDog));
		break;
	case 71:
		sayGlobal(2);
		break;
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
