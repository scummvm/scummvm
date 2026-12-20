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

#include "ngi/adv/halge/game.h"
#include "ngi/adv/halge/mainroom.h"
#include "ngi/adv/halge/scenes.h"

namespace NGI {

namespace Halge {

namespace {

// Scene0699_handleMessage (410F00), Scene0700..0702_handleMessage
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);
	game._mainRoom->handleMessage(message);
}

// Scene0699_init (410F40)
void init699(Game &game) {
	game._scene->reset();
	game._handler = handler;
	game._mainRoom->stageInit();
}

// Scene0700_init, Scene0701_init, Scene0702_init: the hero is the animation 2 until the room starts
void initRoom(Game &game) {
	game._scene->reset();
	game._hero = game._scene->aniById(2, 0);
	game._handler = handler;
	game._mainRoom->stageInit();
	game._scene->update(0);
}

} // End of anonymous namespace

// The four main rooms: the scenes 699 to 702 are the stages 50 to 53
void registerScene0699(Game &game) {
	game.registerStage(50, init699);
}

void registerScene0700(Game &game) {
	game.registerStage(51, initRoom);
}

void registerScene0701(Game &game) {
	game.registerStage(52, initRoom);
}

void registerScene0702(Game &game) {
	game.registerStage(53, initRoom);
}

} // End of namespace Halge

} // End of namespace NGI
