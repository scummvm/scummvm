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

#ifndef NGI_FULLPIPE_MAINMENUCONTROLLER_H
#define NGI_FULLPIPE_MAINMENUCONTROLLER_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/adv/fullpipe/mobile/fpguicontroller.h"
#include "ngi/adv/fullpipe/mobile/languageflags.h"

namespace NGI {

class VisibleObject;

namespace Fullpipe {


/** CMainMenu: the scene SC_MAINMENU; field offsets as in the original */
class MainMenuController : public FPGuiController {
public:
	explicit MainMenuController(int sceneId);

	/** CMainMenu::CleanXml (19A760): the tutorial is empty again */
	void cleanXml() override;
	/** CMainMenu::CheckTutorial (19B484), called by OnUpdate */
	void checkTutorial();
	/** CMainMenu::RestartGame (19B4F8): MSG_RESTART_GAME, a new game */
	void restartGame();
	/** CMainMenu::EnableDebugMenu (19BCC4): the button BTN_MNU_DEBUG (the debug scene) */
	void enableDebugMenu();
	/** CMainMenu::InitButtons (19BD58) */
	void initButtons();

	void onShow() override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	/** CMainMenu::OnRenderBottom (15D5AC, 202104): black over the whole screen */
	void onRenderBottom(Common::Point scroll) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	void onKeyUp(uint32 key) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;

private:
	bool _field16 = false; // +16: set to 0 by the constructor and OnShow, never read
	Common::String _tutorial; // +20: nothing sets it, CheckTutorial turns it into "UNDEF"
	int _facebookTimer = -1; // +24: ms since the buttons were set up, -1 before OnShow
	Common::Array<int> _debugSequence; // +28: the debug grid objects pressed, in order
	LanguageFlags _flags; // not in the original: the language choice below ACHIEVEMENTS (D6514, D6515)
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_MAINMENUCONTROLLER_H
