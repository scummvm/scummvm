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
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/luntik/dialogs.h"
#include "ngi/luntik/framework.h"
#include "ngi/luntik/ids.h"
#include "ngi/luntik/luntik1/scenes.h"

namespace NGI {

namespace Luntik {

namespace Luntik1 {

namespace {

enum {
	ANI_SC10_PCHEL = 5039,
	SND_10_005 = 5530,
	SND_20_006 = 5550,
	SND_20_017 = 7356,
	SND_20_018 = 7357,
	MSG_SC20_GUS_M_SMILE = 7358,
	TK_SC10_HELP = 6945,
	TK_SC20_HELP = 6946,
	TK_SC30_HELP = 6947,
	TK_SC40_HELP = 6948,
	TK_SC50_HELP = 6949,
	PIC_EXT_YES = 6892,
	PIC_EXT_NO = 6893,
	TK_EXT_LUN_002 = 7912,
	TK_EXT_LUN_003 = 7913
};

// The bee of the first playroom: its buzz plays while the cursor is on it (vtable 477820, 16 bytes)
class Sc10Pchel : public SceneObject {
public:
	// sc10_Pchel_init (409260)
	bool init(Scene *scene) override {
		_ani = scene->findAniObjectById(ANI_SC10_PCHEL, -1);

		return true;
	}

	// sc10_Pchel_update (409290)
	void update(int elapsed) override {
		Scene *scene = g_ngi->_currentScene;

		if (_ani == scene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY)) {
			if (!_playing) {
				Popovich::sound_playById(SND_10_005, 0, 0, -1);
				_playing = 1;
			}
		} else {
			Popovich::sound_stopById(SND_10_005);
			_playing = 0;
		}
	}

	AniObject *_ani = nullptr; // +8
	int _playing = 0; // +12
};

// The handler of the playrooms (408F80, 40B950, 40F0E0, 4126D0, 414430): the objects get the
// messages of
// kind 17, MSG_HELP_TALK is the help phrase of the playroom and MSG_GOTO_PLAYROOM the question of
// the exit;
// the result is true when the message is one of the two
bool hubMessage(Command *cmd, int helpTalk) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == MSG_HELP_TALK) {
		luntik_say(ANI_LUNTIK, helpTalk);

		return true;
	}

	if (cmd->_messageNum != MSG_GOTO_PLAYROOM)
		return false;

	g_ngi->_modalObject = new YesNoDialog(SC_EXIT, PIC_EXT_YES, PIC_EXT_NO, TK_EXT_LUN_002, TK_EXT_LUN_003);

	return true;
}

} // End of anonymous namespace

// sc10_init (409070)
void sc10_init(Scene *scene, const Entrance &entrance) {
	addSceneObject(new Sc10Pchel());
	idleHints_createHub();
}

// playroomHub_init (40F1D0): the hints of the playroom
void playroomHub_init(Scene *scene, const Entrance &entrance) {
	idleHints_createHub();
}

// sc10_messageHandler (408F80)
int sc10_messageHandler(Command *cmd) {
	hubMessage(cmd, TK_SC10_HELP);

	return 0;
}

// sc20_messageHandler (40B950): the smile of the Gus plays one of three sounds
int sc20_messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (hubMessage(cmd, TK_SC20_HELP))
		return 0;

	if (cmd->_messageNum == MSG_SC20_GUS_M_SMILE) {
		switch (g_ngi->_rnd.getRandomNumber(32767) % 3) {
		case 0:
			Popovich::sound_playById(SND_20_006, 0, 0, -1);
			break;
		case 1:
			Popovich::sound_playById(SND_20_017, 0, 0, -1);
			break;
		default:
			Popovich::sound_playById(SND_20_018, 0, 0, -1);
			break;
		}
	}

	return 0;
}

// sc30_messageHandler (40F0E0)
int sc30_messageHandler(Command *cmd) {
	hubMessage(cmd, TK_SC30_HELP);

	return 0;
}

// sc40_messageHandler (4126D0)
int sc40_messageHandler(Command *cmd) {
	hubMessage(cmd, TK_SC40_HELP);

	return 0;
}

// sc50_messageHandler (414430)
int sc50_messageHandler(Command *cmd) {
	hubMessage(cmd, TK_SC50_HELP);

	return 0;
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
