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

#ifndef NGI_FULLPIPE_INVENTORYCONTROLLER_H
#define NGI_FULLPIPE_INVENTORYCONTROLLER_H

#include "ngi/scenecontroller.h"

namespace NGI {

/**
 * Android: CInventoryController (ISceneController), the controller of the inventory scene (SC_INV): the bar over the game scenes with the items and
 * the buttons of the map, the menu, the notebook and the skip buttons. Ported so far: OnShow and OnGuiEvent. The scroll animation of the bar
 * (OnUpdate, ScrollIn, ScrollOut, UpdateTaskButtons), OnRenderBottom/Top and the hit test are still done by the Inventory class and the engine loop.
 */
class InventoryController : public ISceneController {
public:
	explicit InventoryController(int sceneId);

	void onShow() override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_INVENTORYCONTROLLER_H
