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

#ifndef NGI_POPOVICH_POPOVICH_H
#define NGI_POPOVICH_POPOVICH_H

#include "common/scummsys.h"

// 3 Bogatyrs: Alesha Popovich and Tugarin the Serpent (2005): ported from popovich.exe
// The scene functions, one set per case of doSetScene (402690), with the names of the IDB.
// The signatures are a first draft from the call sites: the scene lane corrects them.
// Cursor callback (sceneCursorCallback, 47D1CC): the cursor id to change and the object under it.
// Frame callback (sceneFrameCallback, 47EC80): no arguments.
// The enter callback (411EE0) is common (lane F1).

namespace NGI {

class AniObject;
class CObject;
class GameObject;
class Scene;
class Command;
class ModalVideoPlayer;
struct Entrance;

namespace Popovich {

// ---- S1 ----
// The video of a scene (scene11.cpp): the modal is set by the caller, the video plays at once
void scene_playVideo(ModalVideoPlayer *player, const char *name);

// SC_11
void scene11_initScene(Scene *sc); // 0x40B1D0
int sceneHandler11(Command *cmd); // 0x40AE80

// SC_12
void scene12_initScene(Scene *sc); // 0x40C010
int sceneHandler12(Command *cmd); // 0x40BF20
void scene12_update(); // 0x40BF10: scene12_poleUpdate (40BE30), then the code at 40BD90

// SC_13
void scene13_initScene(Scene *sc); // 0x40CB80
int sceneHandler13(Command *cmd); // 0x40CA30
int scene13_cursorCallback(int *cursor, int objectId, CObject *arg3); // 0x40C9D0
void scene13_update(); // 0x40C9F0

// SC_14
void scene14_initScene(Scene *sc); // 0x40D000
int sceneHandler14(Command *cmd); // 0x40CFD0

// SC_15
void scene15_initScene(Scene *sc); // 0x40D480
int sceneHandler15(Command *cmd); // 0x40D300

// SC_16
void scene16_initScene(Scene *sc); // 0x40D8F0
int sceneHandler16(Command *cmd); // 0x40D7F0

// SC_17
void scene17_initScene(Scene *sc); // 0x40E8A0
int sceneHandler17(Command *cmd); // 0x40E7B0
void scene17_update(); // 0x40E6A0

// ---- end S1 ----

// ---- S2 ----
// SC_21
void scene21_initScene(Scene *sc, const Entrance &entrance); // 0x40F440
int sceneHandler21(Command *cmd); // 0x40F370
int scene21_cursorCallback(int *cursor, int objectId, CObject *arg3); // 0x40F310
void scene21_flickerLights(); // 0x40F360

// SC_22
void scene22_initScene(Scene *sc); // 0x4104A0
int sceneHandler22(Command *cmd); // 0x4103A0
void scene22_flickerLights(); // 0x410390

// SC_23
void scene23_initScene(Scene *sc); // 0x410DC0
int sceneHandler23(Command *cmd); // 0x410BF0
int scene23_updateCursor(int *cursor, int objectId, CObject *arg3); // 0x410B80
void scene23_update(); // 0x410BB0

// SC_25
void scene25_initScene(Scene *sc, const Entrance &entrance); // 0x4124E0
int scene25_handler(Command *cmd); // 0x412330
void scene25_update(); // 0x412320

// ---- end S2 ----

// ---- S3 ----
// SC_31
void scene31_initScene(Scene *sc); // 0x413CD0
int scene31_handler(Command *cmd); // 0x4134B0
int scene31_updateCursor(int *cursor, int objectId, CObject *arg3); // 0x413240
void scene31_updateScreen(); // 0x4134A0

// SC_32
void scene32_initScene(Scene *sc); // 0x4142D0
int scene32_handler(Command *cmd); // 0x4140F0

// SC_33
void scene33_initScene(Scene *sc); // 0x414770
int scene33_handler(Command *cmd); // 0x4145D0
int scene33_updateCursor(int *cursor, int objectId, CObject *arg3); // 0x4145A0

// SC_34
void scene34_initScene(Scene *sc); // 0x4152A0
int scene34_handler(Command *cmd); // 0x4150B0
int scene34_updateCursor(int *cursor, int objectId, CObject *arg3); // 0x415080

// SC_35
void scene35_initScene(Scene *sc); // 0x415700
int scene35_handler(Command *cmd); // 0x415520
void scene35_update(); // 0x415510

// SC_36
void scene36_initScene(Scene *sc); // 0x415D90
int scene36_handler(Command *cmd); // 0x415CC0
void scene36_flickerLight(); // 0x415B70

// SC_37
void scene37_initScene(Scene *sc); // 0x416E70
int scene37_handler(Command *cmd); // 0x416C50
void scene37_update(); // 0x416140

// ---- end S3 ----

// ---- S4 ----

// The powder keg, shared by the scenes 43 to 47 (scene43.cpp)
int keg_updateCursor(int *cursor, int objectId, CObject *arg3); // 0x4182E0
void keg_aleshaComment(int talkId); // 0x41A170
void keg_loadState(); // 0x41A230
void keg_updateInventory(); // 0x41A250
bool keg_isReadyToPlace(); // 0x41A4A0
extern int g_kegState; // 0x47F550
extern uint16 g_kegSelected; // 0x47F554
extern AniObject *g_kegAni; // 0x47F558
extern int g_kegPlaced; // 0x47F5C8
extern AniObject *g_scene46Fitil; // 0x47F56C (scene46.cpp)

// Not LOGICVARs of popovich.xml (the lookup finds nothing) or a state, windows-1251 bytes
static const char kS4_StateTechet[] = "\xD2\xE5\xF7\xE5\xF2"; // Течет: the state of Вода
static const char kS4_VarSteluLifta[] = "\xD1\xF2\xE5\xED\xE0_\xEB\xE8\xF4\xF2\xE0"; // Стена_лифта
static const char kS4_VarFitilVBochke[] = "\xD4\xE8\xF2\xE8\xEB\xFC_\xE2_\xE1\xEE\xF7\xEA\xE5"; // Фитиль_в_бочке

// SC_41
void GameObject_setName(GameObject *object, const Common::String &name); // 0x4176A0
void scene41_initScene(Scene *sc, const Entrance &entrance); // 0x417830
int scene41_handler(Command *cmd); // 0x417760

// SC_42
void scene42_initScene(Scene *sc); // 0x417E20
int scene42_handler(Command *cmd); // 0x417C80

// SC_43
void scene43_initScene(Scene *sc); // 0x418480
int scene43_handler(Command *cmd); // 0x418300

// SC_44
void scene44_initScene(Scene *sc); // 0x418A80
int scene44_handler(Command *cmd); // 0x418960
void scene44_fadeBearSmoke(); // 0x418950

// SC_45
void scene45_initScene(Scene *sc); // 0x419650
int scene45_handler(Command *cmd); // 0x419440

// SC_46
void scene46_initScene(Scene *sc); // 0x41A890
int scene46_handler(Command *cmd); // 0x41A540
int scene46_updateCursor(int *cursor, int objectId, CObject *arg3); // 0x41A4D0
void scene46_updateArrows(); // 0x41A530

// SC_47
void scene47_initScene(Scene *sc); // 0x41B6F0
int sceneHandler47(Command *cmd); // 0x41B5B0
void scene47_update(); // 0x41B590

// ---- end S4 ----

// ---- S5 ----
// SC_48
void scene48_initScene(Scene *sc); // 0x41CA00
int sceneHandler48(Command *cmd); // 0x41C880
int scene48_saveCursor(int *cursor, int objectId, CObject *arg3); // 0x41C870

// SC_51
void scene51_initScene(Scene *sc); // 0x41D400
int scene51_handler(Command *cmd); // 0x41D150
int scene51_updateCursor(int *cursor, int objectId, CObject *arg3); // 0x41D0F0
void scene51_flickerLights(); // 0x41D120
void fishingPole_combineInventory(); // 0x41D960, also called by scene 52
extern int g_krukSelected; // 0x47F8A0, set by scenes 51 and 52

// SC_52
void scene52_initScene(Scene *sc); // 0x41DEA0
int scene52_handler(Command *cmd); // 0x41DD90
void scene52_flickerLights(); // 0x41DB10

// SC_53
void scene53_initScene(Scene *sc); // 0x41E4B0
int scene53_handler(Command *cmd); // 0x41E2B0
void scene53_flickerLights(); // 0x41E2A0

// SC_61
void scene61_initScene(Scene *sc, const Entrance &entrance); // 0x41EC80, reads the 16 bit field at +8 of the entrance
int scene61_handler(Command *cmd); // 0x41EAB0

// SC_62
void scene62_initScene(Scene *sc); // 0x41F260
int scene62_handler(Command *cmd); // 0x41F150
void scene62_combineForms(); // 0x41F080, also called by scene 61
extern int g_lastForm; // 0x47F99C (word), reset by scene 61

// ---- end S5 ----

// ---- S6 ----
// glasses_combineInventory (420250): the lenses of the inventory (scenes 61, 62, 63, 65)
void glasses_combineInventory();
// g_glassesLastLens (47F9D0, word): the lens on the cursor at the last glasses_combineInventory
extern int g_glassesLastLens;
// scene65_isGlassesClickOnAlesha (420190): the click with the glasses on Alesha (scene 23 calls it)
bool scene65_isGlassesClickOnAlesha();

// SC_63
void scene63_initScene(Scene *sc); // 0x41F7D0
int scene63_handler(Command *cmd); // 0x41F5E0

// SC_64
void scene64_initScene(Scene *sc); // 0x41FB80
int sceneHandler64(Command *cmd); // 0x41FA00

// SC_65
void scene65_initScene(Scene *sc, const Entrance &entrance); // 0x4204F0
int scene65_handler(Command *cmd); // 0x420340
int scene65_updateCursor(int *cursor, int objectId, CObject *arg3); // 0x420320

// SC_67
void scene67_initScene(Scene *sc); // 0x421000
int scene67_handler(Command *cmd); // 0x420DF0
int scene67_updateCursor(int *cursor, int objectId, CObject *arg3); // 0x420DC0

// SC_68
void scene68_initScene(Scene *sc); // 0x4226D0
int scene68_handleMessage(Command *cmd); // 0x422400
int scene68_updateCursor(int *cursor, int objectId, CObject *arg3); // 0x4222A0
void scene68_tick(); // 0x4222D0

// ---- end S6 ----

} // End of namespace Popovich

} // End of namespace NGI

#endif
