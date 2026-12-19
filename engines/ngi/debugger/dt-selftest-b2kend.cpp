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


#include "common/str.h"

#include "ngi/debugger/dt-internal.h"

namespace NGI {
namespace DT {

// the self tests of the stages 22 to 29, one file for each scene
bool selfTestB2kEnd(const Common::String &tool) {
	return selfTestB2k2887(tool) || selfTestB2k2886(tool) || selfTestB2k3242(tool) || selfTestB2k3290(tool) || selfTestB2k0106(tool) || selfTestB2k0106f(tool);
}

} // namespace DT
} // namespace NGI
