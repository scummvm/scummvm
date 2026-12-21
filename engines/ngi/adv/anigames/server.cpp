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


#include "ngi/adv/anigames/app.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/client/client.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/server.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kSoundOffice = 18,
	// Cursor_push (411E00): the cursor stays as it is
	kCursorKeep = 9
};

}

// An adviser of the office as the client sees it (Adviser 471DB8), by the index in the office
class Server::AdviserLink : public IAdviser {
public:
	AdviserLink(LeoGame *game, int index) : _game(game), _index(index) {}

	void setMode(int mode) override { adviser()->setMode(static_cast<AdviserState::Mode>(mode)); }
	int mode() override { return adviser()->mode(); }
	int salary() override { return adviser()->salary(); }

	// Adviser_setup (456FE0): the texts of the section
	Common::String description() override { return _game->_resources->getText(Common::String("desc_") + adviser()->name()); }
	Common::String greeting() override { return _game->_resources->getText(Common::String("greet_") + adviser()->name()); }
	// AdviserState_getText (454750 and the others)
	Common::String text() override { return _game->_resources->getText(adviser()->textKey()); }
	bool isAnswerAvailable(int index) override { return adviser()->isAnswerAvailable(index); }
	// Adviser_loadProblems (457190): the text "adv_" and the key of the problem
	Common::String answerText(int index) override {
		// auto-accepted: crash guard, the original reads the vector of the problems without a test
		if (index < 0 || (uint)index >= adviser()->problemCount())
			return Common::String();

		return _game->_resources->getText(Common::String("adv_") + adviser()->problem(index)._key);
	}

private:
	Adviser *adviser() const { return _game->_office->adviser(_index); }

	LeoGame *_game;
	int _index;
};

Server::Server(App *app, LeoGame *game) : _app(app), _game(game) {
}

Server::~Server() {
}

SoundManager *Server::soundManager() {
	return _app->host()->volumeAvailable() ? &_sounds : nullptr;
}

// the files are found by the path from the folder of the game
Common::String Server::rootFolder() {
	return Common::String();
}

Common::String Server::text(const Common::String &key) {
	return _game->_resources->getText(key);
}

// GameServer_getFont (413400)
const byte *Server::font(const Common::String &name) {
	FontData *font = _game->_resources->getFontByName(name);

	return font ? font->_file.data() : nullptr;
}

// GameServer_loadSound (413420)
ISound *Server::loadWave(const Common::String &name, bool flag) {
	if (!_app->host()->volumeAvailable())
		return nullptr;

	Common::SharedPtr<SoundData> data = _game->_resources->loadSound(name, flag);

	return data ? _sounds.create(data->_wave, flag ? SoundManager::kControlVolume : 0) : nullptr;
}

// GameServer_getSoundBank (413450), Office_getAdviser (456800)
IAdviser *Server::adviser(int index) {
	if (index < 0 || index >= AdviserOffice::kAdvisers)
		return nullptr;

	if (_advisers.empty())
		_advisers.resize(AdviserOffice::kAdvisers);

	if (!_advisers[index])
		_advisers[index] = Common::SharedPtr<IAdviser>(new AdviserLink(_game, index));

	return _advisers[index].get();
}

// GameServer_startClient (412D20)
void Server::startClient(int kind) {
	AppHost *host = _app->host();
	CursorStack &cursors = _app->cursors();
	Dispatcher &dispatcher = _app->dispatcher();

	// GameServer_ctor (412C60): the client is made once, behind the wait cursor
	if (!_client) {
		cursors.push(CursorStack::kWait, true);
		_client.reset(createGameClient(this));
		cursors.pop();
	}

	if (kind > 0 && kind <= 2)
		host->playSound(kSoundOffice, true);

	if (_app->state().state() == StateMachine::kPlay)
		host->hideAmbient(true);

	if (dispatcher.capture()) {
		dispatcher.setCapture(nullptr);
		cursors.pop();
	}

	cursors.push(kCursorKeep, true);
	cursors.push(CursorStack::kWait, true);
	host->flushInput();
	dispatcher.setCapture(this);
	_app->frames().add(this, true);
	_app->timer().setPaused(true);
	_running = true;
	_client->start(kind);
}

