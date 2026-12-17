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
#include "ngi/dialogcontroller.h"
#include "ngi/gameloader.h"
#include "ngi/guimanager.h"
#include "ngi/inventory.h"
#include "ngi/scene.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/mobile/catalog.h"
#include "ngi/adv/fullpipe/mobile/hintmanager.h"
#include "ngi/adv/fullpipe/mobile/notebook.h"
#include "ngi/adv/fullpipe/mobile/taskmanager.h"
#include "ngi/adv/fullpipe/mobile/tutorialmanager.h"

namespace NGI {

// D6516, not in the original: the language changed, so what the managers and the GUI elements keep of the texts is
// made again from the container of the new language
void NGIEngine::relocalizeTexts() {
	if (_taskManager)
		_taskManager->relocalize();
	if (_hintManager)
		_hintManager->relocalize();
	if (_tutorialManager)
		_tutorialManager->relocalize();
	if (_achievementsManager)
		_achievementsManager->relocalize();
	if (_catalogManager)
		_catalogManager->relocalize();
	dialogController().relocalize();
	if (Scene *notebook = findScene(SC_NOTEBOOK)) {
		if (notebook->_controller)
			static_cast<Fullpipe::Notebook *>(notebook->_controller.get())->relocalize();
	}

	for (SceneTagList::iterator tag = _gameProject->_sceneTagList->begin(); tag != _gameProject->_sceneTagList->end(); ++tag) {
		if (tag->_scene && tag->_scene->_guiManager)
			tag->_scene->_guiManager->relocalize();
	}
	if (_inventory && _inventory->_guiManager)
		_inventory->_guiManager->relocalize();

	// the fonts that the new texts asked for first (the Russian hints have their own) get their pages
	for (BitmapFont *font : _fontList) {
		if (!font->hasPages())
			font->loadPages();
	}
}

} // End of namespace NGI
