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
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/notebook.h"
#include "ngi/fullpipe/mobile/noactionlogger.h"
#include "ngi/fullpipe/mobile/taskmanager.h"
#include "ngi/fullpipe/mobile/tutorialmanager.h"

namespace NGI {

// CNoActionLogger::CNoActionLogger (158410)
NoActionLogger::NoActionLogger() {
}

// CNoActionLogger::~CNoActionLogger (1583D4)
NoActionLogger::~NoActionLogger() {
}

// CNoActionLogger::ShowHintOffer (158438)
void NoActionLogger::showHintOffer() {
	g_ngi->_tutorialManager->activateTutorialAnyScene("ADDITIONAL_TUTORIAL_WANT_HINT");
	warnOnce("CNoActionLogger::ShowHintOffer: the analytics event hint_offer (CFlurryEventManager::Event) is not ported");
}

// CNoActionLogger::OnUpdate (1585B0): the "no_action" analytics event is not ported
void NoActionLogger::onUpdate(uint32 elapsed) {
	_time += elapsed;
	if (_time > 59999) {
		if (g_ngi->_taskManager->getBonuses() > 0) {
			if (g_ngi->_tutorialManager->isTutorialCompleted()) {
				// CSettings::GetIsFull (CGame +112) is not ported: the game counts as the full version
				warnOnce("CNoActionLogger::OnUpdate: CSettings::GetIsFull is not ported (the game is the full version)");
				const bool isFull = true;
				if (!isFull) {
					if (g_ngi->_notebook->checkAutoFoil())
						showHintOffer();
				}
			}
		}
		_time = 0;
		warnOnce("CNoActionLogger::OnUpdate: the analytics event no_action (CFlurryEventManager) is not ported");
	}
}

} // End of namespace NGI
