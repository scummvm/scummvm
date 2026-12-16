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

#ifndef NGI_PILOT7_PILOT7_H
#define NGI_PILOT7_PILOT7_H

namespace NGI {

class Scene;
class Command;
struct Entrance;

// Pilot Brothers. The Olympiad (2004): ported from pilot7.exe
// pilot7.cpp
class GameVar;

int defaultUpdateCursor();

namespace Pilot7 {

bool load(int boot);

// Scene functions, one set per case of doSetScene (0x406DF0)

void scene01_loadSettings(Scene *sc, GameVar *var);
void scene01_initScene(Scene *sc, int entrance);
int sceneHandler01(Command *cmd);
int scene01_updateCursor();

void scene02_loadSettings(Scene *sc, GameVar *var);
void scene02_initScene(Scene *sc, int entrance);
int sceneHandler02(Command *cmd);
int scene02_updateCursor();

void scene03_loadSettings(Scene *sc, GameVar *var);
void scene03_initScene(Scene *sc, int entrance);
int sceneHandler03(Command *cmd);
int scene03_updateCursor();

void scene04_loadSettings(Scene *sc, GameVar *var);
void scene04_initScene(Scene *sc, int entrance);
int sceneHandler04(Command *cmd);
int scene04_updateCursor();

void scene05_loadSettings(Scene *sc, GameVar *var);
void scene05_initScene(Scene *sc, int entrance);
int sceneHandler05(Command *cmd);
int scene05_updateCursor();

void scene06_loadSettings(Scene *sc, GameVar *var);
void scene06_initScene(Scene *sc, int entrance);
int sceneHandler06(Command *cmd);
int scene06_updateCursor();

void scene07_loadSettings(Scene *sc, GameVar *var);
void scene07_initScene(Scene *sc, int entrance);
int sceneHandler07(Command *cmd);
int scene07_updateCursor();

void scene08_loadSettings(Scene *sc, GameVar *var);
void scene08_initScene(Scene *sc, int entrance);
int sceneHandler08(Command *cmd);
int scene08_updateCursor();

void scene09_loadSettings(Scene *sc, GameVar *var);
void scene09_initScene(Scene *sc, int entrance);
int sceneHandler09(Command *cmd);
int scene09_updateCursor();

void scene10_loadSettings(Scene *sc, GameVar *var);
void scene10_initScene(Scene *sc, int entrance);
int sceneHandler10(Command *cmd);
int scene10_updateCursor();

void scene11_loadSettings(Scene *sc, GameVar *var);
void scene11_initScene(Scene *sc, int entrance);
int sceneHandler11(Command *cmd);
int scene11_updateCursor();

void scene12_loadSettings(Scene *sc, GameVar *var);
void scene12_initScene(Scene *sc, int entrance);
int sceneHandler12(Command *cmd);
int scene12_updateCursor();

void scene13_loadSettings(Scene *sc, GameVar *var);
void scene13_initScene(Scene *sc, int entrance);
int sceneHandler13(Command *cmd);
int scene13_updateCursor();

void scene14_loadSettings(Scene *sc, GameVar *var);
void scene14_initScene(Scene *sc, int entrance);
int sceneHandler14(Command *cmd);
int scene14_updateCursor();

void scene15_loadSettings(Scene *sc, GameVar *var);
void scene15_initScene(Scene *sc, int entrance);
int sceneHandler15(Command *cmd);
int scene15_updateCursor();

void scene16_loadSettings(Scene *sc, GameVar *var);
void scene16_initScene(Scene *sc, int entrance);
int sceneHandler16(Command *cmd);
int scene16_updateCursor();

void scene17_loadSettings(Scene *sc, GameVar *var);
void scene17_initScene(Scene *sc, int entrance);
int sceneHandler17(Command *cmd);
int scene17_updateCursor();

void scene18_loadSettings(Scene *sc, GameVar *var);
void scene18_initScene(Scene *sc, int entrance);
int sceneHandler18(Command *cmd);
int scene18_updateCursor();

void scene19_loadSettings(Scene *sc, GameVar *var);
void scene19_initScene(Scene *sc, int entrance);
int sceneHandler19(Command *cmd);
int scene19_updateCursor();

void scene20_loadSettings(Scene *sc, GameVar *var);
void scene20_initScene(Scene *sc, int entrance);
int sceneHandler20(Command *cmd);
int scene20_updateCursor();

void sceneCloak01_loadSettings(Scene *sc, GameVar *var);
void sceneCloak01_initScene(Scene *sc, int entrance);
int sceneHandlerCloak01(Command *cmd);

void sceneCloak02_loadSettings(Scene *sc, GameVar *var);
void sceneCloak02_initScene(Scene *sc, int entrance);
int sceneHandlerCloak02(Command *cmd);

void sceneCloak03_loadSettings(Scene *sc, GameVar *var);
void sceneCloak03_initScene(Scene *sc, int entrance);
int sceneHandlerCloak03(Command *cmd);

void sceneCloak04_loadSettings(Scene *sc, GameVar *var);
void sceneCloak04_initScene(Scene *sc, int entrance);
int sceneHandlerCloak04(Command *cmd);

void sceneCloak05_loadSettings(Scene *sc, GameVar *var);
void sceneCloak05_initScene(Scene *sc, int entrance);
int sceneHandlerCloak05(Command *cmd);

void sceneCloak06_loadSettings(Scene *sc, GameVar *var);
void sceneCloak06_initScene(Scene *sc, int entrance);
int sceneHandlerCloak06(Command *cmd);

void sceneCloak07_loadSettings(Scene *sc, GameVar *var);
void sceneCloak07_initScene(Scene *sc, int entrance);
int sceneHandlerCloak07(Command *cmd);

void sceneIntro_loadSettings(Scene *sc, GameVar *var);
void sceneIntro_initScene(Scene *sc, int entrance);
int sceneHandlerIntro(Command *cmd);
int sceneIntro_updateCursor();

void sceneMap_loadSettings(Scene *sc, GameVar *var);
void sceneMap_initScene(Scene *sc, int entrance);
int sceneHandlerMap(Command *cmd);

} // End of namespace Pilot7

} // End of namespace NGI

#endif
