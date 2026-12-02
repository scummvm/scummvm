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

#include "common/textconsole.h"

#include "topgun/games/mol/smacker.h"

namespace Topgun {

static const char *const kSmackerFunctionNames[kSmackerFunctionCount] = {
	"SmackerSetupView",
	"SmackerPlayAnimation",
	"SmackerSetScreenRes",
	"SmackerUnload",
	"SmackerMessageBox",
	"SmackerRefresh"
};

SmackerPlugin::SmackerPlugin(PluginServices32 *host) : _host(host) {
}

SmackerPlugin::~SmackerPlugin() {
	delete _context;
}

bool SmackerPlugin::init() {
	_context = new SmackerContext();

	if (!initContext()) {
		freeContext();
		return false;
	}

	return true;
}

void SmackerPlugin::free() {
	freeContext();
}

int SmackerPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kSmackerFunctionCount; i++) {
		if (name == kSmackerFunctionNames[i])
			return i;
	}

	return -1;
}

int32 SmackerPlugin::callFunction(int function, const int32 *, uint32) {
	if (function < 0 || function >= kSmackerFunctionCount) {
		warning("SmackerPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	warning("SmackerPlugin::callFunction(): the function '%s' is not implemented", kSmackerFunctionNames[function]);
	return 0;
}

void SmackerPlugin::tick() {
	if (_context->playing)
		warning("SmackerPlugin::tick(): the function 'PlayNextFrame' is not implemented");
}

void SmackerPlugin::focusChanged(bool active) {
	_context->active = active;
}

bool SmackerPlugin::initContext() {
	_hasFocusCallback = true;
	_hasTickCallback = true;

	return true;
}

void SmackerPlugin::freeContext() {
	delete _context;
	_context = nullptr;
}

} // End of namespace Topgun
