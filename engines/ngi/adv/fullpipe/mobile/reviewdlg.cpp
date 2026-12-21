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
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"
#include "ngi/adv/fullpipe/mobile/platformservices.h"
#include "ngi/adv/fullpipe/mobile/reviewdlg.h"
#include "ngi/adv/fullpipe/mobile/settings.h"

namespace NGI {

namespace Fullpipe {

// CReviewDlgController::CReviewDlgController (19D13C)
ReviewDlgController::ReviewDlgController(int sceneId) : FPGuiController(sceneId) {
	_font = g_ngi->getFont("impact_24.fnt");
	_greyFont = g_ngi->getFont("impact_24_grey.fnt");
	_caption = g_ngi->getText("STR_REVIEW_CAPTION");
	_text = g_ngi->getText("STR_REVIEW_TEXT_GOOGLE");
}

// CReviewDlgController::OnRender (19CF90): CFont::Print (FAF74), white, centered
void ReviewDlgController::onRender(Common::Point scroll) {
	if (_font)
		_font->print(g_ngi->_backgroundSurface, _caption, 260.0f, 194.0f, 300.0f, 0.0f, BitmapFont::kAlignCenter, 0);
	if (_greyFont)
		_greyFont->print(g_ngi->_backgroundSurface, _text, 240.0f, 270.0f, 350.0f, 0.0f, BitmapFont::kAlignCenter, 0);
}

// CReviewDlgController::OnRenderTop (19CF38): empty
void ReviewDlgController::onRenderTop(Common::Point scroll) {
}

// CReviewDlgController::OnRenderBottom (19D274): a black quad of opacity 0.4 over the whole screen
void ReviewDlgController::onRenderBottom(Common::Point scroll) {
	dimScreen(0.4f);
}

// CReviewDlgController::OnGuiEvent (19D044)
void ReviewDlgController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event != "unpress")
		return;

	if (id != "BTN_REVIEW_CLOSE") {
		if (id != "BTN_REVIEW_RATE")
			return;
		// CFlurryEventManager::Event("press_rate"): the analytics are not ported (D43)
		showNotImplemented("Review link (PP_OpenLink)");
		g_ngi->settings().setReviewState(true);
	}
	g_ngi->popScene();
}

// CReviewDlgController::OnMouseLKeyDown (19CF3E): the click stays in the dialog
bool ReviewDlgController::onMouseLKeyDown(uint32 id, float x, float y) {
	return true;
}

// CReviewDlgController::OnMouseLKeyUp (19CF42)
bool ReviewDlgController::onMouseLKeyUp(uint32 id, float x, float y) {
	return true;
}

} // End of namespace Fullpipe

} // End of namespace NGI
