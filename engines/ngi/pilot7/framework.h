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

#ifndef NGI_PILOT7_FRAMEWORK_H
#define NGI_PILOT7_FRAMEWORK_H

#include "common/str.h"

// The framework of pilot7.exe (0x401000 to 0x42F000); names are those of the IDB

namespace NGI {

class AniObject;
class BaseModalObject;
class Command;
class GameVar;
class PictureObject;
class Scene;
class StaticPhase;
class Texture;

namespace Pilot7 {

// ---- F2 ----

// Attributes of the nodes of the var tree (GameVar +20 attributes, +16 children), 44CCE0 to 44CED0:
// GameVar_getAttr, AsInt/Float/String, getChildByAttrInt, setAttrAsInt, addAttr; no null test
GameVar *varGetAttr(GameVar *var, const char *name);
int varGetAttrAsInt(GameVar *var, const char *name);
double varGetAttrAsFloat(GameVar *var, const char *name);
const char *varGetAttrAsString(GameVar *var, const char *name);
GameVar *varGetChildByAttrInt(GameVar *var, const char *name, int value);
bool varSetAttrAsInt(GameVar *var, const char *name, int value);
bool varAddAttr(GameVar *var, GameVar *attr);

// profile (0x4762A8): the scores of the 20 scenes; `this` is the first argument
struct ProfileEntry {
	int room;
	int scene;
	int ammo[2];
	int score[2];
	int best[2];
	int flags; // SCRCTL_ bits: 1 DONTRESETPLAYER1, 2 LINKTOPLAYER0, 4 FORCERESETPLAYER1, 8 UNBREAKABLE
};

struct Profile {
	GameVar *scoring;   // +4  node SCORING
	GameVar *roomNode;  // +8  node SCR_ROOM of the current entry
	GameVar *sceneNode; // +12 node SCR_SCENE of the current entry, 0 on room level
	int cur;            // +16 index of the current entry, -1 none
	ProfileEntry entries[20]; // +20
	int playerFlag[2];  // +740 per player temporary flags (cleared on scene entry)
	int finished;       // +748 the game is finished
};

extern Profile *g_profile;

int profile_addScore(Profile *p, int player, int value);
int profile_addBonus(Profile *p, int player);
int profile_useAmmo(Profile *p, int player, int count);
int profile_enterScene(Profile *p, int id);
int profile_init(Profile *p, GameVar *project);
int profile_enterRoom(Profile *p, int roomId);
void profile_setScore(Profile *p, int player, int value);
int profile_getAmmo(Profile *p, int player);
int profile_isLeading(Profile *p, int player);
int profile_getScore(Profile *p, int player);
void profile_drawScoreDigits(Scene *scene, int oldValue, int newValue, int firstCopy);
void profile_showRoomScores(Profile *p, Scene *scene, int player);
void profile_setPlayerFlag(Profile *p, int player, int value);
int profile_getPlayerFlag(Profile *p, int player);
int profile_relink(Profile *p, GameVar *project);
int profile_getRoomOf(Profile *p, int id);
int profile_getCurrentId(Profile *p);
int profile_playerBeat(Profile *p, int a, int b);
void profile_setRoomBest(Profile *p, int player, int value);
int profile_getRoomState(Profile *p, int id);
int profile_setRoomState(Profile *p, int id, int state);
int profile_getRoomTotal(Profile *p, int player);
void profile_setFinished(Profile *p, int flag);
int profile_isFinished(Profile *p);
int profile_abandonScene(Profile *p);
int profile_isSceneDone(Profile *p, int player, int sceneId);

// the info panel (HUD, scene 379), 0x407BF0 to 0x408A70; the global is g_infoPanel
struct InfoPanel {
	int enabled;               // +8
	Texture *panelBg;          // +12 picture 383
	Texture *scoreIcon;        // +16 picture 3325
	Texture *scoreIconActive;  // +20 picture 3324
	Scene *scene;              // +24 scene 379
	int panelHeight;           // +28
	int iconPos[2][2];         // +32/+36 and +48/+52
	int digitPos[2][2];        // +40/+44 and +56/+60
	int digitSpacing;          // +64
	int active[2];             // +76/+80
	Texture *ammoBgr;          // +84
	Texture *ammoCounterBg;    // +88 picture 3377
	Texture *ammoIcon;         // +92
	Texture *ammoIcon2;        // +96
	Texture *timerBg;          // +100 picture 3378
	int ammoIconOfs[2];        // +104/+108
	int twoPlayers;            // +112 bTwoPlayers
	int timer;                 // +116 bTimer
	int progress;              // +120 nIdProgressBar1 set
	int hideScore;             // +124 bHideScore
	int progressIdx[2];        // +128/+132
	Texture *helpIcon;         // +136
	int helpIconX;             // +140
	int helpIconY;             // +144
	int helpAlpha;             // +148
	int helpCount;             // +152
	int helpState;             // +156
	AniObject *digits[6];      // +160 ani 3326 copies 0..5
	StaticPhase *digitTable[10];  // +184 ammo digits '0'..'9' (0x40 table of movement 3371)
	StaticPhase *timerTable[10];  // +224 timer digits '0'..'9' (movement 3374)
	StaticPhase *progressTable[2][24]; // +256 and +336
	int progressCount;         // +424 frames of the progress bar + 1
	char ammoText[20];         // +428
	char timerText[2][20];     // +448 and +468
	PictureObject *helpPicture; // +488 picture 3322
};

extern InfoPanel *g_infoPanel;

InfoPanel *InfoPanel_ctor();
void InfoPanel_init(InfoPanel *p, int unused);
int InfoPanel_draw(InfoPanel *p);
void InfoPanel_refresh(InfoPanel *p);
void InfoPanel_setScoreDigits(InfoPanel *p, int value, int left, int active);
int InfoPanel_loadSettings(InfoPanel *p, GameVar *node);
void InfoPanel_drawAmmoCount(InfoPanel *p);
void InfoPanel_drawTimer(InfoPanel *p, int x, int y, const char *text);
void InfoPanel_setTimerText(InfoPanel *p, int player, int value);
void InfoPanel_setProgress(InfoPanel *p, int player, int percent);
int InfoPanel_update(InfoPanel *p);
int InfoPanel_handleMessage(InfoPanel *p, Command *cmd);

// provided by other lanes (E: findSceneEnsureLoaded 0x446900)
Scene *findSceneEnsureLoaded(int sceneId);

// the dialogs of the framework (menus.cpp)
void openOptionsMenu();
void openLevelQuitMenu();
void modal_onClose(BaseModalObject *modal);

// ---- end F2 ----

} // End of namespace Pilot7

} // End of namespace NGI

#endif
