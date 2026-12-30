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

#include "common/system.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

class Scene7100 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override { return 80; }
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kPatch}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation}, {14, RoomGraphic::kAnimation}
};

static const Scene7100 kArrivalScene;

const Room kScene7100 = {
	kArrival, 1024, 600, 16, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kArrivalScene
};

void Scene7100::enter(RunawayEngine &vm, uint) const {
	// Match the colonel's turn to the last frame of the opening close-up.
	vm._npcHold = 15 + vm.randomVariant(10);
	vm.movie(370);
	vm.animate(5, vm._npcHold / 2, 20);
	vm.reply(0, 2, 36);
	vm.say(0, 3);
	vm.reply(0, 4, 36);
	vm.animate(5, 19, 0);
	vm.reply(0, 5, 36);
	vm.animate(5, 1, 20, true);
	vm.say(0, 10);
	vm.reply(0, 11, 36);
	vm.movie(371);
	vm.say(0, 13);
	vm.animate(5, 19, 0);
	vm.delay(2000);
	vm.reply(0, 14, 36);
	vm.animate(5, 1, 20);
	vm.reply(0, 15, 36);
	vm.reply(0, 20, 37);
	vm.reply(0, 21, 36);
	vm.delay(1000);
	vm.reply(0, 22, 36);
	vm.animate(5, 19, 0, true);
	vm.say(0, 23);
	vm.animate(10, 11, 24);
	vm.reply(0, 24, 36);
	vm.say(0, 25);
	vm.animate(5, 1, 20);
	vm.delay(3000);
	vm.reply(0, 30, 36);
	vm.say(0, 31);
	vm.movie(372);
	vm.animate(5, 0, 0);
	vm.say(0, 35);
	vm.delay(4000);
	vm.animate(5, 1, 20);
	vm.reply(0, 40, 36);
	vm.say(0, 41);
	vm.movie(373);
	vm.animate(12, 0, 65);
	vm.animate(12, 66, 152, true);
	vm.reply(0, 44, 41);
	vm.reply(0, 45, 36);
	vm.movie(374);
	if (vm._restoredContent) {
		vm.animate(5, 30, 67, true);
		vm.say(0, 51);
		vm.reply(0, 52, 41);
	}
	vm.movie(375);
	vm.goTo(7020);
}

void Scene7100::advance(RunawayEngine &vm) const {
	vm._npcBlink = !vm._npcBlink && vm._animation != 10 && vm._animation != 12 && vm._overlayFrame != 152 && !vm.randomVariant(25);
}

void Scene7100::draw(RunawayEngine &vm) const {
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	vm.drawGraphic(8, vm._roomTime / 80);
	vm.drawGraphic(7);
	// Brian and Chapman are behind the desk. Kordsmeier is in front of it.
	if (vm._animation == 12 || vm._overlayFrame == 152)
		vm.drawGraphic(12, vm._animation == 12 ? vm._animationFrame : 152);
	else if (vm._animation == 10)
		vm.drawGraphic(10, vm._animationFrame);
	else {
		vm.drawGraphic(10, vm._overlayFrame + (vm._npcSpeaking ? 0 : mouth));
		if (vm._npcBlink)
			vm.drawGraphic(10, vm._overlayFrame + 9);
	}
	vm.drawGraphic(4);
	if (vm._animation == 5)
		vm.drawGraphic(5, vm._animationFrame);
	else
		vm.drawGraphic(5, vm._npcFrame + (vm._npcFrame == 20 && vm._npcSpeaking && vm._speechColor == 36 ? mouth : 0));
}

void Scene7100::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{12, 7, 428, 0, {6, 16, 26, 36, 46, 56}},
		{12, 7, 480, 1000, {69, 77}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{5, 45, 25, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void Scene7100::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 5)
		vm._npcFrame = vm._animationLast;
	else
		vm._overlayFrame = vm._animationLast;
}

int Scene7100::actorHeight(const RunawayEngine &, Common::Point p) const {
	return 265 + (p.y - 370) * 150 / 130;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
