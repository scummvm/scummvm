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

const Room kScene2190 = {kBlackboard, 1280, 720, 1, "RESOURCE.B19", 0, 0, 0};

void RunawayEngine::writeBoard() {
	const SceneId room = _state.room;
	const Common::Point camera = _camera;
	const Common::Point position = _state.position;
	const byte facing = _state.facing;
	enter(kBlackboard, Common::Point(), 0);
	if (_restoredContent)
		say(90, _random.getRandomNumber(2));

	// The game selects a subset of ideas but retains their order in the menu.
	Common::Array<Choice> options = {{93, 0}, {93, 3}, {93, 4}, {93, 5}, {93, 6}};
	const bool hollister = _state.flags[kSeenHollister];
	while (options.size() > (hollister ? 2u : 3u))
		options.remove_at(_random.getRandomNumber(options.size() - 1));
	if (hollister)
		options.insert_at(0, {93, 1});
	options.push_back({99, 0});
	while (running() && !options.empty()) {
		// Only the answers have speech. "Nothing" is automatic if it is the last choice.
		const int choice = options.size() == 1 ? 0 : choose(options, false, false);
		if (choice < 0)
			break;
		const Choice text = options.remove_at(choice);
		if (text.row == 99) {
			say(98, 0);
			break;
		}
		say(92, text.variant);
		if (text.variant == 1) {
			playMovie("DATAVB06.000");
			_state.flags[kBoardState] = 2;
			if (_restoredContent)
				say(92, 2);
			break;
		}
	}
	enter(room, position, facing);
	_camera = camera;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
