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

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/scene.h"
#include "ngi/adv/dobrynya/ui.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/luntik/ids.h"
#include "ngi/luntik/luntik1/scenes.h"

namespace NGI {

namespace Luntik {

namespace Luntik1 {

namespace {

enum {
	PIC_PIPE_LOGO = 8173,
	PIC_GAME_LOGO = 8176,
	kScreenWidth = 1024,
	kScreenHeight = 768
};

// ModalVideoPlayer_ctor (41ACE0) with the fields of intro_start: +12 the movie that the player
// below plays
// when this one is over (ModalVideoPlayer_dtorBody), the command at +68 is _endCommand
class IntroVideo : public ModalVideoPlayer {
public:
	const char *_nextFile = nullptr;

	~IntroVideo() override {
		ModalVideoPlayer *player = dynamic_cast<ModalVideoPlayer *>(_parentObj);

		if (player)
			Dobrynya::playVideo(player, _nextFile);
	}
};

// logo_ctor (417210): the picture of the common scene under a black cover of the screen size whose
// alpha fades
class Logo : public BaseModalObject {
public:
	// the picture is in SC_COMMON
	explicit Logo(int pictureId) {
		Scene *common = g_ngi->findScene(SC_COMMON);

		_logo = common ? common->findPictureObjectById(pictureId, 0) : nullptr;
	}

	bool pollEvent() override { return true; }
	void saveload() override {}

	// logo_init (4173D0)
	bool init(int counterdiff) override {
		if (!_counter && _alpha == 0xFF)
			_finished = 1;

		const bool open = _finished == 0;

		if (_counter) {
			if (_counter != 100) {
				_counter--;
				g_ngi->setCursor(0);

				return open;
			}

			if (_alpha)
				_alpha -= 3;
			else
				_counter = 99;
		} else {
			_alpha += 3;
		}

		g_ngi->setCursor(0);

		if (!_finished)
			return open;

		// the next modal object plays intro2.avi, this logo is gone
		BaseModalObject *next = _parentObj;

		g_ngi->_modalObject = next;

		if (next) {
			Dobrynya::playVideo(dynamic_cast<ModalVideoPlayer *>(next), "intro2.avi");
			_finished = 0;
		}

		delete this;

		return true;
	}

	// logo_update (417490)
	void update() override {
		if (_logo)
			_logo->render();

		drawCover();
	}

	// logo_handleMessage (4174B0)
	bool handleMessage(Command *cmd) override {
		if (cmd->_cmd != kCmdMessage)
			return false;

		switch (cmd->_messageNum) {
		case kMsgLButtonDown:
		case kMsgRButtonDown2004:
			_finished = 1;
			return true;
		case kMsgKeyDown:
			if (cmd->_param == 13 || cmd->_param == 27 || cmd->_param == 32) {
				_finished = 1;
				return true;
			}

			return false;
		default:
			return false;
		}
	}

private:
	// the black picture of the screen size with the texture alpha (PictureObject_ctorFromBitmap
	// 41D830)
	void drawCover() const {
		Bitmap cover;

		cover._width = kScreenWidth;
		cover._height = kScreenHeight;
		cover._type = MKTAG('C', 'B', 0x88, 0x88);
		cover._dataSize = 4 * cover._width * cover._height;
		cover._surface = new Graphics::ManagedSurface();
		cover._surface->create(cover._width, cover._height, Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24));
		cover._surface->fillRect(Common::Rect(0, 0, cover._width, cover._height), 0xFF000000);
		cover.putDib(0, 0, Palette(), _alpha);
	}

	// +8: finished
	int _finished = 0;
	PictureObject *_logo = nullptr;
	byte _alpha = 0xFF;
	uint16 _counter = 100;
};

} // End of anonymous namespace

// intro_start (416FE0): intro1.avi, the logo of Pipe, intro2.avi, intro3.avi, intro.avi, the logo
// of the
// game; the last movie sends the player to the first playroom
void intro_start(Scene *scene, const Entrance &entrance) {
	if (!g_ngi->_flgPlayIntro)
		return;

	Popovich::video_clearScreen();

	IntroVideo *intro1 = new IntroVideo();
	Logo *pipe = new Logo(PIC_PIPE_LOGO);

	intro1->_parentObj = pipe;

	IntroVideo *intro3 = new IntroVideo();

	intro3->_nextFile = "intro3.avi";
	pipe->_parentObj = intro3;

	IntroVideo *intro = new IntroVideo();

	intro->_nextFile = "intro.avi";
	intro3->_parentObj = intro;

	IntroVideo *last = new IntroVideo();
	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = kMsgPreloadScene;
	cmd->_parentId = SC_10;
	cmd->_param = QU_SC10_GAMESTART;
	cmd->_excFlags = 2;

	last->_endCommand = cmd;
	last->_nextFile = "intro.avi";
	intro->_parentObj = last;

	Logo *game = new Logo(PIC_GAME_LOGO);

	game->_parentObj = nullptr;
	last->_parentObj = game;

	Dobrynya::playVideo(intro1, "intro1.avi");

	g_ngi->_modalObject = intro1;
}

// cursorCallback_hide (416FA0): no cursor
int cursorCallback_hide(int *cursor, int objectId, CObject *arg3) {
	*cursor = 0;

	return 1;
}

// mainmenu_drawBackground (416FB0): a black screen
void mainmenu_drawBackground() {
	Popovich::video_clearScreen();
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
