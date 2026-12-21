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

#include "graphics/cursorman.h"

#include "ngi/ngi.h"
#include "ngi/adv/mdream/album.h"
#include "ngi/adv/mdream/dispatch_if.h"
#include "ngi/adv/mdream/env.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

// msg_dispatch (41D4E0): the message goes to the dispatcher of the runtime
int dispatch(Message *msg, bool ownsMsg) {
	Runtime *runtime = rt();

	if (!runtime) {
		if (ownsMsg)
			delete msg;

		return 0;
	}

	return runtime->dispatcher().handle(msg, ownsMsg) ? 1 : 0;
}

RuntimeEnv::RuntimeEnv(Runtime *runtime) : _runtime(runtime) {
}

void RuntimeEnv::tickTimersAndSounds(Message *msg) {
	_runtime->tickTimersAndSounds(msg);
}

void RuntimeEnv::timerRearm(TimedCommand *timer) {
	timer->rearm();
}

void RuntimeEnv::timerDisarm(TimedCommand *timer) {
	timer->disarm();
}

void RuntimeEnv::timerSetCounter(TimedCommand *timer, int value) {
	timer->setf3c(value);
}

void RuntimeEnv::timerFire(TimedCommand *timer) {
	timer->fire();
}

int RuntimeEnv::timerCounter(TimedCommand *timer) {
	return timer->_counter;
}

void RuntimeEnv::timerSetCount(TimedCommand *timer, int count) {
	timer->_count = count;
}

int RuntimeEnv::randomBagNext(RandomBag *bag) {
	return bag->next();
}

void RuntimeEnv::releaseIdleSounds(Scene *scene) {
	_runtime->releaseIdleSounds(scene);
}

void RuntimeEnv::cdQueueTrack(int track) {
	_runtime->cdQueueTrack(track);
}

void RuntimeEnv::cdQueueRandomTrack() {
	_runtime->cdQueueRandomTrack();
}

void RuntimeEnv::cdPlayTrack(int track) {
	_runtime->cdPlayTrack(track);
}

void RuntimeEnv::cdFadeStep(int mode) {
	_runtime->cdFadeStep(mode);
}

void RuntimeEnv::cdStop() {
	_runtime->cdStop();
}

// PostMessage WM_CLOSE to the main window
void RuntimeEnv::postClose() {
	g_ngi->quitGame();
}

void RuntimeEnv::showCursor(bool show) {
	_runtime->showCursor(show);
}

void RuntimeEnv::setCursorOver(int kind) {
	switch (kind) {
	case Dispatcher::kOverHand:
		_runtime->setCursorKind(Runtime::kCursorHand);
		break;

	case Dispatcher::kOverHit:
		_runtime->setCursorKind(Runtime::kCursorHit);
		break;

	default:
		_runtime->setCursorKind(Runtime::kCursorPointer);
		break;
	}
}

bool RuntimeEnv::cursorVisible() {
	return CursorMan.isVisible();
}

void RuntimeEnv::clearSceneScroll() {
	NGI::Scene *scene = g_ngi->_currentScene;

	if (scene) {
		scene->_x = 0;
		scene->_y = 0;
	}
}

void RuntimeEnv::cdPrepareTrack(int track) {
	_runtime->cdPlayTrack(track, false);
}

int RuntimeEnv::cdCurrentTrack() {
	return _runtime->cdCurrentTrack();
}

void RuntimeEnv::saveStage(int stage) {
	_runtime->saveStage(stage);
}

bool RuntimeEnv::restoreStage(int stage) {
	return _runtime->restoreStage(stage);
}

// the argument of game_resetState is the object the scene is reset for
void RuntimeEnv::resetState(int stage) {
	_runtime->resetState(stage != 0);
}

bool RuntimeEnv::onClick(const Common::Point &pos) {
	return _runtime->onClick(pos);
}

void RuntimeEnv::playLoss() {
	_runtime->moviePlayLoss();
}

void RuntimeEnv::playFinale() {
	_runtime->moviePlayFinale();
}

