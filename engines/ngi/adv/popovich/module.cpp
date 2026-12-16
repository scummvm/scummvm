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
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/module.h"
#include "ngi/adv/popovich/overrides.h"

namespace NGI {

namespace Popovich {

bool Module::doSetScene(const Entrance &entrance) {
	return Popovich::doSetScene(entrance);
}

bool Module::canSaveGameState() {
	return canSaveGame();
}

Common::Error Module::loadGameState(int slot) {
	while (_vm->_modalObject)
		_vm->deleteModalObject();

	if (Popovich::loadGame(slot))
		return Common::kNoError;

	return Common::kReadingFailed;
}

Common::Error Module::saveGameState(int slot, const Common::String &description, bool isAutosave) {
	if (Popovich::saveGame(slot, description))
		return Common::kNoError;

	return Common::kWritingFailed;
}

bool Module::loadGameData(int scene) {
	return Popovich::load(scene);
}

void Module::restartGame() {
	Popovich::restartGame();
}

void Module::restartFromLoop() {
	Popovich::restartGame();
}

void Module::freeGameLoader() {
	Popovich::GameLoader_freeMem();
}

void Module::storeSettings() {
	Popovich::storeVolumeToRegistry();
}

bool Module::updateEvents() {
	return Popovich::updateEvents();
}

bool Module::updateDue(uint32 elapsed) {
	return Popovich::updateDue(elapsed);
}

uint32 Module::frameMs() {
	return Popovich::g_frameMs;
}

uint32 Module::passDelay(uint32 sinceUpdate, bool fastUpdates, bool timedUpdates) {
	if (fastUpdates)
		return 1;

	return Popovich::passDelay(sinceUpdate);
}

void Module::updateCursorCommon() {
	Popovich::updateCursorCommon();
}

void Module::closeModalObject() {
	Popovich::modalClosed();
}

void Module::messageQueueCallback1(MessageQueue *queue, int par) {
	Popovich::messageQueueCallback1(queue, par);
}

Scene *Module::createScene(int sceneId) {
	return Popovich::createSceneObject(sceneId);
}

BehaviorController *Module::createBehaviorController() {
	return new Behavior();
}

InteractionController *Module::createInteractionController() {
	return new Interactions();
}

MctlCompound *Module::createMctlCompound() {
	return new Motion();
}

// ModalVideoPlayer_ctor (427EF0): popovich stops the sounds and the music
void Module::onVideoPlayerCreated() {
	soundLists_stopAll();
	_vm->stopAllSoundStreams();
}

// ModalVideoPlayer_play (428080): the screen is black before the video starts
void Module::onVideoPlay() {
	video_clearScreen();
}

GameLoader *Module::createGameLoader() {
	return new Loader();
}

CursorController *Module::createInputController() {
	return new InputController();
}

int (*Module::messageHandler3())(Command *cmd) {
	return Popovich::global_messageHandler3;
}

// the 2005 build has Unk3_sub_4477A0 (440400)
bool Module::handleUnk3Message(Command *cmd) {
	Popovich::Unk3_sub_4477A0(static_cast<uint16>(cmd->_parentId), cmd->_z);
	return true;
}

bool Module::handleSoundMessage(Command *cmd) {
	Popovich::global_messageHandler4_sound(cmd);
	return true;
}

Scene *Module::findScene(int sceneId) {
	return Popovich::findScene(sceneId);
}

// the scroll step of the engine is the global 47B568
void Module::updateScrollSpeed() {
	_vm->_scrollSpeed = g_scrollSpeed;
}

// the virtual screen of Ngi32 is 32 bit (ngiTuneDirectDraw 10001A80) whatever the host has
Graphics::PixelFormat Module::screenFormat(const Graphics::PixelFormat &host) {
	return Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24);
}

int Module::stateOfObject(const Common::String &name) {
	return logicVar_get(name.c_str());
}

// the video window of the original closes over the black screen that was flushed before it started
void Module::onVideoEnd() {
	video_clearScreen();
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

} // End of namespace Popovich

} // End of namespace NGI
