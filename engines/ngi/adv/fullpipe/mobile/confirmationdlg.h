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

#ifndef NGI_FULLPIPE_CONFIRMATIONDLG_H
#define NGI_FULLPIPE_CONFIRMATIONDLG_H

#include "common/rect.h"
#include "common/str.h"

#include "ngi/adv/fullpipe/mobile/fpguicontroller.h"

namespace NGI {

class BitmapFont;

namespace Fullpipe {


/** CConfirmationDlg (0x2C bytes): SC_CONFIRMATION, the yes/no question of the main menu */
class ConfirmationDlg : public FPGuiController {
public:
	/** CConfirmationDlg::CConfirmationDlg (19AA2C) */
	explicit ConfirmationDlg(int sceneId);

	/** The caller writes +40 before CGame::PushScene: 1 = quit, 2 = new game */
	void setMode(int mode) {
		_mode = mode;
	}

	void onUpdate(uint32 elapsed) override;
	void onShow() override;
	void onHide() override;
	void onRender(Common::Point scroll) override;
	void onRenderBottom(Common::Point scroll) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseRKeyDown(uint32 id, float x, float y) override;
	bool onMouseRKeyUp(uint32 id, float x, float y) override;

private:
	Common::String _text; // +16
	float _left = 0; // +20
	float _top = 0; // +24
	float _right = 0; // +28
	float _bottom = 0; // +32
	const BitmapFont *_font = nullptr; // +36
	int _mode = 0; // +40
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_CONFIRMATIONDLG_H
