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

#ifndef NGI_FULLPIPE_FBFRIENDSDLG_H
#define NGI_FULLPIPE_FBFRIENDSDLG_H

#include "ngi/adv/fullpipe/mobile/fpguicontroller.h"

namespace NGI {

namespace Fullpipe {

// CFB_Friends_DlgController (0x14 bytes), SC_FB_FRIENDS
class FBFriendsDlgController : public FPGuiController {
public:
	/** CFB_Friends_DlgController::CFB_Friends_DlgController (197C88) */
	explicit FBFriendsDlgController(int sceneId);
	/** CFB_Friends_DlgController::~CFB_Friends_DlgController (197CC8) */
	~FBFriendsDlgController() override;

	/** CFB_Friends_DlgController::Clear (197CB0): the list of the friends shown */
	void clear();
	/** UpdateFriends (197FE0): at most three friends */
	void updateFriends();

	void onUpdate(uint32 elapsed) override;
	void onShow() override;
	void onHide() override;
	void onRender(Common::Point scroll) override;
	void onRenderTop(Common::Point scroll) override;
	void onRenderBottom(Common::Point scroll) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;

	/** m_bConfirmUnlock (2ED264), set by Get_Friends_Installed_callback (19E808, not ported) */
	static bool _confirmUnlock;
	/** m_timerShowingFriends (2EC08C): -1 stops it */
	static int _timerShowingFriends;

private:
	bool _confirmShown = false; // +16: the confirmation text is up
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_FBFRIENDSDLG_H
