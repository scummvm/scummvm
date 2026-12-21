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



#ifndef NGI_ANIGAMES_CLIENT_CUTSCENES_H
#define NGI_ANIGAMES_CLIENT_CUTSCENES_H

#include "ngi/adv/anigames/client/processor.h"

namespace NGI {

namespace AniGames {

/** The codes of the scenes: the code a scene finishes with starts the next one */
enum ProcessCode {
	kProcessEnd = 1,
	kProcessRussia = 17,
	kProcessAutumn = 18,
	kProcessHasan = 19,
	kProcessScheme1 = 20,
	kProcessScheme2 = 21,
	kProcessScheme3 = 22,
	kProcessScheme4 = 23,
	kProcessSpring1 = 24,
	kProcessSpring2 = 25,
	kProcessSummer = 26,
	kProcessWinter1 = 27,
	kProcessWinter2 = 28,
	kProcessWinterPanorama = 29,
	kProcessOutroWin = 30,
	kProcessOutroLose = 31,
	kProcessOutroTime = 32
};

/** The screen fades out over the time from START_FADE to EXIT_TIME; a fade that takes more than a
 *  second leaves a black screen that fades in again, and the result is true */
bool fadeScreenOut(GameSystem *system, ParamList *params);

/** The class of a cut scene or an outro, null for the slots of the games */
ClientScene *createCutScene(SceneSlot slot, GameSystem *system);

/** The scenes of scheme.cpp and outros.cpp */
ClientScene *createSchemeScene(GameSystem *system);
ClientScene *createOutroWinScene(GameSystem *system);
ClientScene *createOutroLoseScene(GameSystem *system);

} // End of namespace AniGames

} // End of namespace NGI

#endif
