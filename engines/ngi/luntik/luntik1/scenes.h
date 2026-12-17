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

#ifndef NGI_LUNTIK_LUNTIK1_SCENES_H
#define NGI_LUNTIK_LUNTIK1_SCENES_H

#include "ngi/luntik/framework.h"

// The scenes of luntik.exe. A scene has an init function that makes its scene objects (derived from
// Luntik::SceneObject or Luntik::LevelObject, added with Luntik::addSceneObject; init(scene) of
// every
// object runs after the init function, handleMessage and update come from the message handler of
// the scene)
// and a message handler (kind 17 messages are forwarded to the objects by
// sceneHandler_forwardOnly, the
// handler adds the messages of the scene). The row of the scene in Luntik1::Module::findSceneCase
// names them

namespace NGI {

struct Entrance;
class Command;
class Scene;

namespace Luntik {

namespace Luntik1 {

// The playrooms: sc10_init (409070) and playroomHub_init (40F1D0) for SC_20, SC_30, SC_40 and SC_50
void sc10_init(Scene *scene, const Entrance &entrance);
void playroomHub_init(Scene *scene, const Entrance &entrance);
int sc10_messageHandler(Command *cmd); // 408F80
int sc20_messageHandler(Command *cmd); // 40B950
int sc30_messageHandler(Command *cmd); // 40F0E0
int sc40_messageHandler(Command *cmd); // 4126D0
int sc50_messageHandler(Command *cmd); // 414430

// The scene of the intro, the credits at the start (intro_start 416FE0, cursorCallback_hide 416FA0)
void intro_start(Scene *scene, const Entrance &entrance);
int cursorCallback_hide(int *cursor, int objectId, CObject *arg3);
// mainmenu_drawBackground (416FB0): the frame hook of the intro, a black screen
void mainmenu_drawBackground();

// The ten mini games
void sc11_init(Scene *scene, const Entrance &entrance); // 4093C0
int sc11_messageHandler(Command *cmd); // 409330
void sc12_init(Scene *scene, const Entrance &entrance); // 40A600
int sc12_messageHandler(Command *cmd); // 40A590
void sc21_init(Scene *scene, const Entrance &entrance); // 40BBA0
int sc21_messageHandler(Command *cmd); // 40BB10
void sc22_init(Scene *scene, const Entrance &entrance); // 40D880
int sc22_messageHandler(Command *cmd); // 40D7A0
void sc31_init(Scene *scene, const Entrance &entrance); // 40F2B0
int sc31_messageHandler(Command *cmd); // 40F220
void sc32_init(Scene *scene, const Entrance &entrance); // 410C80
int sc32_messageHandler(Command *cmd); // 410C10
void sc41_init(Scene *scene, const Entrance &entrance); // 412860
int sc41_messageHandler(Command *cmd); // 4127F0
void sc42_init(Scene *scene, const Entrance &entrance); // 413620
int sc42_messageHandler(Command *cmd); // 4135B0
void sc51_init(Scene *scene, const Entrance &entrance); // 4145E0
int sc51_messageHandler(Command *cmd); // 414550
void sc52_init(Scene *scene, const Entrance &entrance); // 415BB0
int sc52_messageHandler(Command *cmd); // 415B20

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI

#endif
