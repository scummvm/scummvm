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

#include "ngi/dialogcontroller.h"

namespace NGI {

// CDialogController::InitForScene (F6CDC)
void DialogController::initForScene(const XmlNode &node, uint sceneId) {
	warning("STUB/untested: CDialogController::InitForScene (F6CDC) is not ported");
}

// CDialogController::AddDialogParts (F7670)
void DialogController::addDialogParts(const XmlNode &node) {
	warning("STUB/untested: CDialogController::AddDialogParts (F7670) is not ported");
}

// CDialogController::Stop (F74EC)
void DialogController::stop(uint partId) {
	warning("STUB/untested: CDialogController::Stop (F74EC) is not ported");
}

} // End of namespace NGI
