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

#ifndef MAGICTURN_GAME_H
#define MAGICTURN_GAME_H

#include "math/vector2d.h"

#include "magicturn/camera.h"
#include "magicturn/input.h"
#include "magicturn/pathmanager.h"
#include "magicturn/player.h"
#include "magicturn/script.h"
#include "magicturn/soundmanager.h"
#include "magicturn/textmanager.h"
#include "magicturn/world.h"

namespace MagicTurn {

/** The state of the game and its logic. The scripts have access to everything. */
class Game {
public:
	static const int kStepMillis = 5;

	Game(Common::RandomSource &rnd, Audio::Mixer &mixer);

	/** Load or save the state of the game. Like in the original, the sounds that are playing are not restored. */
	void syncGame(Common::Serializer &s);

	/** Run a game step, which lasts kStepMillis */
	void step(const Input &input);

	/** Update what only changes once per frame */
	void prepareFrame();

	Common::RandomSource &_rnd;
	Input _input; // For the current step
	World _world;
	Player _player;
	Script _script;
	PathManager _pathManager;
	ReadPathManager _readPathManager;
	TextManager _textManager;
	Camera _camera;
	SoundManager _soundManager;

	bool _playerControl; // False during the cutscenes
	bool _cameraFollowsPlayer;
	bool _fastForward;
	bool _subtitles;
	bool _invertY;
	bool _finished;
	uint _stepCount;
	uint _frameCount;
	Math::Vector2d _cursor;

	// Screen effects
	int _fadeLevel;  // From 0 to 255, which is black
	int _logoLevel;  // Brightness of the logo, from 0 to 255
	int _textEffect; // See TextManager::Effect
	bool _noiseEffect;

private:
	void moveCursor();
	void runScripts();
};

} // End of namespace MagicTurn

#endif // MAGICTURN_GAME_H
