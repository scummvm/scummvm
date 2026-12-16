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

#include "ngi/ngi.h"
#include "ngi/pilot7/framework.h"
#include "ngi/pilot7/module.h"

namespace NGI {

namespace Pilot7 {

class Module : public GameModule {
public:
	explicit Module(NGIEngine *vm) : GameModule(vm) {}

	bool doSetScene(const Entrance &entrance) override {
		return Pilot7::doSetScene(entrance);
	}

	bool canSaveGameState() override {
		return canSaveGame();
	}
};

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

} // End of namespace Pilot7

} // End of namespace NGI
