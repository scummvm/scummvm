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

namespace {

const uint32 kFirstCrewLine = 51006000;

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR", {497, 805}, {508, 602}, 301, 302, 0, 1, 4, 4, "ENTER THE CABIN"},
	{"WINDOW", {676, 791}, {706, 682}, 303, 304, 0, 0, 1, 2, "OPEN THE WINDOW"},
	{"WINDOW", {}, {284, 698}, 305, 306, 0, 0, 1, 2, "OPEN THE WINDOW"},
	{"PIRATES", {}, {512, 0}, 307, 308, 0, 0, 1, 3, "SPEAK WITH THE PIRATES"},
	{"BOTTLE", {}, {722, 0}, 309, 310, 0, 0, 1, 2, "TAKE THE HANGING BOTTLE"},
	{"SEA", {479, 787}, {479, 883}, 311, 312, -1, 0, 1, 4, "GO DOWN TO THE DINGHY"},
	{"SUNFLOWER SEED REMAINS", {263, 802}, {263, 550}, 313, 314, 0, 1, 1, 2, "SEARCH THROUGH SUNFLOWER SEED REMAINS"},
	{"RIGHT-HAND WINDOW SILL", {676, 791}, {676, 791}, 315, 316, 0, 0, 1, 2, "REMOVE NAIL FROM WINDOW SILL"},
	{"PORT", {122, 813}, {0, 900}, 317, 318, -1, -1, 1, 4, "THROW SELF INTO THE SEA AT PORT"},
	{"STARBOARD", {906, 756}, {1024, 900}, 319, 320, -1, -1, 1, 4, "THROW SELF INTO THE SEA AT STARBOARD"}
};

const ItemAction kItems[] = {
	{kGrog, 2, 330, "BREAK GLASS WITH #"},
	{kNail, 2, 331, "SCRATCH GLASS WITH THE NAIL"},
	{kPaperweight, 2, 330, "BREAK GLASS WITH #"},
	{kLetterOpener, 2, 330, "BREAK GLASS WITH #"},
	{kBoard, 2, 325, "RESTORE BOARD'S LOST HONOR BY RETURNING ITS STATUS AS A WINDOW SILL"},
	{kSoap, 2, 330, "BREAK GLASS WITH #"},
	{kGrog, 3, 330, "BREAK GLASS WITH #"},
	{kNail, 3, 331, "SCRATCH GLASS WITH THE NAIL"},
	{kPaperweight, 3, 330, "BREAK GLASS WITH #"},
	{kLetterOpener, 3, 330, "BREAK GLASS WITH #"},
	{kSoap, 3, 330, "BREAK GLASS WITH #"},
	{kDemonDog, 4, 328, "LOUDLY YELL \"LOOK WHAT I'VE DONE WITH YOUR MATE, YOU FILTHY SWINE!\""},
	{0, 4, 327, "SHOW # TO THE PIRATES"},
	{kGrog, 5, 321, "FILL THE HANGING BOTTLE WITH GROG"},
	{0, 6, 326, "THROW # ONTO THE DECK"},
	{kDemonDog, 7, 329, "GIVE SEED REMAINS TO DEMON DOG"},
	{kNail, 8, 323, "FIX WINDOW SILL USING THE NAIL"},
	{kPaperweight, 8, 322, "SMASH THE WINDOW SILL"},
	{kLetterOpener, 8, 324, "DETACH WINDOW SILL USING THE MULTI-PURPOSE LETTER-OPENER"},
	{0, 9, 326, "THROW # ONTO THE DECK"},
	{0, 10, 326, "THROW # ONTO THE DECK"}
};

