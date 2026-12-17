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

#ifndef NGI_LUNTIK_MODULE_H
#define NGI_LUNTIK_MODULE_H

#include "ngi/adv/dobrynya/module.h"

namespace NGI {

struct Entrance;
class CObject;

namespace Luntik {

// A scene of the game: doSetScene (4021C0) calls its init function, adds its message handler and
// sets the
// cursor and frame callbacks; a mini game scene is one row of the table of its game module
struct SceneCase {
	int _id;
	const char *_name;
	// the scene objects of the scene are made here (sc10_init 409070, playroomHub_init 40F1D0 ...)
	void (*_init)(Scene *scene, const Entrance &entrance);
	// message handler 2 (sc10_messageHandler 408F80 ...)
	int (*_handler)(Command *cmd);
	// the callback of the cursor of the scene (nullsub_2 in most), the draw hook of the frame
	// (g_sceneDrawHook 488114)
	int (*_cursor)(int *cursor, int objectId, CObject *arg3);
	void (*_frame)();
};

// The engine of luntik.exe (Luntik, learn with Luntik): the engine of Dobrynya with a kids game
// layer.
// The family of games (luntik, luntik2, luntik3) shares it, a game gives the scene table and its
// start
class Module : public Dobrynya::Module {
public:
	explicit Module(NGIEngine *vm) : Dobrynya::Module(vm) {}

	// 1024 x 768
	Common::Point screenSize() override { return Common::Point(1024, 768); }

	bool doSetScene(const Entrance &entrance) override;
	bool loadGameData(int scene) override;
	void restartGame() override;
	void restartFromLoop() override;
	void freeGameLoader() override;
	void updateCursorCommon() override;
	void closeModalObject() override;
	void updateScrollSpeed() override;
	bool isInventoryDrawn() override { return false; }

	// the row of the scene, null when the game has none
	virtual const SceneCase *findSceneCase(int sceneId) const = 0;
	// loadGam (401D00) at its end: the first scene (the intro or the first playroom), boot is
	// --boot-param
	virtual void startGame(int boot) = 0;
	// game_newGame (401EE0): the scene after the start of a new game
	virtual void enterNewGame() = 0;
};

} // End of namespace Luntik

} // End of namespace NGI

#endif
