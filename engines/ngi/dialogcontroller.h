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

#ifndef NGI_DIALOGCONTROLLER_H
#define NGI_DIALOGCONTROLLER_H

#include "common/scummsys.h"

namespace NGI {

class XmlNode;

/** CDialogController (CSingleton): the dialogs; only the scene node is read, untested */
class DialogController {
public:
	/** CDialogController::InitForScene (F6CDC): the DIALOGCONTROLLER attributes of a scene */
	void initForScene(const XmlNode &node, uint sceneId);
	/** CDialogController::AddDialogParts (F7670): the DIALOGPART children (CDialogPart F700C) */
	void addDialogParts(const XmlNode &node);
	/** CDialogController::Stop (F74EC): the part of the id, 0 is the current one */
	void stop(uint partId);
};

} // End of namespace NGI

#endif // NGI_DIALOGCONTROLLER_H