void pourGrog(RunawayEngine &vm) {
	if (!vm.flag(kFullGrog)) {
		const uint variant = vm.pirateActions().bottle;
		vm.say(21, variant == 3 ? 2 : variant == 2 ? 3 : variant ? 1 + vm.randomVariant(2) : 0);
		if (variant == 3) {
			vm.delay(500);
			vm.say(21, 4);
		}
		return;
	}
	if (vm.flag(kFedParrot) != 3) {
		vm.say(21, 10);
		return;
	}
	if (vm.flag(kSill) == 1 || !vm.has(kFunnel)) {
		vm.say(21, vm.flag(kSill) == 1 ? 5 : 8);
		if (!vm.has(kFunnel)) {
			vm.delay(500);
			vm.say(21, 6);
			vm.delay(500);
			vm.say(21, 7);
		}
		return;
	}
	vm.say(21, 20);
	vm.approach(676, 791, 1);
	vm.animate(8, 81, 109);
	vm.animate(40, 0, 149);
	vm.animate(40, 150, 240, true);
	vm.reply(21, 21, 34);
	vm.animate(40, 241, vm.restoredContentEnabled() ? 271 : 311, true);
	vm.reply(21, 22, 17);
	if (vm.restoredContentEnabled()) {
		vm.animate(40, 272, 311, true);
		vm.reply(21, 23, 34);
	}
	vm.animate(8, 109, 136);
	vm.approach(623, 776, 4);
	vm.say(21, 24);
	vm.approach(623, 776, 0);
	vm.moveHead(RunawayHeadMovement::kUp, 1);
	vm.reply(21, 25, 17);
	vm.say(21, 26);
	vm.moveHead(RunawayHeadMovement::kUp, 1);
	vm.reply(21, 27, 34);
	vm.animate(8, 57, 80, true);
	for (uint i = 28; i <= 34; ++i) {
		if (i == 32)
			vm.delay(2000);
		vm.reply(21, i, i % 2 ? 34 : 17);
	}
	vm.changeFlag(kPiratesGone);
	vm.changeFlag(kFullGrog, 0);
	if (vm.restoredContentEnabled())
		vm.say(21, 40);
}

