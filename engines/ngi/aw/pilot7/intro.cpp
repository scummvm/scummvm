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

#include "common/debug.h"
#include "common/debug-channels.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/scene.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"
#include "ngi/aw/pilot7/overrides.h"
#include "ngi/aw/pilot7/ui.h"

namespace NGI {

namespace Pilot7 {

// 1 while the title (intro) runs, cleared by intro_setFinished (0x484138)
int g_titleActive;
// the intro update clears the screen black (0x484134)
int g_introBlack;
// the first run of the title plays intro1.avi, later ones only intro2.avi (0x473ACC)
int g_firstTitleRun = 1;

// the title: a state machine of flags (4 intro1.avi, 0x10 intro2.avi, 1 fade in, 2 fade out)
class IntroModal : public Modal7 {
public:
	/** +12 */
	int _flags;
	/** +16 */
	int _counter;
	/** +20 */
	int _fade;
	/** +24 */
	int _sfxVolume;

	IntroModal();
	~IntroModal() override;

	bool pollEvent() override { return true; }
	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
	void update() override;
	void saveload() override {}
};

// intro_setFinished (42CB60)
void intro_setFinished() {
	g_titleActive = 0;
}

// ModalIntro_finish (42CCA0)
static void introFinish() {
	debugC(1, kDebugInfo, "INFO t %u intro: finished, the hub 321 follows", g_system->getMillis());

	g_ngi->_gameLoader->unloadScene(3578);

	g_ngi->_currentScene = g_ngi->findScene(321);

	g_ngi->_gameLoader->preloadScene(3578, 3578);

	if (g_ngi->_currentScene)
		g_ngi->_gameLoader->updateContent(42);
}

// the still picture of the title
static PictureObject *titlePicture() {
	return g_ngi->findScene(3578)->findPictureObjectById(3581, 0);
}

// intro_ctor (42C830)
IntroModal::IntroModal() {
	_counter = 0;
	_fade = 0;

	if (g_firstTitleRun) {
		_flags = 4;
	} else {
		_flags = 16;
		_fade = 255;
	}

	g_firstTitleRun = 0;

	_sfxVolume = g_ngi->_sfxVolume;
}

// the destructor of the intro (42C8B0)
IntroModal::~IntroModal() {
	g_ngi->stopAllSounds();

	g_ngi->_sfxVolume = _sfxVolume;
}

// the video modal (ModalVideoPlayer_ctor, 42D890) is put on top of the parent
static void playVideo(BaseModalObject *parent, const char *name) {
	debugC(1, kDebugInfo, "INFO t %u video %s", g_system->getMillis(), name);

	// the headless recorder cannot time a video: the flag skipIntro ends it at once
	if (DebugMan.isDebugChannelEnabled(kDebugSkipIntro))
		return;

	ModalVideoPlayer *player = new ModalVideoPlayer();

	g_ngi->_modalObject = player;
	player->_parentObj = parent;
	player->play(name);
}

// intro_init (42C910)
bool IntroModal::init(int counterdiff) {
	debugC(1, kDebugInfo, "INFO t %u intro: init flags %x counter %d fade %d active %d", g_system->getMillis(), _flags, _counter, _fade,
			g_titleActive);

	if (!g_titleActive) {
		if (!_fade) {
			introFinish();

			return false;
		}

		_flags |= 2;

		return true;
	}

	if (_flags & 4) {
		playVideo(this, "intro1.avi");

		_counter--;

		if (_counter > 0)
			return true;

		if (_fade <= 0) {
			PictureObject *pic = titlePicture();

			pic->setFlags(pic->_flags | 4);

			_counter = 50;
			_fade = 0;
			_flags = (_flags & 0xFFFFFFF2) | 9;

			return true;
		}

		_flags |= 2;

		return true;
	}

	if (_flags & 8) {
		PictureObject *pic = titlePicture();

		pic->setFlags(pic->_flags & 0xFFFB);

		_counter--;

		if (_counter > 0)
			return true;

		if (_fade <= 0) {
			_fade = 0;

			// pilot7-et (429160): the picture is followed by intro0.avi
			if (usesEstonianExe())
				_flags = (_flags & 0x97) | 0x40;
			else
				_flags = (_flags & 0xC7) | 0x10;

			return true;
		}

		_flags |= 2;

		return true;
	}

	// pilot7-et (429160): intro0.avi, then the picture again
	if (_flags & 0x40) {
		playVideo(this, "intro0.avi");

		_counter--;

		if (_counter > 0)
			return true;

		if (_fade <= 0) {
			PictureObject *pic = titlePicture();

			pic->setFlags(pic->_flags | 4);

			_fade = 0;
			_flags = (_flags & 0xFFFFFF8F) | 0x10;

			return true;
		}

		_flags |= 2;

		return true;
	}

	if (!(_flags & 0x20)) {
		if (_flags & 0x10) {
			playVideo(this, "intro2.avi");

			_counter--;

			if (_counter <= 0) {
				_fade = 0;
				_flags &= 0xEF;

				intro_setFinished();
			}
		}

		return true;
	}

	PictureObject *pic = titlePicture();

	pic->setFlags(pic->_flags & 0xFFFB);

	_counter--;

	if (_counter <= 0) {
		if (_fade <= 0) {
			_fade = 0;
			_flags = (_flags & 0xCF) | 0x10;

			return true;
		}

		_flags |= 2;
	}

	return true;
}

// intro_update (42CB70)
void IntroModal::update() {
	if (!g_ngi->_currentScene)
		return;

	if (_flags & 1) {
		g_ngi->sceneFade(g_ngi->_currentScene, true);

		_fade = 255;
		_flags &= 0xFE;
	} else if (_flags & 2) {
		if (g_introBlack) {
			g_ngi->_backgroundSurface.clear(0);

			g_introBlack = 0;
		} else {
			g_ngi->sceneFade(g_ngi->_currentScene, false);
		}

		_fade = 0;
		_flags &= 0xFD;
	} else if (_fade) {
		g_ngi->_currentScene->render();
	}
}

// ModalIntro_handleMessage (42CC30)
bool IntroModal::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage || cmd->_messageNum != kMsgKeyDown)
		return false;

