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

class Scene6040 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	int musicTrack(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void showFinneganMovie(RunawayEngine &vm, const char *file, bool intro = false);
	static void waitForScript(RunawayEngine &vm);
	static bool pitchSequel(RunawayEngine &vm);
	static void talkToFinnegan(RunawayEngine &vm);
};

static const Scene6040 kFinneganScene;

const Room kScene6040 = {kFinnegan, 1280, 720, 15, "RESOURCE.D04", 0, 1, 3, kFinneganScene};

void Scene6040::enter(RunawayEngine &vm, uint) const {
	byte *flags = vm._state.flags;
	vm.enter(kFinnegan, Common::Point(1175, 695), 7);
	if (!vm.running())
		return;
	vm._finneganTrophyFrame = vm._random.getRandomNumber(3);
	vm._npcFrame = flags[kMetFinnegan] ? 13 : 47;
	const RunawayWalkMap map(vm._background.w, vm._background.h, vm._mask, vm._maps, &vm._routes, RunawayWalkMap::kSequelZones);
	if (vm.hasItem(kTrophy)) {
		vm.walkSegment(map, Common::Point(543, 612), 7, vm.lineId(91, 5), true);
		vm.say(90, 20);
		vm.animate(13, 0, 20);
		vm.removeItem(kTrophy);
		flags[kGotScript] = 1;
		vm.say(91, 20, true);
		vm.say(91, 21, true);
		waitForScript(vm);
		if (!vm.running())
			return;
		vm.walkTo(543, 612, 7);
		vm.say(90, 23);
		vm.animate(14, 0, 12);
		vm.take(kScript, vm.lineId(90, 24));
		vm._state.facing = 4;
		if (vm.checkPlan())
			return;
		vm.say(90, 25);
	} else {
		if (!flags[kMetFinnegan]) {
			vm.walkSegment(map, Common::Point(543, 612), 7, vm.lineId(91, 0), true);
			showFinneganMovie(vm, "DATAVD70.000", true);
			vm.say(91, 2, true);
			vm.say(91, 3, true);
			vm.say(91, 4, true);
			flags[kMetFinnegan] = 1;
		} else {
			vm.animate(4, 0, 12);
			vm.walkTo(543, 612, 7);
			vm.say(92, 5);
			vm.say(91, 5, true);
		}
		talkToFinnegan(vm);
		vm.walkTo(1175, 695, 3);
	}
	vm.enter(kLadder);
}

void Scene6040::draw(RunawayEngine &vm) const {
	const uint tom = vm._npcFrame + (vm._npc && vm._speaking ? vm.mouthFrame() : 0);
	vm.drawAnimation(4, vm._animation == 4 ? vm._frame : tom);
	vm.drawAnimation(9, 0, true);
	vm.drawAnimation(7, vm._finneganTrophyFrame);
	if (vm._state.flags[kGotScript] && vm._animation != 13)
		vm.drawAnimation(11, 20);
	if (vm._animation == 13)
		vm.drawAnimation(11, vm._frame);
	if (vm._animation == 14)
		vm.drawAnimation(12, vm._frame);
	else if (vm._finneganTrophyFrame == 4 && !vm.hasItem(kScript))
		vm.drawAnimation(12, 0);
	if (vm._animation == 4)
		vm.drawPlayer();
	else if (vm._animation == 10 && !vm._frame)
		vm.drawAnimation(10, vm._speaking && !vm._npc ? vm.mouthFrame() : 0);
	else
		vm.drawActor();
}

float Scene6040::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = 0.316456f * pos.x + 628.165f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

int Scene6040::musicTrack(RunawayEngine &vm) const {
	return 8 + vm._random.getRandomBit();
}

void Scene6040::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{10, 40, 0}, {10, 48, 0}, {13, 11, 75},
		{14, 6, 0}, {14, 8, 76}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene6040::showFinneganMovie(RunawayEngine &vm, const char *file, bool intro) {
	if (intro) {
		vm.animate(4, 66, 78);
		vm._npcFrame = 79;
	} else {
		vm.animate(4, 32, 46);
		vm._npcFrame = 47;
	}
	vm.say(91, 1, true);
	if (!intro)
		vm.animate(4, 66, 78);
	vm.playMovie(file);
	vm.animate(4, 98, 109);
	vm._npcFrame = 13;
}