bool performAction(RunawayEngine &vm, uint action) {
	const byte sill = vm.flag(kSill);
	switch (action) {
	case 301: case 308: case 312: case 322: case 330:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 302:
		vm.goTo(5011);
		break;
	case 303: case 305:
		if (action == 305)
			vm.say(5);
		else if (!vm.flag(kSawWindow))
			vm.say(3);
		vm.say(3, sill == 1 ? 2 : 1);
		if (sill == 2 || action == 305)
			vm.say(3, 3);
		if (action == 303)
			vm.setFlag(kSawWindow);
		break;
	case 304: case 306: {
		const uint variant = vm.randomVariant(4);
		if (variant < 2)
			vm.say(4, variant);
		else if (variant == 2)
			vm.sayGlobal(1, 2);
		else
			vm.sayGlobal(25);
		break;
	}
	case 307:
		vm.moveHead(RunawayHeadMovement::kUp, 2);
		vm.say(7, vm.flag(kSawPirates) ? vm.randomVariant(3) : 0);
		vm.setFlag(kSawPirates);
		break;
	case 309:
		vm.say(9, vm.flag(kPiratesGone) ? 2 : vm.randomVariant(2));
		break;
	case 310:
		vm.say(10, (sill == 2 ? 2 : 0) + vm.randomVariant(2));
		break;
	case 311: {
		const uint variant = vm.flag(kSawDinghy) ? vm.randomVariant(3) : 0;
		if (!variant) {
			vm.approach(479, 787, 4);
			vm.animate(38, 0, 11);
		}
		vm.say(11, variant == 2 ? 2 : vm.flag(kSawDinghy) ? vm.randomVariant(2) : 0);
		if (!variant)
			vm.animate(38, 24, 31);
		vm.setFlag(kSawDinghy);
		break;
	}
	case 313:
		if (vm.flag(kSeedPile) == 2)
			vm.say(13, 2);
		else
			vm.say(13, vm.flag(kSeedPile) ? vm.randomVariant(2) : 0);
		break;
	case 314: {
		const bool five = vm.flag(kPiratesGone);
		if (vm.flag(kSeedPile) == (five ? 2 : 0)) {
			vm.say(14, five ? 4 : 0);
			vm.animate(28, 0, 48);
			vm.changeFlag(kFiveSeeds, five);
			vm.changeFlag(kSeedPile, five ? 3 : 1);
			vm.receive(kSeeds, 14, five ? 5 : 1);
		} else {
			vm.say(14, 2 + vm.randomVariant(2));
		}
		break;
	}
	case 315:
		vm.say(15, sill == 2);
		break;
	case 316:
		vm.say(16, vm.flag(kTriedSill));
		vm.setFlag(kTriedSill);
		break;
	case 317: case 319: {
		const bool port = action == 317;
		const uint variant = vm.flag(kSawSea) ? vm.randomVariant(5) : 0;
		if (variant == 4) {
			vm.say(port ? 17 : 19, port ? vm.randomVariant(4) : 0);
			break;
		}
		vm.approach(port ? 122 : 906, port ? 813 : 756, port ? 5 : 3);
		if (variant < 2) {
			vm.animate(port ? 22 : 26, 0, 11);
			vm.say(17, vm.flag(kSawSea) ? vm.randomVariant(3) : 0);
			vm.animate(port ? 22 : 26, 24, 31);
		} else {
			vm.animate(port ? 20 : 24, 0, 31);
			vm.say(port ? 17 : 19, port ? 3 : 1);
			vm.animate(port ? 20 : 24, 44, 53);
		}
		vm.setFlag(kSawSea);
		break;
	}
	case 318: case 320: {
		const uint variant = vm.flag(kTriedJump) ? vm.randomVariant(6) : 3;
		if (variant < 4)
			vm.say(18, variant);
		else
			vm.sayGlobal(variant == 4 ? 2 : 11);
		vm.setFlag(kTriedJump);
		break;
	}
	case 321:
		pourGrog(vm);
		break;
	case 323: case 325:
		if (!vm.has(kPaperweight)) {
			vm.say(action == 323 ? 23 : 25, action == 323);
		} else if (sill == 2 || (action == 325 && sill != 1)) {
			vm.say(23);
		} else {
			vm.approach(676, 791, 1);
			vm.say(action == 323 ? 23 : 24, 2);
			if (action == 323) {
				vm.animate(34, 0, 100);
				vm.changeFlag(kSill, 2);
				vm.sayGlobal(27);
			} else {
				vm.animate(30, 0, 77);
				vm.changeFlag(kSill, 2);
				vm.animate(30, 78, 95);
				vm.queueTake(kBoard);
				vm.say(25, 1);
			}
			vm.queueTake(kNail);
			vm.changeFlag(kTwoNails, 0);
			vm.approach(623, 776, 5);
		}
		break;
	case 324:
		vm.say(24, sill ? 2 : 0);
		vm.approach(676, 791, 1);
		if (sill)
			vm.changeFlag(kSill);
		vm.animate(sill ? 32 : 36, 0, sill ? 93 : 74);
		if (!sill)
			vm.changeFlag(kSill);
		vm.changeFlag(kTwoNails);
		vm.give(kNail);
		vm.receive(kBoard, 24, sill ? 3 : 1);
		vm.approach(623, 776, 5);
		break;
	case 326:
		switch (vm.randomVariant(3)) {
		case 0: vm.sayGlobal(17, vm.randomVariant(2)); break;
		case 1: vm.sayGlobal(14, vm.randomVariant(3)); break;
		case 2: vm.sayGlobal(25); break;
		}
		break;
	case 327:
		switch (vm.randomVariant(4)) {
		case 0: vm.say(27); break;
		case 1: vm.say(27, 1); break;
		case 2: vm.sayGlobal(11); break;
		case 3: vm.sayGlobal(2); break;
		}
		break;
	case 328: vm.sayGlobal(14, vm.randomVariant(3)); break;
	case 329: vm.say(29); break;
	case 331: vm.say(31); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene5020 = {
	kBalcony, 1024, 900, 42, {0, 0, 0, 260},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

void RunawayEngine::enterBalcony(uint entry) {
	_position = Common::Point(497, 805);
	_facing = 4;
	approach(479, 787, 4);
	if (entry == 5021) {
		animate(38, 0, 11);
		say(0, 50);
		animate(38, 24, 31);
		say(0, 51);
		say(0, 52);
		approach(497, 805, 1);
		goTo(5015);
	} else if (!flag(kVisitedBalcony)) {
		static const byte colors[] = {34, 17, 34, 34, 17, 17, 34, 17, 34, 34, 17, 17, 17, 34, 43};
		for (uint i = 0; i < ARRAYSIZE(colors); ++i) {
			if (i == 1 || i == 7) {
				if (i == 7) {
					approach(479, 787, 4);
					reach(2, 0);
				}
				approach(479, 787, 0);
				moveHead(RunawayHeadMovement::kUp, 2);
			} else if (i == 2) {
				changeFlag(kVisitedBalcony);
			} else if (i == 3) {
				animate(8, 1, 24, true);
			} else if (i == 12) {
				animate(8, 25, 54, true);
			}
			reply(0, i, colors[i]);
		}
		approach(479, 787, 4);
	} else if (flag(kPiratesGone)) {
		// The pirates finish eating while Brian is away from the balcony.
		if (flag(kSeedPile) == 1) {
			setFlag(kSeedPile, 2);
			if (_restoredContent)
				say(21, 41);
		}
	} else {
		const uint exchange = randomVariant(10);
		if (exchange < 3)
			startBackgroundDialogue(50200200 + exchange * 20, exchange == 1 ? 17 : 34, 2, exchange == 1 ? 34 : 17);
	}
	// The original stores the delay in a single byte of 80 ms ticks.
	_roomTimer = (byte)((20 + randomVariant(40)) * 12) * 80;
}

void RunawayEngine::initBalconyAnimations() {
	const uint first = randomVariant(8);
	for (uint i = 0; i < ARRAYSIZE(_balconyFrames); ++i) {
		if (flag(kVisitedBalcony) && !flag(kPiratesGone))
			_balconyFrames[i] = 0;
		else if (first >= ARRAYSIZE(_balconyFrames))
			_balconyFrames[i] = randomVariant(10) / 7;
		else
			_balconyFrames[i] = i < first ? 0 : randomVariant(_graphics[10 + 2 * i].frameCount());
	}
}

void RunawayEngine::advanceBalcony() {
	// Each layer runs to completion. The pirates' first exchange stops new
	// cycles until the bottle has been filled and the crew has gone.
	static const byte chances[] = {10, 12, 8, 6, 14};
	const bool active = !flag(kVisitedBalcony) || flag(kPiratesGone);
	for (uint i = 0; i < ARRAYSIZE(_balconyFrames); ++i) {
		byte &frame = _balconyFrames[i];
		if (frame || (active && !randomVariant(chances[i])))
			frame = (frame + 1) % _graphics[10 + 2 * i].frameCount();
	}
}

void RunawayEngine::updateBalconyDialogue(uint elapsed) {
	if (_entry != 5020 || flag(kPiratesGone) || _animation == 8 || _heldAnimation == 8) {
		if (_backgroundLine >= 0)
			stopBackgroundDialogue();
		return;
	}
	// Give scripted actions priority over the off-screen crew.
	const bool busy = _speechIndex >= 0 || !_commands.empty() || _animation || _pendingAction;
	if (busy && _backgroundLine >= 0 && _audio.lineId(_backgroundLine) >= kFirstCrewLine)
		stopBackgroundDialogue();
	if (_inventory || _roomTime % 80 >= elapsed)
		return;

	if ((_npcFrame > 0 && _npcFrame < 24) || (_npcFrame >= 25 && _npcFrame < 55)) {
		if (++_npcFrame == 55)
			_npcFrame = 0;
	}
	if (_backgroundLine >= 0) {
		const uint id = _audio.lineId(_backgroundLine);
		if (id >= 50200200 && id < 50200260 && _roomTime - _backgroundStart < 80)
			_npcFrame = (id / 10) % 2 ? 38 : 1;
		return;
	}
	if (busy)
		return;
	if (_roomTimer >= 80) {
		_roomTimer -= 80;
		return;
	}

	static const struct {
		byte line, color, count;
	} exchanges[] = {
		{30, 34, 2}, {32, 34, 2}, {34, 17, 1}, {35, 34, 1}, {36, 17, 1},
		{37, 34, 1}, {38, 17, 1}, { 9, 34, 2}, {39, 17, 1}, {40, 34, 1}
	};
	const uint choice = randomVariant(ARRAYSIZE(exchanges) + (_restoredContent ? 3 : 0));
	if (choice < ARRAYSIZE(exchanges)) {
		const auto &exchange = exchanges[choice];
		startBackgroundDialogue(50200000 + exchange.line * 10, exchange.color, exchange.count, 17);
	} else {
		// The off-screen crew have two short exchanges and a four-line breakfast joke.
		const uint crew = choice - ARRAYSIZE(exchanges);
		startBackgroundDialogue(kFirstCrewLine + crew * 1000, 34, crew == 2 ? 4 : 2, 17);
	}
	_roomTimer = (byte)((20 + randomVariant(40)) * 12) * 80;
}

void RunawayEngine::drawBalcony() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (anim == 40) {
		drawGraphic(6, 2);
		drawGraphic(8, 24);
		drawActor();
		return;
	}
	for (uint i = 0; i < ARRAYSIZE(_balconyFrames); ++i)
		drawGraphic(10 + 2 * i, _balconyFrames[i]);
	drawGraphic(6, flag(kSill));
	if (flag(kPiratesGone))
		drawGraphic(5);
	else
		drawGraphic(8, anim == 8 ? frame : _npcFrame);
	if (anim == 8) {
		drawBrian();
	} else if (!_animation && _speechIndex >= 0 && !_npcSpeaking &&
			(anim == 20 || anim == 22 || anim == 24 || anim == 26 || anim == 38)) {
		const uint pose = anim == 20 || anim == 24 ? 32 : 12;
		drawGraphic(anim, pose + _audio.mouth(_system->getMillis() - _speechStart));
	} else {
		drawActor();
	}
	drawGraphic(4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
