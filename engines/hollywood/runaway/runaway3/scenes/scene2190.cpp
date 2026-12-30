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

class Scene2190 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
};

static const Scene2190 kBlackboardScene;

const Room kScene2190 = {kBlackboard, 1280, 720, 1, "RESOURCE.B19", 0, 0, 0, kBlackboardScene};

void Scene2190::enter(RunawayEngine &vm, uint) const {
	const SceneId room = vm._state.room;
	const Common::Point camera = vm._camera;
	const Common::Point position = vm._state.position;
	const byte facing = vm._state.facing;
	vm.enter(kBlackboard, Common::Point(), 0);
	if (vm._restoredContent)
		vm.say(90, vm._random.getRandomNumber(2));

	// The game selects a subset of ideas but retains their order in the menu.
	Common::Array<Choice> options = {{93, 0}, {93, 3}, {93, 4}, {93, 5}, {93, 6}};
	const bool hollister = vm._state.flags[kSeenHollister];
	while (options.size() > (hollister ? 2u : 3u))
		options.remove_at(vm._random.getRandomNumber(options.size() - 1));
	if (hollister)
		options.insert_at(0, {93, 1});
	options.push_back({99, 0});
	while (vm.running() && !options.empty()) {
		// Only the answers have speech. "Nothing" is automatic if it is the last choice.
		const int choice = options.size() == 1 ? 0 : vm.choose(options, false, false);
		if (choice < 0)
			break;
		const Choice text = options.remove_at(choice);
		if (text.row == 99) {
			vm.say(98, 0);
			break;
		}
		vm.say(92, text.variant);
		if (text.variant == 1) {
			vm.playMovie("DATAVB06.000");
			vm._state.flags[kBoardState] = 2;
			if (vm._restoredContent)
				vm.say(92, 2);
			break;
		}
	}
	vm.enter(room, position, facing);
	vm._camera = camera;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