void RuntimeEnv::playBearCatch() {
	_runtime->moviePlayBearCatch();
}

void RuntimeEnv::fadeOut(int step) {
	_runtime->paletteFadeOut(step);
}

// Scene_setPalette (40F6D0) of the current scene
void RuntimeEnv::setPalette(int fade) {
	_runtime->sceneSetPalette(g_ngi->_currentScene, fade);
}

bool RuntimeEnv::aniPixelOverlap(AniObject *ani, AniObject *other) {
	return Mdream::aniPixelOverlap(ani, other);
}

bool RuntimeEnv::aniPixelOverlapGrid(AniObject *ani, AniObject *other, int &cell) {
	int16 value = 0;
	const bool result = Mdream::aniPixelOverlapGrid(ani, other, &value);

	cell = value;

	return result;
}

// the original never reads the flag of the sixth argument
void RuntimeEnv::aniSetStepMotion(AniObject *ani, int x, int y, int stepX, int stepY, int flag) {
	Mdream::aniSetStepMotion(ani, x, y, stepX, stepY);
}

void RuntimeEnv::aniStopMovement(AniObject *ani) {
	Mdream::aniStopMovement(ani);
}

void RuntimeEnv::aniStopMovementClearAnimEx(AniObject *ani) {
	Mdream::aniStopMovementClearAnimEx(ani);
}

// AniObject_hide (413240)
void RuntimeEnv::aniHide(AniObject *ani) {
	ani->hide();
}

// AniObject_show2 (413100)
void RuntimeEnv::aniShow2(AniObject *ani, int x, int y, int movementId) {
	ani->show2(x, y, movementId, 0);
}

void RuntimeEnv::aniUpdate(AniObject *ani) {
	Mdream::aniUpdate(ani);
}

void RuntimeEnv::aniSetFlags10(AniObject *ani, bool on) {
	Mdream::aniSetFlags10(ani, on);
}

// AniObject_startMovement (413280) does not read the last two words
void RuntimeEnv::aniStartMovement(AniObject *ani, int movementId, int queueId, int x, int y) {
	Mdream::aniStartMovement(ani, movementId, queueId);
}

void RuntimeEnv::aniStartAnimEx(AniObject *ani, int movementId, int queueId, int x, int y) {
	Mdream::aniStartAnimEx(ani, movementId, queueId);
}

MessageQueue *RuntimeEnv::aniGetLinkedMovements(AniObject *ani, int x, int y, int movement1, int movement2, int staticId) {
	return Mdream::aniGetLinkedMovements(ani, x, y, movement1, movement2, staticId);
}

// Movement_calcTotalOffset (412520): the x that the movement adds from its first frame to its last
int RuntimeEnv::aniMovementTotalOffsetX(AniObject *ani, int movementId) {
	Movement *mov = ani->getMovement(movementId);

	if (!mov)
		return 0;

	const int frame = mov->_curFrame;
	const float x = mov->_x;
	const float y = mov->_y;

	mov->_curFrame = 0;
	mov->updateCurrDynamicPhase();
	mov->_x = 0.0f;
	mov->_y = 0.0f;

	while (mov->setNext(nullptr, nullptr)) {
	}

	const int offset = mov->pivotX();

	mov->_x = x;
	mov->_y = y;
	mov->_curFrame = frame;
	mov->updateCurrDynamicPhase();

	return offset;
}

// Movement_gotoNextFrame (411F60) of the movement of the object
bool RuntimeEnv::aniGotoNextFrame(AniObject *ani) {
	Movement *mov = ani->currMovement();

	return mov && mov->setNext(nullptr, nullptr);
}

// MessageQueue_next (40A990)
void RuntimeEnv::queueNext(MessageQueue *queue) {
	if (queue)
		queue->next();
}

void RuntimeEnv::aniMoveToStatic(AniObject *ani, int staticId) {
	Mdream::aniMoveToStatic(ani, staticId);
}

