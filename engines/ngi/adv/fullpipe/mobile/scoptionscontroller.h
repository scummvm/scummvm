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

#ifndef NGI_FULLPIPE_SCOPTIONSCONTROLLER_H
#define NGI_FULLPIPE_SCOPTIONSCONTROLLER_H

#include "ngi/adv/fullpipe/mobile/fpguicontroller.h"

namespace NGI {

class GuiCheckbox;
class GuiSlider;

namespace Fullpipe {


/** CScOptionsController (0x20 bytes): SC_OPTIONS, the volumes and the notifications */
class ScOptionsController : public FPGuiController {
public:
	/** CScOptionsController::CScOptionsController (19C954) */
	explicit ScOptionsController(int sceneId);

	void onShow() override;
	void onHide() override;
	void onUpdate(uint32 elapsed) override;
	void onRenderBottom(Common::Point scroll) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseRKeyDown(uint32 id, float x, float y) override;
	bool onMouseRKeyUp(uint32 id, float x, float y) override;
	bool isInventoryEnabled() override { return false; }

private:
	GuiSlider *_soundSlider = nullptr; // +16
	GuiSlider *_musicSlider = nullptr; // +20
	GuiCheckbox *_checkbox = nullptr; // +24
	int _timer = -1; // +28: ms since the slider was pressed, -1 when none is
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_SCOPTIONSCONTROLLER_H
