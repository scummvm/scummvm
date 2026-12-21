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
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/ui.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_MAINMENU = 370,
	SC_BEGIN = 311
};

// ModalVideoPlayer_ctor (424510) with the field of scene370_initScene: +12 the movie that the
// player below plays when this one is over (4245B0); the command at +68 (424640) is _endCommand
class IntroVideo : public ModalVideoPlayer {
public:
	const char *_nextFile = nullptr;

	~IntroVideo() override;
};

// ModalVideoPlayer_dtorBody (4245B0)
IntroVideo::~IntroVideo() {
	ModalVideoPlayer *player = dynamic_cast<ModalVideoPlayer *>(_parentObj);

	if (player)
		playVideo(player, _nextFile);
}

} // End of anonymous namespace

// scene370_initScene (420200)
void scene370_initScene() {
	if (!g_ngi->_flgPlayIntro)
		return;

	Popovich::video_clearScreen();

	IntroVideo *intro1 = new IntroVideo();
	Logo *logo = new Logo();

	intro1->_parentObj = logo;

	IntroVideo *intro3 = new IntroVideo();

	intro3->_nextFile = "intro3.avi";
	logo->_parentObj = intro3;

	IntroVideo *intro = new IntroVideo();

	intro->_nextFile = "intro.avi";
	intro3->_parentObj = intro;

	IntroVideo *last = new IntroVideo();

	last->_parentObj = nullptr;

	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = kMsgPreloadScene;
	cmd->_parentId = SC_MAINMENU;
	cmd->_param = SC_BEGIN;
	cmd->_excFlags = 2;

	last->_endCommand = cmd;
	last->_nextFile = "intro.avi";
	intro->_parentObj = last;

	playVideo(intro1, "intro1.avi");

	g_ngi->_modalObject = intro1;
}

} // End of namespace Dobrynya

} // End of namespace NGI
