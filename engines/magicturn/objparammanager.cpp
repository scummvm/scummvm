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

#include "common/file.h"
#include "common/textconsole.h"
#include "common/tokenizer.h"

#include "magicturn/objparammanager.h"

namespace MagicTurn {

ObjParamManager::ObjParamManager(const Common::Path &filename) {
	Common::File file;
	if (!file.open(filename))
		error("Could not open %s", filename.toString().c_str());

	while (!file.eos()) {
		const Common::String line = file.readLine();
		const size_t space = line.findFirstOf(" \t");
		if (space == 0 || space == Common::String::npos) // Comments start with a space
			continue;

		const Common::String object = line.substr(0, space);
		Common::StringTokenizer params(line.substr(space), ",");
		while (!params.empty()) {
			const Common::String param = params.nextToken();
			const size_t equals = MIN<size_t>(param.findFirstOf('='), param.size());
			Common::String name = param.substr(0, equals);
			name.trim();
			_params[object + ' ' + name] = param.substr(MIN<size_t>(equals + 1, param.size()));
		}
	}
}

float ObjParamManager::getObjParam(const Common::String &object, const Common::String &param, float defaultValue) const {
	return hasObjParam(object, param) ? atof(_params.getVal(object + ' ' + param).c_str()) : defaultValue;
}

} // End of namespace MagicTurn
