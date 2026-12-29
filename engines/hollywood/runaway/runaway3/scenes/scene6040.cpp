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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room kScene6040 = {kFinnegan, 1280, 720, 15, "RESOURCE.D04", 0, 1, 3};

void RunawayEngine::drawFinnegan() {
	const uint tom = _npcFrame + (_npc && _speaking ? mouthFrame() : 0);
	drawAnimation(4, _animation == 4 ? _frame : tom);
	drawAnimation(9, 0, true);
	drawAnimation(7, _finneganTrophyFrame);
	if (_state.flags[kGotScript] && _animation != 13)
		drawAnimation(11, 20);
	if (_animation == 13)
		drawAnimation(11, _frame);
	if (_animation == 14)
		drawAnimation(12, _frame);
	else if (_finneganTrophyFrame == 4 && !hasItem(kScript))
		drawAnimation(12, 0);
	if (_animation == 4)
		drawPlayer();
	else if (_animation == 10 && !_frame)
		drawAnimation(10, _speaking && !_npc ? mouthFrame() : 0);
	else
		drawActor();
}

void RunawayEngine::showFinneganMovie(const char *file, bool intro) {
	if (intro) {
		animate(4, 66, 78);
		_npcFrame = 79;
	} else {
		animate(4, 32, 46);
		_npcFrame = 47;
	}
	say(91, 1, true);
	if (!intro)
		animate(4, 66, 78);
	playMovie(file);
	animate(4, 98, 109);
	_npcFrame = 13;
}

void RunawayEngine::waitForScript() {
	// Tom writes in the dark. The second office background lights the seat on the right.
	drawRoom();
	_music.setVolume(0);
	if (fadeMovie(1300, false)) {
		playEffect(77);
		waitMovie(10000);
		_effect.stop();
	}
	_music.setVolume(100);
	_blackout = true;
	say(91, 22, true);
	_blackout = false;
	if (!running())
		return;
	if (!loadBackground(kScene6040, 8)) {
		fail("Cannot load the Runaway 3 office after Tom writes the script");
		return;
	}
	_finneganTrophyFrame = 4;
	_animation = 10;
	_frame = 0;
	drawRoom();
	fadeMovie(800, true);
	say(90, 26);
	animate(10, 23, 24);
	animate(10, 25, 49, -1, lineId(90, 27));
	_state.position = Common::Point(857, 584);
	_state.facing = 5;
	_walk.reset(_state.position);
}

void RunawayEngine::visitFinnegan() {
	byte *flags = _state.flags;
	enter(kFinnegan, Common::Point(1175, 695), 7);
	if (!running())
		return;
	_finneganTrophyFrame = _random.getRandomNumber(3);
	_npcFrame = flags[kMetFinnegan] ? 13 : 47;
	const RunawayWalkMap map(_background.w, _background.h, _mask, _maps, &_routes, 51);
	if (hasItem(kTrophy)) {
		walkSegment(map, Common::Point(543, 612), 7, lineId(91, 5), true);
		say(90, 20);
		animate(13, 0, 20);
		removeItem(kTrophy);
		flags[kGotScript] = 1;
		say(91, 20, true);
		say(91, 21, true);
		waitForScript();
		if (!running())
			return;
		walkTo(543, 612, 7);
		say(90, 23);
		animate(14, 0, 12);
		take(kScript, lineId(90, 24));
		_state.facing = 4;
		if (checkPlan())
			return;
		say(90, 25);
	} else {
		if (!flags[kMetFinnegan]) {
			walkSegment(map, Common::Point(543, 612), 7, lineId(91, 0), true);
			showFinneganMovie("DATAVD70.000", true);
			say(91, 2, true);
			say(91, 3, true);
			say(91, 4, true);
			flags[kMetFinnegan] = 1;
		} else {
			animate(4, 0, 12);
			walkTo(543, 612, 7);
			say(92, 5);
			say(91, 5, true);
		}
		talkToFinnegan();
		walkTo(1175, 695, 3);
	}
	enter(kLadder, Common::Point(784, 584), 3);
	walkTo(811, 561, 5);
}