// WM_KEYUP of F10 of the client
void Server::leave() {
	if (_running && _client)
		_client->processMessage(kWmKeyUp, kVkF10, 0);
}

bool Server::forward(int message, int wParam, int lParam) {
	return _client && _client->processMessage(message, wParam, lParam);
}

bool Server::forwardMouse(int message, const MouseEvent &event) {
	return forward(message, event._wParam, (event._x & 0xFFFF) | (event._y << 16));
}

// GameServer_onMouseMove (413470) and the next ones
bool Server::onMouseMove(const MouseEvent &event) {
	return forwardMouse(kWmMouseMove, event);
}

bool Server::onLeftDown(const MouseEvent &event) {
	return forwardMouse(kWmLeftDown, event);
}

bool Server::onLeftUp(const MouseEvent &event) {
	return forwardMouse(kWmLeftUp, event);
}

bool Server::onRightDown(const MouseEvent &event) {
	return forwardMouse(kWmRightDown, event);
}

bool Server::onRightUp(const MouseEvent &event) {
	return forwardMouse(kWmRightUp, event);
}

bool Server::onChar(const KeyEvent &event) {
	return forward(kWmChar, event._wParam, event._lParam);
}

bool Server::onKeyDown(const KeyEvent &event) {
	return forward(kWmKeyDown, event._wParam, event._lParam);
}

bool Server::onKeyUp(const KeyEvent &event) {
	return forward(kWmKeyUp, event._wParam, event._lParam);
}

// the forwarder 46D7BC: slot 0 of the tick element
void Server::tick() {
	if (_client)
		_client->tick();
}

// GameServer_finish (412E70): the strategy part takes the screen back, then the result is applied
void Server::finish(int kind, int result) {
	if (_running) {
		CursorStack &cursors = _app->cursors();

		cursors.pop();
		cursors.pop();
		_app->host()->flushInput();
		_app->dispatcher().setCapture(nullptr);
		_app->frames().removeLast();
		_app->timer().setPaused(false);
		_running = false;
	}

	applyResult(kind, result);
}

void Server::applyResult(int kind, int result) {
	AppHost *host = _app->host();
	const ScenarioParams &params = _game->_scenario->params();
	const bool play = _app->state().state() == StateMachine::kPlay;

	switch (kind) {
	case 1:
	case 2:
		host->playSound(kSoundOffice, true);

		if (result != -1) {
			Adviser *adviser = _game->_office->adviser((result >> 8) & 0xFF);

			// auto-accepted: crash guard, the original takes the adviser without a test
			if (adviser)
				adviser->answer(result & 0xFF);
		}

		break;

	case 3:
		if (!play)
			break;

		if (result < params._photoGoal) {
			_game->_events.push(27);
		} else {
			_game->_funds.add(Funds::kMembers, params._photoMembers);
			_game->_events.push(26)->_members = params._photoMembers;
		}

		break;

	case 4:
		if (!play)
			break;

		if (result) {
			_game->_events.push(29);
		} else {
			_game->_grid.removeOneLeopard();
			_game->_events.push(30);
		}

		break;

	case 5:
	case 6:
	case 7:
		if (!play)
			break;

		if (result) {
			const int prize = params._prize[kind - 5];

			_game->_funds.add(Funds::kCommon, prize);
			_game->_events.push(32 + 3 * (kind - 5))->_prize = prize;
		} else {
			_game->_events.push(33 + 3 * (kind - 5));
		}

		break;

	case 8:
		_app->state().set(StateMachine::kMainMenu, 0);
		break;

	case 9:
	case 10:
	case 11:
		_app->state().set(StateMachine::kOutro, kind);
		break;

	default:
		break;
	}

	if (_app->state().state() == StateMachine::kPlay)
		host->refreshAmbient();

	_app->redrawMain();
}

} // End of namespace AniGames

} // End of namespace NGI
