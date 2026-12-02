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

#include "topgun/games/mol/ydkj.h"

namespace Topgun {

static const char *const kYdkjFunctionNames[kYdkjFunctionCount] = {
	"YDKJ_Init",
	"YDKJ_Term",
	"YDKJ_CreateList",
	"YDKJ_DeleteList",
	"YDKJ_EmptyList",
	"YDKJ_RandomizeList",
	"YDKJ_Query",
	"YDKJ_GetListEntry",
	"YDKJ_GetListAnswer",
	"YDKJ_GetReplyEntry",
	"YDKJ_GetReplyAnswer"
};

YdkjPlugin::YdkjPlugin(PluginServices32 *host) : _host(host) {
}

YdkjPlugin::~YdkjPlugin() {
	delete _context;
}

bool YdkjPlugin::init() {
	_context = new YdkjContext();

	return true;
}

void YdkjPlugin::free() {
	freeContext();
}

int YdkjPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kYdkjFunctionCount; i++) {
		if (name == kYdkjFunctionNames[i])
			return i;
	}

	return -1;
}

int32 YdkjPlugin::callFunction(int function, const int32 *, uint32) {
	if (function < 0 || function >= kYdkjFunctionCount) {
		warning("YdkjPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	warning("YdkjPlugin::callFunction(): the function '%s' is not implemented", kYdkjFunctionNames[function]);
	return 0;
}

void YdkjPlugin::freeContext() {
	if (!_context)
		return;

	termDatabase();

	delete _context;
	_context = nullptr;
}

bool YdkjPlugin::termDatabase() {
	if (!_context->initialized)
		return false;

	_context->initialized = false;

	return true;
}

} // End of namespace Topgun