bool RunawayEngine::pitchSequel() {
	byte &progress = _state.flags[kStoryProgress];
	inventoryLine(93, 8, true);
	while (running() && progress < 2) {
		say(94, progress ? 10 : 0);
		Common::Array<Choice> options;
		options.push_back({94, progress ? 11U : 1U});
		options.push_back({94, progress ? 12U : 2U});
		options.push_back({94, progress ? 15U : 4U});
		options.push_back({94, 5});
		while (running() && !options.empty()) {
			const int idea = chooseTopic(options);
			if (idea < 0)
				return false;
			if (idea == 5) {
				say(95, 5, true);
				return true;
			}
			if (idea == 2 || idea == 12) {
				say(95, progress ? 13 : 2, true);
				showFinneganMovie(progress ? "DATAVD72.000" : "DATAVD71.000");
				say(95, progress ? 14 : 3, true);
				++progress;
				break;
			}
			inventoryLine(93, 17, true);
		}
	}
	return true;
}

void RunawayEngine::talkToFinnegan() {
	byte *flags = _state.flags;
	const byte phase = flags[kChapter6Phase];
	// Tom offers the recap on the next visit after both pitches succeed.
	Common::Array<Choice> options;
	options.push_back({92, flags[kStoryProgress] < 2 ? 10U : 11U});
	if (phase == 1) {
		options.push_back({92, 12U + _random.getRandomBit()});
	} else if (phase == 2 && !flags[kGotScript]) {
		if (!flags[kNeedsScript])
			options.push_back({92, 14});
		else if (!flags[kAskedAboutJob])
			options.push_back({92, 20});
		else if (!flags[kAskedAboutTrophy])
			options.push_back({92, 30});
		else
			options.push_back({92, flags[kAskedAboutTheft] ? 33U : 32U});
	}
	if (phase == 1)
		options.push_back({92, 40});
	else
		options.push_back({92, phase == 2 && flags[kAskedAboutTheft] && !flags[kGotScript] ? 42U : 41U});
	if (phase < 3)
		options.push_back({92, _random.getRandomBit() ? 43U : 50U});
	else
		options.push_back({92, 45});
	if (phase == 2 && flags[kGotScript])
		options.push_back({92, 34});
	options.push_back({92, 60});

	while (running() && !options.empty()) {
		const int selected = options.size() == 1 ? 0 : choose(options, false, false);
		if (selected < 0)
			break;
		const uint topic = options.remove_at(selected).variant;
		say(92, topic);
		if (topic == 10) {
			if (!pitchSequel())
				break;
		} else if (topic == 11) {
			say(93, 11, true);
			Common::Array<Choice> recap = {{94, 20}, {94, 22}, {94, 23}, {94, 24}};
			int movie = 0;
			while (running() && !recap.empty()) {
				movie = chooseTopic(recap);
				if (movie < 0 || movie == 24)
					break;
				say(95, 20, true);
				showFinneganMovie(movie == 20 ? "DATAVD70.000" : movie == 22 ? "DATAVD71.000" : "DATAVD72.000");
				say(95, 21, true);
			}
			if (movie < 0)
				break;
		} else if (topic == 43) {
			say(93, 43 + _random.getRandomBit(), true);
			flags[kAskedCans] = 1;
		} else if (topic == 50) {
			say(93, 50 + _random.getRandomNumber(3), true);
		} else {
			say(93, topic, true);
			if (topic == 20) {
				for (uint i = 21; i <= 25; ++i) {
					say(92, i);
					say(93, i, true);
				}
				flags[kAskedAboutJob] = 1;
				options.insert_at(selected, Choice(92, 30));
			} else if (topic == 30) {
				say(92, 31);
				say(93, 31, true);
				flags[kAskedAboutTrophy] = 1;
				options.insert_at(selected, Choice(92, 32));
			} else if (topic == 32) {
				flags[kAskedAboutTheft] = 1;
				options.insert_at(selected, Choice(92, 33));
			} else if (topic == 33) {
				flags[kKnowsWinner] = 1;
			} else if (topic == 45) {
				flags[kAskedTomAboutBull] = 1;
			} else if (topic == 60) {
				return;
			}
		}
	}
	say(98, 0);
	say(99, 1, true);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
