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

#ifndef NGI_FULLPIPE_REVIEWDLG_H
#define NGI_FULLPIPE_REVIEWDLG_H

#include "common/str.h"

#include "ngi/adv/fullpipe/mobile/fpguicontroller.h"

namespace NGI {

class BitmapFont;

namespace Fullpipe {


// CReviewDlgController (0x20 bytes, CFPGuiController), SC_REVIEW: the "rate the game" dialog.
class ReviewDlgController : public FPGuiController {
public:
	/** CReviewDlgController::CReviewDlgController (19D13C): the fonts and the two texts */
	explicit ReviewDlgController(int sceneId);

	void onRender(Common::Point scroll) override;
	void onRenderTop(Common::Point scroll) override;
	void onRenderBottom(Common::Point scroll) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;

private:
	const BitmapFont *_font = nullptr; // +16: impact_24.fnt
	const BitmapFont *_greyFont = nullptr; // +20: impact_24_grey.fnt
	Common::String _caption; // +24
	Common::String _text; // +28
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_REVIEWDLG_H
