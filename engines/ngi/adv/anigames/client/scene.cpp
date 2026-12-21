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

#include "ngi/ngi.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/scene.h"

namespace NGI {

namespace AniGames {

// Scene_ctor (100075C0)
ClientScene::ClientScene(GameSystem *system, uint16 dataScene) : _system(system), _dataScene(dataScene), _ambient(system->server()) {
}

// Scene_dtor (100076A0)
ClientScene::~ClientScene() {
}

void ClientScene::switchDataScene(uint16 id) {
	_dataScene = id;
}

void ClientScene::freeLists() {
	_params.reset();
	_plays.reset();
}

// Scene_processMessage (10007800)
void ClientScene::processMessage(const Message *message) {
	if (_status == kPassive)
		error("Scene has status PASSIVE");

	if (message->_cmd == kMsgLoop) {
		const Message preLoop(0, kMsgPreLoop, 0, 0, 0, 1, 0, 0, 0);

		handleMessage(&preLoop);
	}

	standardMessage(message);

	// the first three frames swallow what is sent
	if (_frame <= 2) {
		const Message dummy(0, kMsgDummy, 0, 0, 0, 1, 0, 0, 0);

		handleMessage(&dummy);
	} else {
		handleMessage(message);
	}
}

// Scene_standardMessage (10007C80)
void ClientScene::standardMessage(const Message *message) {
	switch (message->_cmd) {
	case kMsgLoop:
		_frame++;
		_system->pulseScene();
		_ambient.pulse();

		if (_plays)
			_plays->pulse(_frame);

		// fall through
	case kMsgScroll:
	case kMsgScrollAgain:
		if (Barmalei::Scene *scene = _system->scene(_dataScene))
			scene->updateScrolling();

		break;

	case kMsgMouseMove:
		_mouseX = message->_x;
		_mouseY = message->_y;
		break;

	case kMsgEscape:
		if (_acceptEscape) {
			freeLists();
			_request = 1;
		}

		break;

	default:
		break;
	}
}

// Scene_start (10007950)
void ClientScene::start(int kind) {
	_request = 0;
	_result = 0;
	_kind = kind;
	_status = kActive;

	_system->startScene(_dataScene);
	_frame = 0;
	_acceptEscape = true;
	_backSound.reset();

	_params.reset(new ParamList(_system->server()));
	_params->reload(kind);
	_plays.reset(new PlayList(_system->server()));
	_plays->reload(kind);

	if (Barmalei::Scene *scene = _system->scene(0)) {
		scene->update(0);
		scene->update(0);
	}

	g_ngi->_globalMessageQueueList->clear();

	const Message started(0, kMsgSceneStart, 0, 0, 0, 1, 0, 0, 0);

	handleMessage(&started);
}

// Scene_stop (10007B40)
void ClientScene::stop() {
	if (_status == kPassive)
		error("Scene has status PASSIVE");

	freeLists();

	const Message stopped(0, kMsgSceneStop, 0, 0, 0, 1, 0, 0, 0);

	handleMessage(&stopped);
	_system->stopScene();
	_status = kPassive;
	_backSound.reset();
}

// Scene_setFinish (10007770)
void ClientScene::setFinish(int code) {
	freeLists();
	_request = code;
}

// Scene_startBackSound (10007E50)
void ClientScene::startBackSound(const Common::String &name) {
	_backSound.reset(_system->server()->loadWave(name, false));

	if (_backSound)
		_backSound->play(true);
}

// MScene_ctor (10005010)
MScene::MScene(GameSystem *system, const uint16 *dataScenes) : ClientScene(system, *dataScenes) {
	for (; *dataScenes; dataScenes++)
		_dataScenes.push_back(*dataScenes);
}

// MScene_dtor (10005120)
MScene::~MScene() {
	if (--_multiObjects)
		warning("There are active multiobjects! Leak!");
}

// MScene_switchDataScene (10005320)
void MScene::switchDataScene(uint16 id) {
	if (status() == kActive)
		stop();

	_dataScene = id;
}

} // End of namespace AniGames

} // End of namespace NGI
