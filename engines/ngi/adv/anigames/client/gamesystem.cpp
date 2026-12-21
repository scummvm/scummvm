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

	for (int i = 0; i < kFontCount; i++) {
		const byte *file = server->font(names[i]);

		// the original reads the file without a test
		if (!file)
			error("The server has no font %s", names[i]);

		_fonts[i].reset(new TextFont(file));
	}
}

// GameSystem_dtor (100039D0)
GameSystem::~GameSystem() {
	// the original leaves the hook pointing to the dead object
	_core->setMessageHook(nullptr);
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
}

const Common::Rect &GameSystem::sceneRect() const {
	return g_ngi->_sceneRect;
}

// GameSystem_shiftSceneRect (100046F0)
void GameSystem::shiftSceneRect(int dx, int dy) {
	g_ngi->_sceneRect.translate(dx, dy);
}

// GameSystem_getAniObject (10004040), Scene_getAniById (10031880)
AniObject *GameSystem::aniObject(int id, uint16 sceneId) {
	Barmalei::Scene *from = scene(sceneId);
	AniObject *ani = from ? from->aniById(id) : nullptr;

	// the original goes on with a null pointer
	if (!ani)
		error("GameSystem::aniObject: no animation %d in the scene %d", id, sceneId);

	return ani;
}

// GameSystem_getPictureObject (10003FF0), Scene_findPictureObjectById (10029D60)
PictureObject *GameSystem::pictureObject(int id, uint16 sceneId) {
	Barmalei::Scene *from = scene(sceneId);
	PictureObject *picture = from ? from->pictureById(id, 0) : nullptr;

	if (!picture)
		error("GameSystem::pictureObject: no picture %d in the scene %d", id, sceneId);

	return picture;
}

// GameSystem_getObjectAtPoint (10004120): the first animation hit, then the pictures in front of it
int GameSystem::objectAtPoint(int x, int y) {
	if (!_scene)
		return 0;

	int result = 0;
	int bestZ = 1000000;
	int objectId = 0;

	for (uint i = _scene->_renderableAnis.size(); i > 0; i--) {
		AniObject *ani = _scene->_renderableAnis[i - 1];

		if ((ani->_flags & 4) && _scene->aniPixelAt(ani, x, y, objectId)) {
			result = ani->_id;
			bestZ = static_cast<int>(ani->_z);

			break;
		}
	}

	if (_scene->_pictureObjects.empty())
		return result;

	for (uint i = _scene->_pictureObjects.size(); i > 1; i--) {
		PictureObject *picture = _scene->_pictureObjects[i - 1];

		if (!Barmalei::hitPicture(picture, x, y) || bestZ <= static_cast<int>(picture->_z))
			continue;

		bestZ = static_cast<int>(picture->_z);
		result = picture->_id;

		const int id = Barmalei::objectIdAt(picture->_picture, x - static_cast<int>(picture->_x), y - static_cast<int>(picture->_y));

		if (id)
			result = id;
	}

	if (result)
		return result;

	return Barmalei::objectIdAt(_scene->_pictureObjects[0]->_picture, x, y);
}

void GameSystem::addAni(AniObject *ani) {
	scene()->enterAni(ani, true);
}

void GameSystem::removeAni(AniObject *ani) {
	scene()->removeAni(ani);
}

void GameSystem::addPicture(PictureObject *picture) {
	scene()->addPicture(picture);
}

void GameSystem::removePicture(PictureObject *picture) {
	scene()->removePicture(picture);
	delete picture;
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

// GameSystem_createSounds (10003AF0)
void GameSystem::createSounds() {
	_steps.reset(new StepSounds(_server));
	_core->setMessageHook(this);
}

// GameSystem_aniStageHandler (100036E0)
void GameSystem::post(Message *message, bool owned) {
	ISound *sound = _steps->byMessage(message->_cmd);

	if (sound)
		sound->play(false);

	if (owned)
		delete message;
}

} // End of namespace AniGames

} // End of namespace NGI
