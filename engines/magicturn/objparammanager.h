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

#ifndef MAGICTURN_OBJPARAMMANAGER_H
#define MAGICTURN_OBJPARAMMANAGER_H

#include "common/hash-str.h"
#include "common/path.h"

namespace MagicTurn {

/**
 * The drawing parameters of the models (dobjparm.txt) or of the house nodes (objparam.txt)
 *
 * Each line has a name followed by its parameters, for example "zherlok     loddis,        lodk = 4".
 */
class ObjParamManager {
public:
	explicit ObjParamManager(const Common::Path &filename);

	bool hasObjParam(const Common::String &object, const Common::String &param) const { return _params.contains(object + ' ' + param); }
	float getObjParam(const Common::String &object, const Common::String &param, float defaultValue) const;

private:
	Common::StringMap _params; // The keys are "object param"
};

} // End of namespace MagicTurn

#endif // MAGICTURN_OBJPARAMMANAGER_H
