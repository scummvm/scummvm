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

#ifndef NGI_FULLPIPE_FPGUICONTROLLER_H
#define NGI_FULLPIPE_FPGUICONTROLLER_H

#include "ngi/scenecontroller.h"

namespace NGI {

namespace Fullpipe {

/** CFPGuiController: base of the dialog controllers (menu, map, help); BTN_CLOSE/back closes */
class FPGuiController : public ISceneController {
public:
	explicit FPGuiController(int sceneId);

	/** CGObject::CleanXml (vtable slot 5): reset the state */
	void cleanXml() override {}

	/** CFPGuiController::OnUpdate (151564): the scene below keeps its music going */
	void onUpdate(uint32 elapsed) override;
	/** CFPGuiController::OnShow (1515A0): the scene below is the first of the stack (none if alone) */
	void onShow() override;
	/** CFPGuiController::OnGuiEvent (1515C8): BTN_CLOSE closes the dialog */
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	/** CFPGuiController::OnKeyUp (1515FC): back key (4) closes; no scene below: restart the game */
	void onKeyUp(uint32 key) override;

protected:
	Scene *_sceneBelow = nullptr; // +12
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_FPGUICONTROLLER_H
