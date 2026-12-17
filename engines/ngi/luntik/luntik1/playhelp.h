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

#ifndef NGI_LUNTIK_LUNTIK1_PLAYHELP_H
#define NGI_LUNTIK_LUNTIK1_PLAYHELP_H

#include "common/array.h"

// The small calls that the mini games of luntik.exe repeat inline (a new Command and its post, the
// test of the dialogs, rand() and the copy of an ani into the scene)

namespace NGI {

class AniObject;
class Scene;

namespace Luntik {

namespace Luntik1 {

namespace PlayHelp {

// Command_ctorDefault, kind 17 and the number, the flag 2 of the excFlags, Command_postMessage
void postMessage(int number);
// the same with the word parameter (+8) of the command
void postMessage(int number, int param);
// CDialogController_isTalking (437710) of the dialogs of the scene on the screen, mode 0
bool isTalking();
// CDialogController_stopTalk (438110) of the dialogs of the scene on the screen, 0 stops the speech
void stopTalk();
// AniObject_hitTestAlpha (4044A0) at the cursor (Point of the original), false without a picture
bool hitCursor(AniObject *ani);
// rand() of the C runtime, 0 to 32767
int cRand();
// the ani of the scene copied into the scene (AniObject_ctorCopy, Scene_addAni), null without it
AniObject *copyAni(Scene *scene, int aniId);
// the entrance of a scene by its preload: GameLoader_preloadScene (445F00)
void preloadScene(int sceneId, int entranceId);

} // End of namespace PlayHelp

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI

#endif
