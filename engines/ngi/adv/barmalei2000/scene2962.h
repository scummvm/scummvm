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

#ifndef NGI_BARMALEI2000_SCENE2962_H
#define NGI_BARMALEI2000_SCENE2962_H

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 12 (scene 2962, the tied hippo, and the scenes inside it) */
struct HippoState {
	/** inputEnabled12 (4F0B8C): the clicks are taken, the message 2100 sets it */
	int _inputEnabled = 0;
	/** selectedItem12 (4F0B14): the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** hippoReady (4F0B94): the hippo may be animated at random */
	bool _hippoReady = false;
	/** hippoWakePending (4F0B98): the hippo wakes when the boy has passed 400 */
	bool _hippoWakePending = false;
	/** hippoState (4E2358): the message 2100 of the hippo sets it, 0 stops its idle animations */
	int _hippoState = 1;
	/** hippoPicX, hippoPicY (4F0B20, 4F0B24): where the picture 2988 stands */
	int _hippoPicX = 0;
	int _hippoPicY = 0;
	/** sceneChangeStep (4F0BA0), sceneChangeKind (4E239C): 0 bridge, 1 robber, 2 back to the hippo */
	bool _sceneChangeStep = false;
	int _sceneChangeKind = -1;
	/** stage12ClickCount (4F0B9C): the clicks on the hippo at the last step of the progress */
	int _clickCount = 0;
	/** tickA (4F0B08), tickB (4F0B18), tickC (4F0B28), tickD (4F0B2C), dword_4F0B30, dword_4F0B10 */
	TimedCommand *_timerA = nullptr;
	TimedCommand *_timerB = nullptr;
	TimedCommand *_timerC = nullptr;
	TimedCommand *_timerD = nullptr;
	TimedCommand *_timerHelper = nullptr;
	TimedCommand *_timerHippo = nullptr;
	/** parrotPerchA, parrotPerchB, parrotPerchC (4F0B34, 4F0B38, 4F0B0C): the lines of the parrot */
	int _perchCount = 0;
	const uint16 *_perchLines = nullptr;
	const int *_perchGate = nullptr;
};

/** The state of the stage */
HippoState &hippoState();

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
