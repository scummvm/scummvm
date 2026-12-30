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

class Scene7130 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	SceneId speechRoom(const RunawayEngine &vm) const override { return kStatueHead; }
};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}
};

static const Scene7130 kEscapeScene;

const Room kScene7130 = {
	kEscape, 1024, 600, 8, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kEscapeScene
};

void Scene7130::enter(RunawayEngine &vm, uint) const {
	vm.animate(6, 0, 106);
	vm.animate(4, 1, 10);
	for (uint i = 0; i <= 8; i += 2) {
		vm.effect(144);
		vm.say(50, i);
		vm.effect(143);
		if (i == 8)
			break;
		vm.animate(4, 11, 22);
		vm.animate(6, 118, i == 0 ? 122 : 121);
		vm.effect(89);
		vm.reply(50, i + 1, 18);
		vm.effect(88);
		vm.animate(4, 48, 57);
		vm.animate(6, 120, 117);
	}
	vm.animate(6, 121, 172);
	vm.movie(55);
	vm.goTo(2000);
}

void Scene7130::draw(RunawayEngine &vm) const {
	uint brian = vm._animation == 6 ? vm._animationFrame : vm._overlayFrame;
	uint oConnor = vm._animation == 4 ? vm._animationFrame : vm._npcFrame;
	if (vm._animation == 6 && vm._animationLast == 172) {
		// The radio close-up recedes as Brian starts moving again.
		const uint elapsed = (brian - 121) * 60 + MAX<int32>(0, vm._lastTick - vm._animationTick);
		oConnor = elapsed < 15 * 40 ? 33 + elapsed / 40 : 0;
	} else if (vm._speechIndex >= 0) {
		const uint mouth = vm._audio.mouth(vm._system->getMillis() - vm._speechStart);
		if (vm._npcSpeaking)
			oConnor = 22 + mouth;
		else
			brian = 106 + mouth;
	}
	vm.drawGraphic(6, brian);
	vm.drawGraphic(4, oConnor);
}

uint Scene7130::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 4)
		return 40;
	return kAnimationFrameTime;
}

void Scene7130::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{6, 1, 282, 0, {0, 10, 20, 30, 39, 146, 157, 167, 172}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{6, 60, 142, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void Scene7130::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 4)
		vm._npcFrame = vm._animationLast == 57 ? 10 : vm._animationLast;
	else
		vm._overlayFrame = vm._animationLast == 117 ? 106 : vm._animationLast;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