void Scene6040::waitForScript(RunawayEngine &vm) {
	// Tom writes in the dark. The second office background lights the seat on the right.
	vm.drawRoom();
	vm._music.setVolume(0);
	if (vm.fadeMovie(1300, false)) {
		vm.playEffect(77);
		vm.waitMovie(10000);
		vm._effect.stop();
	}
	vm._music.setVolume(100);
	vm._blackout = true;
	vm.say(91, 22, true);
	vm._blackout = false;
	if (!vm.running())
		return;
	if (!vm.loadBackground(kScene6040, 8)) {
		vm.fail("Cannot load the Runaway 3 office after Tom writes the script");
		return;
	}
	vm._finneganTrophyFrame = 4;
	vm._animation = 10;
	vm._frame = 0;
	vm.drawRoom();
	vm.fadeMovie(800, true);
	vm.say(90, 26);
	vm.animate(10, 23, 24);
	vm.animate(10, 25, 49, -1, vm.lineId(90, 27));
	vm._state.position = Common::Point(857, 584);
	vm._state.facing = 5;
	vm._walk.reset(vm._state.position);
}

bool Scene6040::pitchSequel(RunawayEngine &vm) {
	byte &progress = vm._state.flags[kStoryProgress];
	vm.inventoryLine(93, 8, true);
	while (vm.running() && progress < 2) {
		vm.say(94, progress ? 10 : 0);
		Common::Array<Choice> options;
		options.push_back({94, progress ? 11U : 1U});
		options.push_back({94, progress ? 12U : 2U});
		options.push_back({94, progress ? 15U : 4U});
		options.push_back({94, 5});
		while (vm.running() && !options.empty()) {
			const int idea = vm.chooseTopic(options);
			if (idea < 0)
				return false;
			if (idea == 5) {
				vm.say(95, 5, true);
				return true;
			}
			if (idea == 2 || idea == 12) {
				vm.say(95, progress ? 13 : 2, true);
				showFinneganMovie(vm, progress ? "DATAVD72.000" : "DATAVD71.000");
				vm.say(95, progress ? 14 : 3, true);
				++progress;
				break;
			}
			vm.inventoryLine(93, 17, true);
		}
	}
	return true;
}

void Scene6040::talkToFinnegan(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	const byte phase = flags[kChapter6Phase];
	// Tom offers the recap on the next visit after both pitches succeed.
	Common::Array<Choice> options;
	options.push_back({92, flags[kStoryProgress] < 2 ? 10U : 11U});
	if (phase == 1) {
		options.push_back({92, 12U + vm._random.getRandomBit()});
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
		options.push_back({92, vm._random.getRandomBit() ? 43U : 50U});
	else
		options.push_back({92, 45});
	if (phase == 2 && flags[kGotScript])
		options.push_back({92, 34});
	options.push_back({92, 60});

	while (vm.running() && !options.empty()) {
		const int selected = options.size() == 1 ? 0 : vm.choose(options, false, false);
		if (selected < 0)
			break;
		const uint topic = options.remove_at(selected).variant;
		vm.say(92, topic);
		if (topic == 10) {
			if (!pitchSequel(vm))
				break;
		} else if (topic == 11) {
			vm.say(93, 11, true);
			Common::Array<Choice> recap = {{94, 20}, {94, 22}, {94, 23}, {94, 24}};
			int movie = 0;
			while (vm.running() && !recap.empty()) {
				movie = vm.chooseTopic(recap);
				if (movie < 0 || movie == 24)
					break;
				vm.say(95, 20, true);
				showFinneganMovie(vm, movie == 20 ? "DATAVD70.000" : movie == 22 ? "DATAVD71.000" : "DATAVD72.000");
				vm.say(95, 21, true);
			}
			if (movie < 0)
				break;
		} else if (topic == 43) {
			vm.say(93, 43 + vm._random.getRandomBit(), true);
			flags[kAskedCans] = 1;
		} else if (topic == 50) {
			vm.say(93, 50 + vm._random.getRandomNumber(3), true);
		} else {
			vm.say(93, topic, true);
			if (topic == 20) {
				for (uint i = 21; i <= 25; ++i) {
					vm.say(92, i);
					vm.say(93, i, true);
				}
				flags[kAskedAboutJob] = 1;
				options.insert_at(selected, Choice(92, 30));
			} else if (topic == 30) {
				vm.say(92, 31);
				vm.say(93, 31, true);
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
	vm.say(98, 0);
	vm.say(99, 1, true);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
