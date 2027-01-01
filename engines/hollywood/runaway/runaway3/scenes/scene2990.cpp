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

#include "gui/message.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

class Scene2990 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
};

static const Scene2990 kEndScene;

const Room kScene2990 = {kEnd, 1280, 720, 6, "RESOURCE.B99", 0, 1, 0, kEndScene};

void Scene2990::enter(RunawayEngine &vm, uint) const {
	vm.enter(kEnd, Common::Point(), 0);
}

void Scene2990::draw(RunawayEngine &vm) const {
	for (int i = 1; i <= 3; ++i)
		vm.drawAnimation(i + 2, vm._spot == i);
}

void Scene2990::performAction(RunawayEngine &vm, byte spot, Verb, byte) const {
	if (spot == 3) { // Close the demo end screen.
		vm._done = true;
	} else if (spot == 1 || spot == 2) { // Open the Runaway or Pendulo Studios website dialog.
		const char *url = spot == 1 ? "https://www.runaway-thegame.com/" : "https://www.pendulostudios.com/";
		GUI::MessageDialogWithURL dialog(Common::String(url), url);
		dialog.runModal();
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
