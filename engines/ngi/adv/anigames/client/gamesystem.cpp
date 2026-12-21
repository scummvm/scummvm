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
#include "ngi/adv/anigames/core.h"
#include "ngi/adv/anigames/client/gamesystem.h"

namespace NGI {

namespace AniGames {

// GameSystem_ctor (100037C0), GameSystem_linkGame (10003D50)
GameSystem::GameSystem(IGameServer *server, Core *core) : _server(server), _core(core) {
	static const char *const names[kFontCount] = { "comic.eft", "compact.eft", "thin.eft", "small.eft" };

	setScrollSpeed(10);

	for (int i = 0; i < kFontCount; i++)
		_fonts[i] = server->font(names[i]);
}

// GameSystem_getScene (100040E0), Project_getSceneById (10031920)
Barmalei::Scene *GameSystem::scene(uint16 id) {
	return _core->sceneById(id ? id : _sceneId);
}

// GameSystem_startScene (10003B70), Scene_init (1002B460)
void GameSystem::startScene(uint16 id) {
	_sceneId = id;
	_scene = _core->sceneById(id);
	_core->_scene = _scene;

	if (_scene)
		_scene->reset();
}

// GameSystem_stopScene (10003C10)
void GameSystem::stopScene() {
}

// GameSystem_pulseScene (10003C50): Scene_update (1002B3C0), Scene_render (1002B3E0)
void GameSystem::pulseScene() {
	if (!_scene)
		return;

	_scene->update(0);
	_scene->render();
	_core->presentDrawn();
}

const Common::Rect &GameSystem::sceneRect() const {
	return g_ngi->_sceneRect;
}

// GameSystem_hideCursor (10004490)
void GameSystem::hideCursor() {
	_core->showCursor(false);
}

// GameSystem_restoreCursor (100044D0)
void GameSystem::restoreCursor() {
	_core->showCursor(true);
}

void GameSystem::setScrollSpeed(int speed) {
	g_ngi->_scrollSpeed = speed;
}

} // End of namespace AniGames

} // End of namespace NGI
