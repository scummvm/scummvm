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
#include "ngi/gameloader.h"
#include "ngi/aw/pilot7/framework.h"
#include "ngi/aw/pilot7/overrides.h"

namespace NGI {

namespace Pilot7 {

void Behavior::initBehavior(Scene *scene, GameVar *var) {
	BehaviorController_initBehavior(this, scene, var);
}

void Behavior::updateBehavior(BehaviorAni &behaviorInfo, BehaviorAnim &entry) {
	BehaviorController_updateBehavior(&behaviorInfo, entry);
}

void Behavior::updateStaticAniBehavior(AniObject &ani, int delay, const BehaviorAnim &beh) {
	BehaviorController_updateStaticAniBehavior(&ani, delay, beh);
}

Credits::Credits() : ModalCredits(Bare()) {
	_sceneTitles = g_ngi->findScene(3582);
	_creditsPic = _sceneTitles->findPictureObjectById(3583, 0);
	_creditsPic->_flags |= 4;

	_fadeIn = true;
	_fadeOut = false;

	const Dims dims = _creditsPic->getFullSize();

	_countdown = dims.y / 2 + 270;
	_sfxVolume = g_ngi->_sfxVolume;

	_currY = 630;
	_maxY = 600 - dims.y;
	_currX = 400 - dims.x / 2;

	_creditsPic->setPos(_currX, _currY);

	_sceneTitles->findPictureObjectById(3604, 0)->setFlags(4);

	g_ngi->setSceneMusicParameters(Pilot7::project_getSceneVar(3582));

	g_ngi->_sfxVolume = -3000;
}

// CreditsController_dtor_ (42CE40)
Credits::~Credits() {
	g_ngi->_gameLoader->unloadScene(3582);
	g_ngi->_sfxVolume = _sfxVolume;
}

// CreditsController_handleMessage (42CF90)
bool Credits::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage || cmd->_messageNum != kMsgKeyDown || cmd->_param != 27)
		return false;

	_fadeIn = false;
	return true;
}

// credits_init (42CEB0)
bool Credits::init(int counterdiff) {
	if (_fadeIn || _fadeOut) {
		_countdown--;

		if (_countdown < 0)
			_fadeIn = false;

		_creditsPic->setPos(_currX, _currY);

		if (_currY > -3240)
			_currY -= 2;

		g_ngi->setCursor(380);
		music_tick();
	} else {
		if (_parentObj)
			return false;

		// pilot7-et (4297B0): the volume of the game comes back before the menu is made
		if (usesEstonianExe())
			g_ngi->_sfxVolume = _sfxVolume;

		credits_openMenu();

		delete this;
	}

	return true;
}

} // End of namespace Pilot7

} // End of namespace NGI
