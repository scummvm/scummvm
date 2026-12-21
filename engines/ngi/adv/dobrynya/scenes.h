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

#ifndef NGI_DOBRYNYA_SCENES_H
#define NGI_DOBRYNYA_SCENES_H

#include "common/scummsys.h"

// The scene functions that doSetScene (4049D0) sets for every scene of the game.

namespace NGI {

class CObject;
class Command;
class Scene;
struct Entrance;

namespace Dobrynya {

void scene11_initScene(Scene *scene); // 40ADB0
void scene12_initScene(Scene *scene, const Entrance &entrance); // 40B2F0
void scene13_initScene(Scene *scene); // 40B370
void scene14_initScene(Scene *scene, const Entrance &entrance); // 40B590
void scene21_initScene(Scene *scene); // 40CA60
void scene22_initScene(Scene *scene, const Entrance &entrance); // 40CE20
void scene23_initScene(Scene *scene); // 40D250
void scene24_initScene(Scene *scene); // 40D730
void scene25_initScene(Scene *scene); // 40DB80
void scene26_initScene(Scene *scene, const Entrance &entrance); // 40DDC0
void scene27_initScene(Scene *scene); // 40E8F0
void scene31_initScene(Scene *scene, const Entrance &entrance); // 40F0B0
void scene32_initScene(Scene *scene, const Entrance &entrance); // 40F320
void scene33_initScene(Scene *scene, const Entrance &entrance); // 40F800
void scene34_initScene(Scene *scene, const Entrance &entrance); // 410050
void scene35_initScene(Scene *scene, const Entrance &entrance); // 410A10
void scene36_initScene(Scene *scene, const Entrance &entrance); // 4126B0
void scene37_initScene(Scene *scene); // 412970
void scene41_initScene(Scene *scene, const Entrance &entrance); // 414B60
void scene42_initScene(Scene *scene, const Entrance &entrance); // 414FD0
void scene43_initScene(Scene *scene); // 415240
void scene44_initScene(Scene *scene, const Entrance &entrance); // 415410
void scene45_initScene(Scene *scene); // 415F60
void scene46_initScene(Scene *scene, const Entrance &entrance); // 416170
void scene47_initScene(Scene *scene, const Entrance &entrance); // 416320
void scene51_initScene(Scene *scene); // 417820
void scene52_initScene(Scene *scene, const Entrance &entrance); // 417B60
void scene53_initScene(Scene *scene); // 417D70
void scene54_initScene(Scene *scene); // 417FF0
void scene55_initScene(Scene *scene, const Entrance &entrance); // 418270
void scene56_initScene(Scene *scene, const Entrance &entrance); // 419150
void scene61_initScene(Scene *scene); // 419C90
void scene62_initScene(Scene *scene); // 419F10
void scene63_initScene(Scene *scene, const Entrance &entrance); // 41A6C0
void scene64_initScene(Scene *scene, const Entrance &entrance); // 41E840
void scene65_initScene(Scene *scene); // 41EB50
void scene55Mini_initScene(Scene *scene); // 4187F0

int sceneHandler11(Command *cmd); // 40ACA0
int sceneHandler12(Command *cmd); // 40B240
int sceneHandler13(Command *cmd); // 40B330
int sceneHandler21(Command *cmd); // 40C8B0
int sceneHandler22(Command *cmd); // 40CD40
int sceneHandler23(Command *cmd); // 40D1E0
int sceneHandler24(Command *cmd); // 40D680
int sceneHandler25(Command *cmd); // 40D990
int sceneHandler31(Command *cmd); // 40EFA0
int sceneHandler32(Command *cmd); // 40F2A0
int sceneHandler35(Command *cmd); // 4109B0
int sceneHandler36(Command *cmd); // 4124D0
int sceneHandler37(Command *cmd); // 412920
int sceneHandler41(Command *cmd); // 414A10
int sceneHandler42(Command *cmd); // 414F50
int sceneHandler52(Command *cmd); // 417AE0
int sceneHandler56(Command *cmd); // 419040
int sceneHandler63(Command *cmd); // 41A680
int sceneHandler65(Command *cmd); // 41EAE0
int sceneHandler55Mini(Command *cmd); // 418790

int scene34_updateCursor_410030(int *cursor, int objectId, CObject *arg3); // 410030
int scene35_updateCursor(int *cursor, int objectId, CObject *arg3); // 4109A0
int scene44_cursorCallback(int *cursor, int objectId, CObject *arg3); // 4153B0
int scene61_updateCursor(int *cursor, int objectId, CObject *arg3); // 419C60
int scene55Mini_updateCursor(int *cursor, int objectId, CObject *arg3); // 418760

void scene63_draw(); // 41A560

} // End of namespace Dobrynya

} // End of namespace NGI

#endif