	if (cmd->_param != 13 && cmd->_param != 27 && cmd->_param != 32)
		return false;

	if (_fade) {
		if (!(_flags & 0x10)) {
			_counter = 0;
			g_introBlack = 1;

			return true;
		}

		g_titleActive = 0;
		g_introBlack = 1;
	}

	return true;
}

// credits_playOutro (42D020): the credits are the parent of the video
void credits_playOutro(BaseModalObject *credits) {
	g_ngi->_backgroundSurface.clear(0);
	g_ngi->_system->copyRectToScreen(g_ngi->_backgroundSurface.getPixels(), g_ngi->_backgroundSurface.pitch, 0, 0,
			g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);
	g_ngi->_system->updateScreen();

	playVideo(credits, "outro.avi");
}

// credits_init (42CEB0): the credits are over, open the main menu
void credits_openMenu() {
	Menu *menu = new Menu();

	menu->_fromCredits = 1;
	g_ngi->_modalObject = menu;
}

// sceneIntro_updateCursor (42C6F0)
int sceneIntro_updateCursor() {
	g_ngi->_cursorId = 0;

	return 0;
}

// sceneHandlerIntro (42C700)
int sceneHandlerIntro(Command *cmd) {
	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgUpdate)
		music_tick();

	return 0;
}

void sceneIntro_loadSettings(Scene *sc, GameVar *var) {
}

// sceneIntro_initScene (42C720): the scene 3582 is the end of the game, 3578 the title
void sceneIntro_initScene(Scene *sc, int entrance) {
	if (entrance == 3582) {
		g_titleActive = 0;
		g_introBlack = 0;

		// pilot7-et (428F60): the last room is marked done
		if (usesEstonianExe())
			profile_setRoomState(g_profile, 327, 2);

		profile_setFinished(g_profile, 1);

		saveGameToFile(10);

		ModalCredits *credits = new Credits();

		g_ngi->_modalObject = credits;

		credits_playOutro(credits);
	} else {
		g_titleActive = 1;
		g_introBlack = 0;

		g_ngi->_modalObject = new IntroModal();
	}
}

} // End of namespace Pilot7

} // End of namespace NGI
