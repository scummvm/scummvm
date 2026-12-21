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

#include "ngi/ngi.h"
#include "ngi/font.h"
#include "ngi/scene.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/confirmationdlg.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"

namespace NGI {

namespace Fullpipe {

// CConfirmationDlg::CConfirmationDlg (19AA2C)
ConfirmationDlg::ConfirmationDlg(int sceneId) : FPGuiController(sceneId) {
}

// CConfirmationDlg::OnUpdate (19A6EC): empty
void ConfirmationDlg::onUpdate(uint32 elapsed) {
}

// CConfirmationDlg::OnShow (19B1E8)
void ConfirmationDlg::onShow() {
	if (_mode == 2) {
		_text = g_ngi->getText("STR_NEWGAME_CONFIRMATION");
	} else if (_mode == 1) {
		_text = g_ngi->getText("STR_EXIT_CONFIRMATION");
	} else {
		g_ngi->popScene();
	}
	_left = 305.0f;
	_top = 250.0f;
	_right = 515.0f;
	_bottom = 300.0f;
	_font = g_ngi->getFont("impact_24_grey.fnt");
}

// CConfirmationDlg::OnHide (19A6E6)
void ConfirmationDlg::onHide() {
	_mode = 0;
}

// CConfirmationDlg::OnRender (19A840): CFont::Print, white, centered
void ConfirmationDlg::onRender(Common::Point scroll) {
	if (_font)
		_font->print(g_ngi->_backgroundSurface, _text, _left, _top, _right - _left, _bottom - _top, BitmapFont::kAlignCenter, BitmapFont::kVerticalCenter);
}

// CConfirmationDlg::OnRenderBottom (19B3DC): a black quad of opacity 0.4 over the whole screen
void ConfirmationDlg::onRenderBottom(Common::Point scroll) {
	dimScreen(0.4f);
}

// CConfirmationDlg::OnGuiEvent (19B2D4)
void ConfirmationDlg::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event != "unpress")
		return;
	if (id == "BTN_SC_CONFIRMATION_YES") {
		if (_mode == 2) {
			Scene *menu = g_ngi->findScene(SC_MAINMENU);
			if (menu)
				menu->message("MSG_RESTART_GAME", "", nullptr);
		} else if (_mode == 1) {
			Scene *menu = g_ngi->findScene(SC_MAINMENU);
			if (menu)
				menu->message("MSG_EXIT", "", nullptr);
		}
	} else if (id == "BTN_SC_CONFIRMATION_NO" || id == "BTN_SC_CONFIRMATION_CLOSE") {
		g_ngi->popScene();
	}
}

// CConfirmationDlg::OnMouseLKeyDown (19A6CA): the click stays in the dialog
bool ConfirmationDlg::onMouseLKeyDown(uint32 id, float x, float y) {
	return true;
}

// CConfirmationDlg::OnMouseLKeyUp (19A6CE)
bool ConfirmationDlg::onMouseLKeyUp(uint32 id, float x, float y) {
	return true;
}

// CConfirmationDlg::OnMouseRKeyDown (19A6D2)
bool ConfirmationDlg::onMouseRKeyDown(uint32 id, float x, float y) {
	return true;
}

// CConfirmationDlg::OnMouseRKeyUp (19A6D6)
bool ConfirmationDlg::onMouseRKeyUp(uint32 id, float x, float y) {
	return true;
}

} // End of namespace Fullpipe

} // End of namespace NGI
