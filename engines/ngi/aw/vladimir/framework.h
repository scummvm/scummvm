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

#ifndef NGI_VLADIMIR_FRAMEWORK_H
#define NGI_VLADIMIR_FRAMEWORK_H

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"

// Code of vladimir.exe; names are those of its IDB

namespace NGI {

namespace Lostpilots {
class CGameObject;
}

namespace Vladimir {

// game_init (41C840): boot is the boot parameter (0 = the menu, 1 to 10 = the level)
bool load(int boot);

// the repository wrappers (CDxTexture, CMovement, CStatics, Repository_*): repository.h

using Lostpilots::CAnimatedObject;
using Lostpilots::CAwDialog;
using Lostpilots::CGameObject;
using Lostpilots::CProject;
using Lostpilots::CScene;
using Lostpilots::CSerializable;
using Lostpilots::CVisibleObject;
using Lostpilots::getProject;

class CVladimirScene;

// CVladimirProject (vtable 50E738, size 0x580): the project of vladimir.axml
class CVladimirProject : public CProject {
public:
	CAnimatedObject *_loadingBar;           // m_LoadingBar, a CCounter (+680)
	int _levelStart;                        // +120: set when the scene changes, CVladimirScene_update opens the start dialog
	int _savedSfxVolume;                    // +1392
	int _savedMusicVolume;                  // +1396
	int _volumeSaved;                       // +1400
	Common::Array<CSerializable *> _owned;  // OwnedPtrArray (+1344), deleted with the project
	FontInfo _gameFontInfo;                 // +312: the game font of Project_getGameFontInfo
	byte *_gameFontData;

	CVladimirProject();                     // CVladimirProject_ctor (41D2B0)
	~CVladimirProject() override;           // CVladimirProject_dtorBody (41D320)

	int handleMessage(Command *msg, int parId) override; // CVladimirProject_vf6 (41D570)
	int serialize(GameVar *node, int save, int flag) override; // Project_serialize (461930)
	int changeScene(int sceneId) override;  // Project_changeScene (463230)
	void drawModalChain(int idPicture, int x, int y, int mode, float progress = 0.0f) override; // Project_drawModalChain (463000)
	void beforeSceneChange(int sceneId, int targetId) override; // CVladimirProject_vf8 (41D3C0)

	void loadCommonObjects(CScene *scene, int sceneId);  // CVladimirProject_vf10 (41D440)
	FontInfo *getGameFontInfo();            // Project_getGameFontInfo (4636B0)
};

// CVladimirScene (vtable 512FC8, size 3000, create 49F840): a level
class CVladimirScene : public CScene {
public:
	Common::Array<CSerializable *> _data;   // m_aData (+948): the attack descriptions
	int _topLeftX;                          // m_ptTopLeftVisible (+964)
	int _topLeftY;                          // the ground of getLayer (+968)
	int _idHero;                            // m_nIdHero (+972)
	int _enemiesLeft;                       // +976
	int _armed;                             // +980
	CAwDialog *_startDialog;                // m_StartDialog (+984), a CDelayDialog
	CAwDialog *_looseDialog;                // m_LooseDialog (+1992)

	CVladimirScene();                       // CVladimirScene_ctor (49F8D0)
	~CVladimirScene() override;

	const Lostpilots::ClassInfo *getRuntimeClass() const override;
	int serialize(GameVar *node, int save, int flag) override; // CVladimirScene_serialize (49FA60)
	int handleMessage(Command *msg, int parId) override; // CVladimirScene_vf7 (4A0210)
	int update(int ms) override;            // CVladimirScene_update (4A05F0)
	int postLoad() override;                // CVladimirScene_vf14 (4A00F0)
	void updateFrame(int ms) override;           // nullsub_1 (slot 17): the scene has no camera step
	int draw(void *screen) override;        // CVladimirScene_draw (49FFB0)
	int load() override;                    // CVladimirScene_load (4A0620)
	int unload() override;                  // CVladimirScene_unload (4A06B0)
	void setScroll(int x, int y) override;  // CVladimirScene_setScroll (49FF60)

