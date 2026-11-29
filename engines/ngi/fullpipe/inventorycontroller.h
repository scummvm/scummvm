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

#include "common/array.h"

#include "ngi/scenecontroller.h"

namespace NGI {

class GuiElement;
class PictureObject;
class XmlNode;

/**
 * Android: CInventoryController (ISceneController), the controller of the inventory scene (the scene 0, CInventory): the bar over the game scenes with
 * the items and the buttons of the map, the menu, the notebook and the skip buttons. It scrolls the bar out of the screen for an arcade (ScrollOut,
 * ScrollIn, OnUpdate), darkens the bar (OnRenderBottom) and keeps the buttons of the tasks. The comments give the offsets of the fields in the original.
 * Not ported: the tutorials that OnUpdate starts (CTutorialManager::ActivateTutorial), the tutorial scene in OnRenderTop and the hint helper.
 */
class InventoryController : public ISceneController {
public:
	explicit InventoryController(int sceneId);

	void onShow() override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	void onUpdate(uint32 elapsed) override;
	void onRenderBottom(Common::Point scroll) override;
	void onRenderTop(Common::Point scroll) override;
	/** CInventoryController::Hit: the bar is hit above its lower edge while the arcade shows */
	bool hit(uint32 x, uint32 y) override;
	/** CInventoryController::SetXmlData and CleanXml: the saved state of the hints */
	void setXmlData(const XmlNode &node);
	void cleanXml();

	/** CInventoryController::ScrollIn / ScrollOut: the bar comes back / leaves the screen */
	void scrollIn() { _scrollState = 2; }
	void scrollOut() { _scrollState = 1; }
	/** HideTaskButtons, RemoveTaskButtons, UpdateTaskButtons: slide out right, forget, add/remove */
	void hideTaskButtons() { _hideTaskButtons = true; }
	void removeTaskButtons() { _taskButtons.clear(); }
	/** CInventoryController +12: the marker of the tutorial skip button is drawn (OnRenderTop) */
	void setHelperVisible(bool visible) { _helperVisible = visible; }
	void updateTaskButtons(GuiElement *button, bool add);

private:
	bool _helperVisible = false; // +12: the hint helper picture is drawn
	int _scrollState = 0; // +16: 0 on the screen, 1 leaving, 2 coming back, 3 out of the screen
	bool _showTaskButtons = false; // +20: the task buttons slide in
	bool _hideTaskButtons = false; // +21: the task buttons slide out
	Common::Array<GuiElement *> _taskButtons; // +24
	int _stateHintMap = 0; // +36
	int _stateHintNotebook = 0; // +40
	PictureObject *_helperPicture = nullptr; // +44
	float _scrollY = 0; // scene scroll (CScene +44) as float
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_INVENTORYCONTROLLER_H