// AniObject_unloadMovements (414980)
void RuntimeEnv::aniUnloadMovements(AniObject *ani) {
	ani->unloadMovements();
}

// Project_findScene (4104E0), Scene_reset (40F480), Scene_makeCurrent (40F590)
void RuntimeEnv::enterScene(int sceneId) {
	NGI::Scene *scene = _runtime->findScene(sceneId);

	if (scene) {
		g_ngi->_currentScene = scene;
		_runtime->resetScene(scene);
		_runtime->makeSceneCurrent(scene);
		g_ngi->_currArchive = scene->_libHandle.get();
	}
}

// Project_findScene (4104E0), Scene_setCurrentLib (40F6C0)
void RuntimeEnv::selectScene(int sceneId) {
	NGI::Scene *scene = _runtime->findScene(sceneId);

	if (scene) {
		g_ngi->_currentScene = scene;
		g_ngi->_currArchive = scene->_libHandle.get();
	}
}

void RuntimeEnv::clearAniMovements() {
	_runtime->clearAniMovements(g_ngi->_currentScene);
}

void RuntimeEnv::resetScene() {
	_runtime->resetScene(g_ngi->_currentScene);
}

int RuntimeEnv::loadStageWord() {
	return _runtime->loadStageWord();
}

void RuntimeEnv::createFinishedMarker() {
	_runtime->createFinishedMarker();
}

MessageQueue *RuntimeEnv::makeWalkQueue(int x, int y) {
	return _runtime->makeWalkQueue(x, y);
}

bool RuntimeEnv::heroFacesRight() {
	return _runtime->heroFacesRight();
}

bool RuntimeEnv::clickStick() {
	return _runtime->clickStick();
}

AniObject *RuntimeEnv::findNeighbourMushroom(int dir) {
	return _runtime->findNeighbourMushroom(dir);
}

int RuntimeEnv::computeScroll(int scroll) {
	return _runtime->computeScroll(scroll);
}

void RuntimeEnv::startStoneFall(int dir) {
	_runtime->startStoneFall(dir);
}

MessageQueue *RuntimeEnv::makeGoatSpeechQueue(int goatId) {
	return _runtime->makeGoatSpeechQueue(goatId);
}

void RuntimeEnv::aniGotoMovementEnd(AniObject *ani) {
	Mdream::aniGotoMovementEnd(ani);
}

void RuntimeEnv::aniMoveToStaticChain(AniObject *ani, int staticId) {
	Mdream::aniMoveToStaticChain(ani, staticId);
}

void RuntimeEnv::aniSetMessageQueue(AniObject *ani, MessageQueue *queue) {
	Mdream::aniSetQueue(ani, queue);
}

AlbumOverlay *RuntimeEnv::createAlbumOrder(int index, int picture) {
	return createAlbumOrderGame(&_runtime->dispatcher(), index, picture);
}

AlbumOverlay *RuntimeEnv::createAlbumPuzzle15(int piece, int size) {
	AlbumOverlay *overlay = NGI::Mdream::createAlbumPuzzle15(&_runtime->dispatcher(), piece, size);

	albumPlanStart(overlay, 1);

	return overlay;
}

AlbumOverlay *RuntimeEnv::createAlbumPaint(int piece) {
	AlbumOverlay *overlay = NGI::Mdream::createAlbumPaint(&_runtime->dispatcher(), piece);

	albumPlanStart(overlay, 2);

	return overlay;
}

AlbumOverlay *RuntimeEnv::createAlbumJigsaw(int piece) {
	AlbumOverlay *overlay = NGI::Mdream::createAlbumJigsaw(&_runtime->dispatcher(), piece);

	albumPlanStart(overlay, 3);

	return overlay;
}

// the bit of the game in the solved mask (+4 of the album object)
void RuntimeEnv::albumSetKind(AlbumOverlay *overlay, int bits) {
	static_cast<AlbumScreen *>(overlay)->_kind = bits;
}

} // End of namespace Mdream

} // End of namespace NGI