	void postLevelCleared();                // CVladimirScene_postLevelCleared (4A0360)
	CSerializable *findDataById(int id);    // CVladimirScene_findDataById (4A0460)
	int getLayer(CVisibleObject *obj);      // CVladimirScene_getLayer (4A04B0)
	void respawnHero();                     // CVladimirScene_respawnHero (4A0510)
	void openModal(CAwDialog *dialog);      // CVladimirScene_openModal (4A0560)
	void openStartDialog();                 // CVladimirScene_openStartDialog (4A05C0)
	void openLooseDialog();                 // CVladimirScene_openLooseDialog (4A05E0)
};

// project_enterScene (462A70): the scene id, flag 1 stacks it on the modal list
void project_enterScene(int id, int flag);
// CVladimirScene_getLayer (4A04B0)
int CVladimirScene_getLayer(CScene *scene, CGameObject *obj);

// The class table (registry.cpp): the classes that are not ported are stand-ins
void registerClasses();

// What the scene calls in the attack descriptions and the HUD
// CAttackDescription slots 9 and 10
void CAttackDescription_vf9(CSerializable *description);
void CAttackDescription_vf10(CSerializable *description);
// CCounter_setProgress (478900): the fill of the loading bar, 0 to 1
void CCounter_setProgress(CAnimatedObject *counter, float progress);

// the dialog, hint, controller and command classes, the menu helpers: ui.h

// The hit of a character: Command 17 / 103 to the target through handleMessage; source is the
// id of the shooter, kind 1 = bullet, 5 = press; returns the target's result (480310)
int postHit(Lostpilots::CGameObject *target, int hp, int kind, int sourceId, int x, int y, int speedX, int speedY);

// What the hero and the Pechenegs call in the attack descriptions and the bonuses
using Lostpilots::CAwInvItem;
using Lostpilots::WinPoint;

// CAttackDescription slot 6 (24): the attack at a phase of the movement, true when made
int CAttackDescription_attack(CSerializable *description, int role, const WinPoint *pos, int phase);
// CAttackDescription slot 7 (28): the movement id of a role
int CAttackDescription_getMoveId(CSerializable *description, int role);
// CAttackDescription slot 8 (32): the debug picture of the attack
void CAttackDescription_debugDraw(CSerializable *description, void *screen, WinPoint *offset);

// CAwInvBonus: isExpired (47B8D0), decDelay (47B8A0), addDelay (47B910), copyCtor (47B560)
bool CAwInvBonus_isExpired(CAwInvItem *bonus);
void CAwInvBonus_decDelay(CAwInvItem *bonus, int ms);
void CAwInvBonus_addDelay(CAwInvItem *held, const CAwInvItem *bonus);
CAwInvItem *CAwInvBonus_copy(const CAwInvItem *bonus);
// CAwInvBonus_getCharges (47B640), slot 6 draw (24) and slot 8 unload (32)
int CAwInvBonus_getCharges(CAwInvItem *bonus);
void CAwInvBonus_draw(CAwInvItem *bonus, void *screen, int x, int y);
void CAwInvBonus_unload(CAwInvItem *bonus);

// the Pecheneg classes: pecheneg.h
// rand_unit (40CB80) and rand_coin (40CBA0), the game's own random helpers (pecheneg.cpp)
double randUnit();
bool randCoin();

// What the Pechenegs call in the hero and the attack descriptions (glue.cpp)
// CHKVHelperData: the copy (402B70) and the jump offsets (+24/+28 left, +32/+36 right)
Lostpilots::CSerializable *CHKVHelperData_clone(const Lostpilots::CSerializable *data);
void CHKVHelperData_getJumpOffsets(const Lostpilots::CSerializable *data, int right, int *x, int *y);

// the generators, bonuses and the HUD: generators.h, hud.h, items.h
// What the HUD and the bonuses call in the hero (glue.cpp)
// CHeroKnyazVladimir_drawHud (404FF0): the health bar, the lives and the held bonuses
void CHeroKnyazVladimir_drawHud(Lostpilots::CHeroBase *hero, void *screen);
// CHeroKnyazVladimir_getBonusValue (4058B0): the charges of the held bonus with the id, 0 when none
int CHeroKnyazVladimir_getBonusValue(Lostpilots::CHeroBase *hero, int idBonus);
// m_nCurNumLives (+652) and m_nMaxNumLives (+656) of CHeroKnyazVladimir
int CHeroKnyazVladimir_getLives(Lostpilots::CHeroBase *hero);
int CHeroKnyazVladimir_getMaxLives(Lostpilots::CHeroBase *hero);

// a POINT member in both directions: saved as a node, read when the node is there (armageddon.cpp)
void Serializable_point(GameVar *node, int save, const char *member, Lostpilots::WinPoint &point);

} // End of namespace Vladimir

} // End of namespace NGI

#endif
