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
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/server.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kSoundOffice = 18
};

}

// GameServer_finish (412E70): the restore of the strategy screen comes with the client
void Server::finish(int kind, int result) {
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
