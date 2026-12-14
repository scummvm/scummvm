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

#ifndef NGI_LOSTPILOTS_CLASSES_H
#define NGI_LOSTPILOTS_CLASSES_H

#include "common/scummsys.h"

// The classes of lostpilots.exe from its RTTI records and vtables, one block per class.
// Declared are the virtual slots that a class introduces or overrides (IDB name of the target).
// The argument count of a slot is the stack size of its targets, the types are mapped from the
// prototypes (int, double, void *).

namespace NGI {

namespace Lostpilots {

// ---- CSerializable ----
// base -, size 0x4, vtable 0x4f6f80, create 0x450930
class CSerializable {
public:
	virtual ~CSerializable() {}
	virtual int serialize(int a1, int a2, int a3); // Serializable_serialize (450ED0)
};
// ---- end CSerializable ----

// ---- CInputController ----
// base CSerializable, size 0x18, vtable 0x4f7580, create 0x45c6b0
class CInputController : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // CInputController_vf5 (45C970)
};
// ---- end CInputController ----

// ---- CStaticGameObject ----
// base CSerializable, size 0x14, vtable 0x4f6f98, create 0x450ad0
class CStaticGameObject : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // StaticGameObject_serialize (451060)
};
// ---- end CStaticGameObject ----

// ---- CGameObject ----
// base CStaticGameObject, size 0x110, vtable 0x4f7010, create 0x450be0
class CGameObject : public CStaticGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // GameObject_serialize (451FD0)
	virtual int handleMessage(int cmd, int parId); // common_returnFalse (451FC0)
	virtual int onTick(int dt); // nullsub_5 (4516C0)
	virtual int update(int ms); // nullsub_5 (4516C0)
	virtual int debugDraw(void *screen, int offset); // nullsub_12 (489DD0)
	virtual int setPosition(int x, int y); // CGameObject_setPosition (401000)
	virtual void *getPosition(void *out); // CGameObject_getPosition (401020)
	virtual int hitTest(int x, int y); // GameObject_hitTest (4520D0)
	virtual int postLoad(); // common_returnTrue (4520C0)
	virtual int clone(); // CGameObject_clone (401090)
	virtual int restartSound(); // nullsub_1 (401A30)
};
// ---- end CGameObject ----

// ---- CAwModalObject ----
// base CGameObject, size 0x110, vtable 0x4f6d50, create 0x448460
class CAwModalObject : public CGameObject {
public:
	virtual int stepPhysics(int ms); // nullsub_24 (48A710)
	virtual void updateFrame(int ms); // nullsub_24 (48A710)
	virtual void *getScrollPos(void *out); // AwDialog_vfn18_initPoint (4484C0)
	virtual int draw(void *screen); // nullsub_24 (48A710)
};
// ---- end CAwModalObject ----

// ---- CMoviePlayer ----
// base CAwModalObject, size 0x160, vtable 0x4f9740, create 0x487d40
class CMoviePlayer : public CAwModalObject {
public:
	virtual int handleMessage(int cmd, int parId); // MoviePlayer_onMessage (488150)
	virtual int update(int ms); // MoviePlayer_update (4880A0)
	virtual int draw(void *screen); // MoviePlayer_draw (4883C0)
	virtual int load(); // MoviePlayer_vfn20 (488620)
};
// ---- end CMoviePlayer ----

// ---- CScene ----
// base CAwModalObject, size 0x3B0, vtable 0x4f6da4, create 0x4485d0
class CScene : public CAwModalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // Scene_serialize (448FC0)
	virtual int handleMessage(int cmd, int parId); // Scene_handleMessage (448EF0)
	virtual int onTick(int dt); // AwModalObject_updateChildren (448EB0)
	virtual int update(int ms); // Scene_update (448E00)
	virtual int debugDraw(void *screen, int offset); // Scene_drawDebug (44A240)
	virtual int postLoad(); // Scene_leave (44E3F0)
	virtual int restartSound(); // AwModalObject_leaveChildren (44F980)
	virtual int stepPhysics(int ms); // Scene_sortAndCollide (44CBB0)
	virtual void updateFrame(int ms); // Scene_update2 (44C150)
	virtual void *getScrollPos(void *out); // Scene_getScrollPos (4489C0)
	virtual int draw(void *screen); // CScene_draw (44A1B0)
	virtual int load(); // Scene_enter (44E350)
	virtual int unload(); // Scene_vfn21 (44E3C0)
};
// ---- end CScene ----

// ---- CAwDialog ----
// base CScene, size 0x3E0, vtable 0x4f6738, create 0x4447a0
class CAwDialog : public CScene {
public:
	virtual int serialize(int a1, int a2, int a3); // AwDialog_serialize (444FD0)
	virtual int handleMessage(int cmd, int parId); // AwDialog_handleMessage (444AA0)
	virtual int update(int ms); // AwDialog_updateHover (444940)
	virtual int debugDraw(void *screen, int offset); // nullsub_12 (489DD0)
	virtual int stepPhysics(int ms); // nullsub_24 (48A710)
	virtual void updateFrame(int ms); // AwDialog_tickItems (444A60)
	virtual void *getScrollPos(void *out); // AwDialog_vfn18_initPoint (4484C0)
	virtual int draw(void *screen); // AwDialog_draw (444900)
	virtual int open(int deleteOnClose, int parent); // AwDialog_open (444D40)
	virtual int onResult(); // common_returnTrue (4520C0)
	virtual int linkItems(); // AwDialog_linkItems (444E10)
};
// ---- end CAwDialog ----

// ---- CDlgLoadMenu ----
// base CAwDialog, size 0x3E0, vtable 0x4f4500, create 0x4010f0
class CDlgLoadMenu : public CAwDialog {
public:
	virtual int draw(void *screen); // CDlgLoadMenu_vf19 (401410)
	virtual int linkItems(); // CDlgLoadMenu_refreshSlots (4011E0)
};
// ---- end CDlgLoadMenu ----

// ---- CDefineKeysDialog ----
// base CAwDialog, size 0x400, vtable 0x4f4564, create 0x401420
class CDefineKeysDialog : public CAwDialog {
public:
	virtual int handleMessage(int cmd, int parId); // CDefineKeysDialog_vf6 (4017C0)
	virtual int update(int ms); // CDefineKeysDialog_vf8 (4015F0)
	virtual int open(int deleteOnClose, int parent); // CDefineKeysDialog_vf22 (4015B0)
	virtual int onResult(); // CDefineKeysDialog_vf23 (401B00)
};
// ---- end CDefineKeysDialog ----

// ---- CAwMultiLineMessage ----
// base CAwDialog, size 0x408, vtable 0x4f6ae0, create 0x446e40
class CAwMultiLineMessage : public CAwDialog {
public:
	virtual int draw(void *screen); // AwMultiLineMessage_draw (4470A0)
	virtual int open(int deleteOnClose, int parent); // AwMultiLineMessage_open (447000)
};
// ---- end CAwMultiLineMessage ----

// ---- CNewKeyDialog ----
// base CAwMultiLineMessage, size 0x408, vtable 0x4f4628, create 0x401c70
class CNewKeyDialog : public CAwMultiLineMessage {
public:
	virtual int handleMessage(int cmd, int parId); // CNewKeyDialog_vf6 (401EC0)
	virtual int update(int ms); // CNewKeyDialog_vf8 (401F40)
	virtual int draw(void *screen); // CNewKeyDialog_vf19 (401EB0)
	virtual int open(int deleteOnClose, int parent); // CNewKeyDialog_vf22 (401DF0)
	virtual int onResult(); // CNewKeyDialog_vf23 (401F20)
};
// ---- end CNewKeyDialog ----

// ---- CVisibleObject ----
// base CGameObject, size 0x118, vtable 0x4f7050, create 0x450c60
class CVisibleObject : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // VisibleObject_serialize (452300)
	virtual int debugDraw(void *screen, int offset); // VisibleObject_drawDebugRect (4521C0)
	virtual int load(); // common_returnTrue (4520C0)
	virtual int unload(); // nullsub_2 (403E10)
	virtual int draw(void *screen, void *offset); // nullsub_12 (489DD0)
};
// ---- end CVisibleObject ----

// ---- CAwPicture ----
// base CVisibleObject, size 0x150, vtable 0x4f75ac, create 0x45d570
class CAwPicture : public CVisibleObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CAwPicture_vf5 (45D9E0)
	virtual int debugDraw(void *screen, int offset); // CAwPicture_vf9 (45E260)
	virtual int load(); // CAwPicture_vf16 (45D840)
	virtual int unload(); // CAwPicture_vf17 (45E510)
	virtual int draw(void *screen, void *offset); // CAwPicture_vf18 (45D8C0)
};
// ---- end CAwPicture ----

// ---- CAwDlgItem ----
// base CAwPicture, size 0x158, vtable 0x4f682c, create 0x445a90
class CAwDlgItem : public CAwPicture {
public:
	virtual int serialize(int a1, int a2, int a3); // AwDlgItem_serialize (445B70)
	virtual int onLButtonDown(); // nullsub_1 (401A30)
	virtual int onLButtonUp(); // nullsub_1 (401A30)
	virtual void onRButtonDown(); // nullsub_1 (401A30)
	virtual void tick(int ms); // nullsub_24 (48A710)
	virtual int isSelectable(); // CLoc1Guard_vf31 (405670)
};
// ---- end CAwDlgItem ----

// ---- CAwDlgButton ----
// base CAwDlgItem, size 0x1A8, vtable 0x4f688c, create 0x445be0
class CAwDlgButton : public CAwDlgItem {
public:
	virtual int serialize(int a1, int a2, int a3); // AwDlgButton_serialize (445E50)
	virtual int hitTest(int x, int y); // AwDlgButton_hitTest2 (445F30)
	virtual int postLoad(); // AwDlgButton_updateRect (445F90)
	virtual int draw(void *screen, void *offset); // AwDlgButton_hitTest (445D60)
	virtual int onLButtonDown(); // AwDlgButton_onClick (445DD0)
};
// ---- end CAwDlgButton ----

// ---- CKeyButton ----
// base CAwDlgButton, size 0x1A8, vtable 0x4f45c8, create 0x401f70
class CKeyButton : public CAwDlgButton {
public:
	virtual int draw(void *screen, void *offset); // CKeyButton_vf43 (402000)
};
// ---- end CKeyButton ----

// ---- CAnimatedObject ----
// base CVisibleObject, size 0x148, vtable 0x4f77e8, create 0x461430
class CAnimatedObject : public CVisibleObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CAnimatedObject_vf5 (461970)
	virtual int update(int ms); // CAnimatedObject_vf8 (461880)
	virtual int debugDraw(void *screen, int offset); // CAwDynamicDxPicture_vf9 (45EA20)
	virtual int postLoad(); // CAnimatedObject_vf13 (461BB0)
	virtual int load(); // CAnimatedObject_vf16 (461AF0)
	virtual int draw(void *screen, void *offset); // CAnimatedObject_vf18 (461670)
	virtual int playMovement(int movementId, int cycled); // CAnimatedObject_vf19 (461CC0)
	virtual int createAni(int a1); // CAnimatedObject_vf20 (461B60)
};
// ---- end CAnimatedObject ----

// ---- CPhysicalObject ----
// base CAnimatedObject, size 0x1D8, vtable 0x4f70e4, create 0x4533a0
class CPhysicalObject : public CAnimatedObject {
public:
	virtual int serialize(int a1, int a2, int a3); // PhysicalObject_serialize (453640)
	virtual int update(int ms); // PhysicalObject_updateFromBody (4539A0)
	virtual int debugDraw(void *screen, int offset); // PhysicalObject_draw2 (454340)
	virtual int setPosition(int x, int y); // PhysicalObject_setPos (453E20)
	virtual void *getPosition(void *out); // PhysicalObject_getPosInt (453EC0)
	virtual int postLoad(); // PhysicalObject_applyState (4541F0)
	virtual int draw(void *screen, void *offset); // PhysicalObject_draw (453950)
	virtual int activate(int invId); // MotionController_defReturn0_b (4545F0)
	virtual int attachBody(int a1); // PhysicalObject_attachBody (453F30)
	virtual int afterMove(int ms); // PhysicalObject_updateBounds (453A20)
	virtual int onContact(int info); // nullsub_5 (4516C0)
	virtual void setPositionExact(int a1, int a2, double a3, double a4, int a5, int a6); // PhysicalObject_setPosVel (453D00)
	virtual int takeDamage(int damage, int type); // common_returnFalse (451FC0)
	virtual void moveBodyTo(int x, int y); // PhysicalObject_setPos3 (454630)
	virtual void *getGridRect(void *out); // PhysicalObject_getRect (453EF0)
};
// ---- end CPhysicalObject ----

// ---- CLine ----
// base CPhysicalObject, size 0x1E0, vtable 0x4f7228, create 0x454c80
class CLine : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // Line_serialize (454D80)
	virtual int update(int ms); // Line_vfn8 (455100)
	virtual int clone(); // CLine_clone (402430)
	virtual int draw(void *screen, void *offset); // CBullet_vf18 (4704E0)
	virtual int attachBody(int a1); // Line_attachBody (454E00)
	virtual int afterMove(int ms); // Line_updateBounds (455110)
	virtual void moveBodyTo(int x, int y); // Line_setPos3 (455270)
};
// ---- end CLine ----

// ---- CSlugaLine ----
// base CLine, size 0x200, vtable 0x4f468c, create 0x402310
class CSlugaLine : public CLine {
public:
	virtual int serialize(int a1, int a2, int a3); // CSlugaLine_vf5 (402550)
	virtual int postLoad(); // CSlugaLine_vf13 (402570)
	virtual int afterMove(int ms); // CSlugaLine_vf23 (402590)
	virtual int onContact(int info); // CSlugaLine_vf24 (4027A0)
};
// ---- end CSlugaLine ----

// ---- CBullet ----
// base CPhysicalObject, size 0x200, vtable 0x4f7e9c, create 0x46fff0
class CBullet : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CBullet_vf5 (470300)
	virtual int update(int ms); // CBullet_vf8 (470560)
	virtual int debugDraw(void *screen, int offset); // CBullet_vf9 (470500)
	virtual int draw(void *screen, void *offset); // CBullet_vf18 (4704E0)
	virtual int attachBody(int a1); // CBullet_vf22 (470520)
	virtual int afterMove(int ms); // CBullet_vf23 (4705D0)
	virtual int onContact(int info); // CBullet_vf24 (4706D0)
	virtual int assign(void *src); // CBullet_vf29 (470190)
	virtual int isOutOfRange(); // CBullet_vf30 (470700)
};
// ---- end CBullet ----

// ---- CShefBullet ----
// base CBullet, size 0x200, vtable 0x4f4700, create 0x4027e0
class CShefBullet : public CBullet {
public:
	virtual int isOutOfRange(); // CShefBullet_vf30 (4028E0)
};
// ---- end CShefBullet ----

// ---- CCharacter ----
// base CPhysicalObject, size 0x270, vtable 0x4f7958, create 0x4635a0
class CCharacter : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CCharacter_vf5 (463AB0)
	virtual int update(int ms); // CCharacter_vf8 (464520)
	virtual int debugDraw(void *screen, int offset); // CCharacter_vf9 (464560)
	virtual int postLoad(); // CCharacter_vf13 (464FD0)
	virtual int draw(void *screen, void *offset); // CBullet_vf18 (4704E0)
	virtual int attachBody(int a1); // CCharacter_vf22 (464830)
	virtual int getMoveId(int role, int reverse); // CCharacter_vf29 (4647A0)
	virtual int startTalkMovement(); // nullsub_2 (403E10)
};
// ---- end CCharacter ----

// ---- CHero ----
// base CCharacter, size 0x400, vtable 0x4f79d4, create 0x4658d0
class CHero : public CCharacter {
public:
	virtual int serialize(int a1, int a2, int a3); // CHero_vf5 (465E50)
	virtual int handleMessage(int cmd, int parId); // CHero_vf6 (4664A0)
	virtual int update(int ms); // CHero_vf8 (4665C0)
	virtual int debugDraw(void *screen, int offset); // CHero_vf9 (4681B0)
	virtual int postLoad(); // CHero_vf13 (469350)
	virtual int load(); // CHero_vf16 (468A20)
	virtual int unload(); // CHero_vf17 (468AA0)
	virtual int draw(void *screen, void *offset); // CHero_vf18 (4682E0)
	virtual int afterMove(int ms); // CHero_vf23 (467CE0)
	virtual int onContact(int info); // CHero_vf24 (4693E0)
	virtual int takeDamage(int damage, int type); // CHero_vf26 (467B10)
	virtual int startTalkMovement(); // CHero_vf30 (469430)
	virtual int useItem(int a1); // MotionController_defReturn0_b (4545F0)
	virtual int resetState(); // CHero_vf32 (469120)
	virtual int goIdle(); // CHero_vf33 (4685F0)
	virtual void onAction1(); // nullsub_2 (403E10)
	virtual void onAction2(); // nullsub_2 (403E10)
	virtual int onAction1Up(); // nullsub_2 (403E10)
	virtual int onControlLost(); // CHero_vf37 (4693D0)
	virtual int copyState(void *a1); // CHero_vf38 (465BA0)
	virtual int pushWall(); // CHero_vf39 (468990)
	virtual int beginWalk(int direction); // CHero_vf40 (468B10)
	virtual int stopWalk(int direction); // CHero_vf41 (468CA0)
	virtual int startClimb(int direction); // CHero_vf42 (468D60)
	virtual int standIdle(); // CHero_vf43 (4694A0)
	virtual int land(); // CHero_vf44 (468830)
	virtual int startAirMove(int direction); // CHero_vf45 (468900)
};
// ---- end CHero ----

// ---- CHeroShef ----
// base CHero, size 0x808, vtable 0x4f4788, create 0x4029b0
class CHeroShef : public CHero {
public:
	virtual int serialize(int a1, int a2, int a3); // CHeroShef_vf5 (402B80)
	virtual int handleMessage(int cmd, int parId); // CHeroShef_vf6 (403260)
	virtual int onTick(int dt); // CHeroShef_vf7 (4032A0)
	virtual int useItem(int a1); // CHeroShef_vf31 (4032D0)
	virtual int resetState(); // CHeroShef_vf32 (403360)
	virtual void onAction1(); // CHeroShef_vf34 (402D90)
	virtual void onAction2(); // CHeroShef_vf35 (402E40)
	virtual int onControlLost(); // CHeroShef_vf37 (403340)
};
// ---- end CHeroShef ----

// ---- CHeroSluga ----
// base CHero, size 0x6F8, vtable 0x4f4840, create 0x403380
class CHeroSluga : public CHero {
public:
	virtual int serialize(int a1, int a2, int a3); // CHeroSluga_vf5 (403A80)
	virtual int handleMessage(int cmd, int parId); // CHeroSluga_vf6 (403B80)
	virtual int update(int ms); // CHeroSluga_vf8 (4037D0)
	virtual int postLoad(); // CHeroSluga_vf13 (403B50)
	virtual int afterMove(int ms); // CHeroSluga_vf23 (403830)
	virtual int getMoveId(int role, int reverse); // CHeroSluga_vf29 (403CF0)
	virtual int useItem(int a1); // CHeroShef_vf31 (4032D0)
	virtual void onAction1(); // CHeroSluga_vf34 (403D90)
	virtual int startClimb(int direction); // CHeroSluga_vf42 (4042C0)
	virtual int standIdle(); // CHeroSluga_vf43 (4042F0)
	virtual int land(); // CHeroSluga_vf44 (403FA0)
};
// ---- end CHeroSluga ----

// ---- CHeroKollega ----
// base CHero, size 0x418, vtable 0x4f4908, create 0x404310
class CHeroKollega : public CHero {
public:
	virtual int serialize(int a1, int a2, int a3); // CHeroKollega_vf5 (404410)
	virtual int handleMessage(int cmd, int parId); // CHeroKollega_vf6 (405190)
	virtual int update(int ms); // CHeroKollega_vf8 (4045D0)
	virtual int debugDraw(void *screen, int offset); // CHeroKollega_vf9 (4049C0)
	virtual int afterMove(int ms); // CHeroKollega_vf23 (4048D0)
	virtual int useItem(int a1); // CHeroShef_vf31 (4032D0)
	virtual int goIdle(); // CHeroKollega_vf33 (4054A0)
	virtual void onAction1(); // CHeroKollega_vf34 (404AF0)
	virtual void onAction2(); // CHeroKollega_vf35 (4050A0)
	virtual int onAction1Up(); // CHeroKollega_vf36 (405170)
	virtual int pushWall(); // CHeroKollega_vf39 (405350)
	virtual int beginWalk(int direction); // CHeroKollega_vf40 (4052A0)
	virtual int stopWalk(int direction); // CHeroKollega_vf41 (4052E0)
	virtual int startClimb(int direction); // CHeroKollega_vf42 (405310)
	virtual int land(); // CHeroKollega_vf44 (405280)
	virtual int startAirMove(int direction); // CHeroKollega_vf45 (405380)
	virtual int copyStateFrom(void *a1); // CHeroKollega_vf46 (404560)
};
// ---- end CHeroKollega ----

// ---- CLoc1Guard ----
// base CCharacter, size 0x6A0, vtable 0x4f4a18, create 0x405570
class CLoc1Guard : public CCharacter {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc1Guard_vf5 (405710)
	virtual int handleMessage(int cmd, int parId); // CWalkerEnemy_vf6 (469E00)
	virtual int update(int ms); // CShooterEnemy_vf8 (46AC00)
	virtual int debugDraw(void *screen, int offset); // CShooterEnemy_vf9 (46B000)
	virtual int postLoad(); // CShooterEnemy_vf13 (46B360)
	virtual int load(); // CShooterEnemy_vf16 (46B340)
	virtual int afterMove(int ms); // CShooterEnemy_vf23 (46AE70)
	virtual int takeDamage(int damage, int type); // CShooterEnemy_vf26 (46AB30)
	virtual int loadBullets(); // CLoc1Guard_vf31 (405670)
	virtual int fireBullet(); // CLoc1Guard_vf32 (405880)
	virtual int startAttack(); // CShooterEnemy_vf33 (46B470)
	virtual int startPatrol(); // CShooterEnemy_vf34 (46B4A0)
};
// ---- end CLoc1Guard ----

// ---- CChasingEnemy ----
// base CCharacter, size 0x2E8, vtable 0x4f7c2c, create 0x46b520
class CChasingEnemy : public CCharacter {
public:
	virtual int serialize(int a1, int a2, int a3); // CChasingEnemy_vf5 (46BA60)
	virtual int handleMessage(int cmd, int parId); // CChasingEnemy_vf6 (46CA70)
	virtual int update(int ms); // CChasingEnemy_vf8 (46C0F0)
	virtual int debugDraw(void *screen, int offset); // CChasingEnemy_vf9 (46CAC0)
	virtual int postLoad(); // CChasingEnemy_vf13 (46BF40)
	virtual int clone(); // CChasingEnemy_clone (405A90)
	virtual int afterMove(int ms); // CChasingEnemy_vf23 (46C6A0)
	virtual int takeDamage(int damage, int type); // CChasingEnemy_vf26 (46C970)
	virtual int canAttack(); // CChasingEnemy_vf31 (46CED0)
	virtual int strike(); // CChasingEnemy_vf32 (46CDC0)
	virtual void *switchPathTarget(); // CChasingEnemy_vf33 (46D140)
	virtual int findChaseTarget(); // CChasingEnemy_vf34 (46CF40)
	virtual int onDeathEnd(); // nullsub_2 (403E10)
	virtual void setDefaults(); // CChasingEnemy_vf36 (4079C0)
	virtual int startPathWalk(); // CChasingEnemy_vf37 (46C060)
};
// ---- end CChasingEnemy ----

// ---- CLoc1Rat ----
// base CChasingEnemy, size 0x2F0, vtable 0x4f4aa4, create 0x4059d0
class CLoc1Rat : public CChasingEnemy {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc1Rat_vf5 (405B30)
	virtual int handleMessage(int cmd, int parId); // CLoc1Rat_vf6 (408320)
	virtual int update(int ms); // CLoc1Rat_vf8 (405BA0)
	virtual int debugDraw(void *screen, int offset); // CLoc1Rat_vf9 (406150)
	virtual int postLoad(); // CLoc1Rat_vf13 (406290)
	virtual int afterMove(int ms); // CLoc1Rat_vf23 (405ED0)
	virtual void setDefaults(); // CLoc1Rat_vf36 (405AF0)
	virtual int startPathWalk(); // CLoc1Rat_vf37 (406320)
};
// ---- end CLoc1Rat ----

// ---- CFixedBeam ----
// base CPhysicalObject, size 0x1F0, vtable 0x4f4b3c, create 0x4064b0
class CFixedBeam : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CFixedBeam_vf5 (406620)
	virtual int postLoad(); // CFixedBeam_vf13 (4068B0)
};
// ---- end CFixedBeam ----

// ---- CAwWeight ----
// base CPhysicalObject, size 0x1E0, vtable 0x4f826c, create 0x472fd0
class CAwWeight : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CAwWeight_vf5 (4730B0)
	virtual int update(int ms); // CAwWeight_vf8 (4731C0)
	virtual int attachBody(int a1); // CAwWeight_vf22 (473120)
};
// ---- end CAwWeight ----

// ---- CLoc1Weight ----
// base CAwWeight, size 0x1E0, vtable 0x4f4bc4, create 0x406940
class CLoc1Weight : public CAwWeight {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc1Weight_vf5 (406A30)
	virtual int handleMessage(int cmd, int parId); // CAwBridge_vf6 (474A30)
	virtual int activate(int invId); // CLoc1Weight_vf21 (406A50)
};
// ---- end CLoc1Weight ----

// ---- CLoc1Intro ----
// base CAnimatedObject, size 0x180, vtable 0x4f4c38, create 0x406ae0
class CLoc1Intro : public CAnimatedObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc1Intro_vf5 (406C70)
	virtual int handleMessage(int cmd, int parId); // CLoc1Intro_vf6 (406E40)
	virtual int update(int ms); // CLoc1Intro_vf8 (406E80)
	virtual int postLoad(); // CLoc1Intro_vf13 (406DF0)
	virtual int draw(void *screen, void *offset); // CLoc1Intro_vf18 (407010)
};
// ---- end CLoc1Intro ----

// ---- CLoc2GravityBullet ----
// base CBullet, size 0x200, vtable 0x4f4c8c, create 0x407110
class CLoc2GravityBullet : public CBullet {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc2GravityBullet_vf5 (407210)
	virtual int attachBody(int a1); // CLoc2GravityBullet_vf22 (407230)
	virtual int afterMove(int ms); // CLoc2GravityBullet_vf23 (407320)
};
// ---- end CLoc2GravityBullet ----

// ---- CShooterEnemy ----
// base CCharacter, size 0x2A0, vtable 0x4f7ba0, create 0x46a710
class CShooterEnemy : public CCharacter {
public:
	virtual int serialize(int a1, int a2, int a3); // CShooterEnemy_vf5 (46A8D0)
	virtual int handleMessage(int cmd, int parId); // CWalkerEnemy_vf6 (469E00)
	virtual int update(int ms); // CShooterEnemy_vf8 (46AC00)
	virtual int debugDraw(void *screen, int offset); // CShooterEnemy_vf9 (46B000)
	virtual int postLoad(); // CShooterEnemy_vf13 (46B360)
	virtual int load(); // CShooterEnemy_vf16 (46B340)
	virtual int afterMove(int ms); // CShooterEnemy_vf23 (46AE70)
	virtual int takeDamage(int damage, int type); // CShooterEnemy_vf26 (46AB30)
	virtual int loadBullets(); // CLoc1Guard_vf31 (405670)
	virtual int fireBullet(); // nullsub_2 (403E10)
	virtual int startAttack(); // CShooterEnemy_vf33 (46B470)
	virtual int startPatrol(); // CShooterEnemy_vf34 (46B4A0)
};
// ---- end CShooterEnemy ----

// ---- CLoc2Nean ----
// base CShooterEnemy, size 0x6A0, vtable 0x4f4d18, create 0x407390
class CLoc2Nean : public CShooterEnemy {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc2Nean_vf5 (407650)
	virtual int clone(); // CLoc2Nean_clone (4074A0)
	virtual int loadBullets(); // CLoc2Nean_vf31 (407500)
	virtual int fireBullet(); // CLoc2Nean_vf32 (4077C0)
};
// ---- end CLoc2Nean ----

// ---- CLoc2Knight ----
// base CChasingEnemy, size 0x2E8, vtable 0x4f4da4, create 0x407910
class CLoc2Knight : public CChasingEnemy {
public:
	virtual int clone(); // CLoc2Knight_clone (4079D0)
	virtual int canAttack(); // CLoc2Knight_vf31 (407A90)
};
// ---- end CLoc2Knight ----

// ---- CLoc2Mummy ----
// base CChasingEnemy, size 0x300, vtable 0x4f4e3c, create 0x407af0
class CLoc2Mummy : public CChasingEnemy {
public:
	virtual int handleMessage(int cmd, int parId); // CLoc1Rat_vf6 (408320)
	virtual int update(int ms); // CLoc2Mummy_vf8 (407EB0)
	virtual int debugDraw(void *screen, int offset); // CLoc2Mummy_vf9 (4081D0)
	virtual int postLoad(); // CLoc2Mummy_vf13 (408350)
	virtual int clone(); // CLoc2Mummy_clone (407BD0)
	virtual int afterMove(int ms); // CLoc2Mummy_vf23 (4081A0)
	virtual void setDefaults(); // CLoc2Mummy_vf36 (407C30)
	virtual int startPathWalk(); // CLoc2Mummy_vf37 (4083B0)
};
// ---- end CLoc2Mummy ----

// ---- CLoc2Brick ----
// base CPhysicalObject, size 0x1E8, vtable 0x4f4ee8, create 0x4084c0
class CLoc2Brick : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc2Brick_vf5 (4085D0)
	virtual int update(int ms); // CLoc2Brick_vf8 (408740)
	virtual int attachBody(int a1); // CLoc2Brick_vf22 (408670)
	virtual int afterMove(int ms); // CLoc2Brick_vf23 (4086B0)
	virtual int onContact(int info); // CLoc2Brick_vf24 (4088C0)
};
// ---- end CLoc2Brick ----

// ---- CFloatingPlatform ----
// base CPhysicalObject, size 0x228, vtable 0x4f7d34, create 0x46e030
class CFloatingPlatform : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CFloatingPlatform_vf5 (46E2A0)
	virtual int handleMessage(int cmd, int parId); // CFloatingPlatform_vf6 (46F110)
	virtual int update(int ms); // CFloatingPlatform_vf8 (46EA80)
	virtual int debugDraw(void *screen, int offset); // CFloatingPlatform_vf9 (46F0A0)
	virtual int postLoad(); // CFloatingPlatform_vf13 (46EB70)
	virtual int attachBody(int a1); // CFloatingPlatform_vf22 (46EB40)
	virtual int afterMove(int ms); // CFloatingPlatform_vf23 (46E6E0)
	virtual int nextItem(); // CFloatingPlatform_vf29 (46EF50)
	virtual int createLine(); // CFloatingPlatform_vf30 (46ED90)
	virtual int removeLine(); // CFloatingPlatform_vf31 (46EF30)
};
// ---- end CFloatingPlatform ----

// ---- CLoc2Floating ----
// base CFloatingPlatform, size 0x238, vtable 0x4f4f78, create 0x408920
class CLoc2Floating : public CFloatingPlatform {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc2Floating_vf5 (408A10)
	virtual int postLoad(); // CLoc2Floating_vf13 (408AE0)
	virtual int nextItem(); // CLoc2Floating_vf29 (408AB0)
};
// ---- end CLoc2Floating ----

// ---- CLoc2Water ----
// base CAnimatedObject, size 0x150, vtable 0x4f4ff8, create 0x408b10
class CLoc2Water : public CAnimatedObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc2Water_vf5 (408BF0)
	virtual int handleMessage(int cmd, int parId); // CLoc2Water_vf6 (408CC0)
	virtual int update(int ms); // CLoc2Water_vf8 (408D70)
	virtual int postLoad(); // CLoc2Water_vf13 (408C90)
	virtual int draw(void *screen, void *offset); // CLoc2Water_vf18 (408D30)
};
// ---- end CLoc2Water ----

// ---- CLoc3Sniper ----
// base CShooterEnemy, size 0x6A8, vtable 0x4f504c, create 0x408e20
class CLoc3Sniper : public CShooterEnemy {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc3Sniper_vf5 (4090C0)
	virtual int update(int ms); // CLoc3Sniper_vf8 (409240)
	virtual int debugDraw(void *screen, int offset); // CLoc3Sniper_vf9 (409A00)
	virtual int clone(); // CLoc3Sniper_clone (408F30)
	virtual int afterMove(int ms); // CLoc3Sniper_vf23 (409450)
	virtual int takeDamage(int damage, int type); // CLoc3Sniper_vf26 (409870)
	virtual int fireBullet(); // CLoc3Sniper_vf32 (409460)
	virtual int startAttack(); // CLoc3Sniper_vf33 (4095B0)
	virtual int startPatrol(); // CLoc3Sniper_vf34 (409620)
};
// ---- end CLoc3Sniper ----

// ---- CLoc3Bomb ----
// base CPhysicalObject, size 0x200, vtable 0x4f50e0, create 0x409a70
class CLoc3Bomb : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc3Bomb_vf5 (409ED0)
	virtual int update(int ms); // CLoc3Bomb_vf8 (40A3B0)
	virtual int debugDraw(void *screen, int offset); // CLoc3Bomb_vf9 (40A780)
	virtual int afterMove(int ms); // CLoc3Bomb_vf23 (40A3E0)
	virtual int onContact(int info); // CLoc3Bomb_vf24 (40A260)
	virtual int assign(void *src); // CLoc3Bomb_vf29 (40A440)
};
// ---- end CLoc3Bomb ----

// ---- CLoc3Bomber ----
// base CPhysicalObject, size 0x420, vtable 0x4f516c, create 0x40a850
class CLoc3Bomber : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc3Bomber_vf5 (40AE10)
	virtual int handleMessage(int cmd, int parId); // CLoc3Bomber_vf6 (40BB40)
	virtual int update(int ms); // CLoc3Bomber_vf8 (40B630)
	virtual int debugDraw(void *screen, int offset); // CLoc3Bomber_vf9 (40BDB0)
	virtual int postLoad(); // CLoc3Bomber_vf13 (40B400)
	virtual int clone(); // CLoc3Bomber_clone (40A9C0)
	virtual int afterMove(int ms); // CLoc3Bomber_vf23 (40BA80)
	virtual int takeDamage(int damage, int type); // CLoc3Bomber_vf26 (40BB70)
	virtual int dropBomb(); // CLoc3Bomber_vf29 (40BC60)
};
// ---- end CLoc3Bomber ----

// ---- CAwDoor ----
// base CPhysicalObject, size 0x200, vtable 0x4f8008, create 0x4713d0
class CAwDoor : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CAwDoor_vf5 (471570)
	virtual int handleMessage(int cmd, int parId); // CAwDoor_vf6 (471770)
	virtual int postLoad(); // CAwDoor_vf13 (4718A0)
	virtual int clone(); // CAwDoor_clone (40BF30)
};
// ---- end CAwDoor ----

// ---- CLoc3Door ----
// base CAwDoor, size 0x290, vtable 0x4f51e4, create 0x40be30
class CLoc3Door : public CAwDoor {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc3Door_vf5 (40C020)
	virtual int handleMessage(int cmd, int parId); // CLoc3Door_vf6 (40C140)
};
// ---- end CLoc3Door ----

// ---- CAwButton ----
// base CPhysicalObject, size 0x248, vtable 0x4f7db4, create 0x46f1a0
class CAwButton : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CAwButton_vf5 (46F620)
	virtual int handleMessage(int cmd, int parId); // CAwButton_vf6 (46FA90)
	virtual int update(int ms); // CAwButton_vf8 (46F460)
	virtual int postLoad(); // CAwButton_vf13 (46FAD0)
	virtual int activate(int invId); // CAwButton_vf21 (46F960)
	virtual int attachBody(int a1); // CAwButton_vf22 (46F440)
	virtual int afterMove(int ms); // CLoc4Doberman_vf23 (40E770)
};
// ---- end CAwButton ----

// ---- CLoc3CycledButton ----
// base CAwButton, size 0x248, vtable 0x4f5258, create 0x40c220
class CLoc3CycledButton : public CAwButton {
public:
	virtual int postLoad(); // CLoc3CycledButton_vf13 (40C300)
	virtual int playMovement(int movementId, int cycled); // CLoc3CycledButton_vf19 (40C2F0)
};
// ---- end CLoc3CycledButton ----

// ---- CLoc3DoubleButton ----
// base CLoc3CycledButton, size 0x248, vtable 0x4f52cc, create 0x40c470
class CLoc3DoubleButton : public CLoc3CycledButton {
public:
	virtual int handleMessage(int cmd, int parId); // CLoc3DoubleButton_vf6 (40C5F0)
	virtual int activate(int invId); // CLoc3DoubleButton_vf21 (40C560)
};
// ---- end CLoc3DoubleButton ----

// ---- CLoc3Robot ----
// base CChasingEnemy, size 0x2E8, vtable 0x4f5340, create 0x40c720
class CLoc3Robot : public CChasingEnemy {
public:
	virtual int update(int ms); // CLoc3Robot_vf8 (40C810)
	virtual int takeDamage(int damage, int type); // CLoc3Robot_vf26 (40CEA0)
};
// ---- end CLoc3Robot ----

// ---- CLoc3SignalLamp ----
// base CPhysicalObject, size 0x1E0, vtable 0x4f53d8, create 0x40cee0
class CLoc3SignalLamp : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc3SignalLamp_vf5 (40CFC0)
	virtual int handleMessage(int cmd, int parId); // CLoc3SignalLamp_vf6 (40D060)
};
// ---- end CLoc3SignalLamp ----

// ---- CLoc4Sniper ----
// base CShooterEnemy, size 0x6A0, vtable 0x4f544c, create 0x40d110
class CLoc4Sniper : public CShooterEnemy {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc1Guard_vf5 (405710)
	virtual int update(int ms); // CLoc4Sniper_vf8 (40D5F0)
	virtual int debugDraw(void *screen, int offset); // CLoc4Sniper_vf9 (40D770)
	virtual int clone(); // CLoc4Sniper_clone (40D470)
	virtual int takeDamage(int damage, int type); // CLoc4Sniper_vf26 (40DAC0)
	virtual int fireBullet(); // CLoc4Sniper_vf32 (40D870)
	virtual int startAttack(); // CLoc4Sniper_vf33 (40D9C0)
	virtual int startPatrol(); // CLoc4Sniper_vf34 (40DA50)
};
// ---- end CLoc4Sniper ----

// ---- CLoc4Doberman ----
// base CChasingEnemy, size 0x2F0, vtable 0x4f54d8, create 0x40dd50
class CLoc4Doberman : public CChasingEnemy {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc4Doberman_vf5 (40DF00)
	virtual int update(int ms); // CLoc4Doberman_vf8 (40DFF0)
	virtual int postLoad(); // CLoc4Doberman_vf13 (40DFC0)
	virtual int clone(); // CLoc4Doberman_clone (40DE20)
	virtual int activate(int invId); // CLoc4Doberman_vf21 (40E840)
	virtual int afterMove(int ms); // CLoc4Doberman_vf23 (40E770)
	virtual int takeDamage(int damage, int type); // CLoc4Doberman_vf26 (40E780)
	virtual int canAttack(); // CLoc4Doberman_vf31 (40E9F0)
	virtual int startPathWalk(); // CLoc4Doberman_vf37 (40E860)
};
// ---- end CLoc4Doberman ----

// ---- CLoc4BlockDestructor ----
// base CPhysicalObject, size 0x1E0, vtable 0x4f5570, create 0x40eac0
class CLoc4BlockDestructor : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc4BlockDestructor_vf5 (40EC50)
	virtual int update(int ms); // CLoc4BlockDestructor_vf8 (40ECC0)
	virtual int postLoad(); // CLoc4BlockDestructor_vf13 (40EBD0)
	virtual int onContact(int info); // CLoc4BlockDestructor_vf24 (40ED90)
};
// ---- end CLoc4BlockDestructor ----

// ---- CLoc4Prisoner ----
// base CChasingEnemy, size 0x448, vtable 0x4f55e4, create 0x40edf0
class CLoc4Prisoner : public CChasingEnemy {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc4Prisoner_vf5 (40F0D0)
	virtual int update(int ms); // CLoc4Prisoner_vf8 (40F690)
	virtual int postLoad(); // CLoc4Prisoner_vf13 (40F4B0)
	virtual int clone(); // CLoc4Prisoner_clone (40EF10)
	virtual int load(); // CLoc4Prisoner_vf16 (40F440)
	virtual int unload(); // CLoc4Prisoner_vf17 (40F460)
	virtual int draw(void *screen, void *offset); // CLoc4Prisoner_vf18 (40F500)
	virtual int activate(int invId); // CLoc4Prisoner_vf21 (40F9C0)
	virtual int takeDamage(int damage, int type); // CLoc4Prisoner_vf26 (40F6D0)
	virtual int strike(); // CLoc4Prisoner_vf32 (40F750)
	virtual int onDeathEnd(); // CLoc4Prisoner_vf35 (40F870)
};
// ---- end CLoc4Prisoner ----

// ---- CDestructableObject ----
// base CPhysicalObject, size 0x1E8, vtable 0x4f8d0c, create 0x47f3d0
class CDestructableObject : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // DestructableObject_serialize (47F4C0)
	virtual int update(int ms); // DestructableObject_update (47F5B0)
	virtual int onContact(int info); // DestructableObject_onContact (47F660)
	virtual int destroy(); // DestructableObject_destroy (47F600)
};
// ---- end CDestructableObject ----

// ---- CLoc4DestructableBase ----
// base CDestructableObject, size 0x200, vtable 0x4f5690, create 0x40f9e0
class CLoc4DestructableBase : public CDestructableObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc4DestructableBase_vf5 (40FBB0)
	virtual int update(int ms); // CLoc4DestructableBase_vf8 (410010)
	virtual int postLoad(); // CLoc4DestructableBase_vf13 (40FF60)
	virtual int load(); // CLoc4DestructableBase_vf16 (40FF20)
	virtual int draw(void *screen, void *offset); // CLoc4DestructableBase_vf18 (40FFA0)
	virtual int destroy(); // CLoc4DestructableBase_vf29 (40FEC0)
};
// ---- end CLoc4DestructableBase ----

// ---- CLoc4Destructable ----
// base CLoc4DestructableBase, size 0x248, vtable 0x4f571c, create 0x4100a0
class CLoc4Destructable : public CLoc4DestructableBase {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc4Destructable_vf5 (410200)
	virtual int destroy(); // CLoc4Destructable_vf29 (4102C0)
};
// ---- end CLoc4Destructable ----

// ---- CLoc4VisCntrl ----
// base CGameObject, size 0x138, vtable 0x4f5794, create 0x4102f0
class CLoc4VisCntrl : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc4VisCntrl_vf5 (4104C0)
	virtual int handleMessage(int cmd, int parId); // CLoc4VisCntrl_vf6 (410950)
	virtual int postLoad(); // CLoc4VisCntrl_vf13 (410750)
};
// ---- end CLoc4VisCntrl ----

// ---- CLoc5Rocketer ----
// base CLoc4Sniper, size 0xAD0, vtable 0x4f57d4, create 0x410a90
class CLoc5Rocketer : public CLoc4Sniper {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc5Rocketer_vf5 (410E40)
	virtual int clone(); // CLoc5Rocketer_clone (410C60)
	virtual int loadBullets(); // CLoc5Rocketer_vf31 (410CC0)
	virtual int fireBullet(); // CLoc5Rocketer_vf32 (410FB0)
};
// ---- end CLoc5Rocketer ----

// ---- CLoc5Sceleton ----
// base CChasingEnemy, size 0x2E8, vtable 0x4f5860, create 0x411100
class CLoc5Sceleton : public CChasingEnemy {
public:
	virtual int handleMessage(int cmd, int parId); // CLoc5Sceleton_vf6 (411270)
	virtual int clone(); // CLoc5Sceleton_clone (4111B0)
};
// ---- end CLoc5Sceleton ----

// ---- CLoc5Jumper ----
// base CLoc4Doberman, size 0x2F0, vtable 0x4f58f8, create 0x4112a0
class CLoc5Jumper : public CLoc4Doberman {
public:
};
// ---- end CLoc5Jumper ----

// ---- CLoc5DelaySwitch ----
// base CGameObject, size 0x168, vtable 0x4f5990, create 0x411390
class CLoc5DelaySwitch : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc5DelaySwitch_vf5 (411510)
	virtual int handleMessage(int cmd, int parId); // CLoc5DelaySwitch_vf6 (411660)
	virtual int update(int ms); // CLoc5DelaySwitch_vf8 (4116A0)
	virtual int postLoad(); // CLoc5DelaySwitch_vf13 (411630)
};
// ---- end CLoc5DelaySwitch ----

// ---- CLoc5TetrisController ----
// base CGameObject, size 0x140, vtable 0x4f59d0, create 0x411700
class CLoc5TetrisController : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc5TetrisController_vf5 (4118D0)
	virtual int handleMessage(int cmd, int parId); // CLoc5TetrisController_vf6 (411D40)
	virtual int postLoad(); // CLoc5TetrisController_vf13 (411B90)
};
// ---- end CLoc5TetrisController ----

// ---- CLoc5PairedShooterController ----
// base CGameObject, size 0x120, vtable 0x4f5a28, create 0x411f90
class CLoc5PairedShooterController : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc5PairedShooterController_vf5 (412080)
	virtual int update(int ms); // CLoc5PairedShooterController_vf8 (412160)
};
// ---- end CLoc5PairedShooterController ----

// ---- CHeroTrigger ----
// base CGameObject, size 0x170, vtable 0x4f8130, create 0x471f20
class CHeroTrigger : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CHeroTrigger_vf5 (4720A0)
	virtual int update(int ms); // CHeroTrigger_vf8 (472230)
	virtual int debugDraw(void *screen, int offset); // CHeroTrigger_vf9 (472390)
	virtual int fire(); // CHeroTrigger_vf16 (472370)
};
// ---- end CHeroTrigger ----

// ---- CDialogTrigger ----
// base CHeroTrigger, size 0x198, vtable 0x4f8174, create 0x4724e0
class CDialogTrigger : public CHeroTrigger {
public:
	virtual int serialize(int a1, int a2, int a3); // CDialogTrigger_vf5 (472670)
	virtual int handleMessage(int cmd, int parId); // CDialogTrigger_vf6 (4727C0)
	virtual int update(int ms); // CDialogTrigger_vf8 (472770)
	virtual int postLoad(); // CDialogTrigger_vf13 (472640)
	virtual int fire(); // CDialogTrigger_vf16 (472740)
};
// ---- end CDialogTrigger ----

// ---- CLoc5FinalTrigger ----
// base CDialogTrigger, size 0x1A0, vtable 0x4f5a68, create 0x412280
class CLoc5FinalTrigger : public CDialogTrigger {
public:
	virtual int serialize(int a1, int a2, int a3); // CLoc5FinalTrigger_vf5 (412400)
	virtual int handleMessage(int cmd, int parId); // CLoc5FinalTrigger_vf6 (412470)
	virtual int update(int ms); // CLoc5FinalTrigger_vf8 (412570)
};
// ---- end CLoc5FinalTrigger ----

// ---- CJumpDebugger ----
// base CVisibleObject, size 0x138, vtable 0x4f5ad8, create 0x4140c0
class CJumpDebugger : public CVisibleObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CJumpDebugger_vf5 (414240)
	virtual int handleMessage(int cmd, int parId); // CJumpDebugger_vf6 (4144C0)
	virtual int update(int ms); // CJumpDebugger_vf8 (414300)
	virtual int postLoad(); // CJumpDebugger_vf13 (4142B0)
	virtual int draw(void *screen, void *offset); // CJumpDebugger_vf18 (414520)
};
// ---- end CJumpDebugger ----

// ---- CLoc4MovingBlockDebugger ----
// base CGameObject, size 0x118, vtable 0x4f5b38, create 0x4146f0
class CLoc4MovingBlockDebugger : public CGameObject {
public:
	virtual int handleMessage(int cmd, int parId); // CLoc4MovingBlockDebugger_vf6 (4147E0)
};
// ---- end CLoc4MovingBlockDebugger ----

// ---- CLoopsDebugger ----
// base CPhysicalObject, size 0x5F0, vtable 0x4f5b78, create 0x414910
class CLoopsDebugger : public CPhysicalObject {
public:
	virtual int update(int ms); // CLoopsDebugger_vf8 (414B00)
	virtual int debugDraw(void *screen, int offset); // CLoopsDebugger_vf9 (414BC0)
	virtual int afterMove(int ms); // CLoopsDebugger_vf23 (414F10)
};
// ---- end CLoopsDebugger ----

// ---- CAwDlgYesNoParams ----
// base CSerializable, size 0x14, vtable 0x4f67b0, create 0x445450
class CAwDlgYesNoParams : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // AwDlgYesNoParams_serialize (445560)
};
// ---- end CAwDlgYesNoParams ----

// ---- CAwDlgYesNo ----
// base CAwDialog, size 0x3F8, vtable 0x4f67c8, create 0x445660
class CAwDlgYesNo : public CAwDialog {
public:
	virtual int open(int deleteOnClose, int parent); // AwDlgYesNo_open (4457D0)
};
// ---- end CAwDlgYesNo ----

// ---- CAwDebugButton ----
// base CAwDlgButton, size 0x1A8, vtable 0x4f68ec, create 0x446000
class CAwDebugButton : public CAwDlgButton {
public:
	virtual int hitTest(int x, int y); // AwDebugButton_hitTest (4461B0)
	virtual int draw(void *screen, void *offset); // AwDebugButton_drawFrame (4460E0)
};
// ---- end CAwDebugButton ----

// ---- CAwDlgButtonYesNo ----
// base CAwDlgButton, size 0x1C0, vtable 0x4f694c, create 0x4461d0
class CAwDlgButtonYesNo : public CAwDlgButton {
public:
	virtual int serialize(int a1, int a2, int a3); // AwDlgButtonYesNo_serialize (4462E0)
	virtual int onLButtonDown(); // AwDlgButtonYesNo_play (4463B0)
};
// ---- end CAwDlgButtonYesNo ----

// ---- CAwDlgLabel ----
// base CAwDlgItem, size 0x158, vtable 0x4f69ac, create 0x4463f0
class CAwDlgLabel : public CAwDlgItem {
public:
	virtual int draw(void *screen, void *offset); // AwDlgLabel_draw (4464A0)
};
// ---- end CAwDlgLabel ----

// ---- CAwDlgMessage ----
// base CAwDialog, size 0x3F0, vtable 0x4f6a0c, create 0x4464f0
class CAwDlgMessage : public CAwDialog {
public:
	virtual int draw(void *screen); // AwDlgMessage_draw (4466D0)
	virtual int open(int deleteOnClose, int parent); // AwDlgMessage_open (446710)
};
// ---- end CAwDlgMessage ----

// ---- CAwDlgSlider ----
// base CAwDlgButton, size 0x1C8, vtable 0x4f6a70, create 0x446890
class CAwDlgSlider : public CAwDlgButton {
public:
	virtual int serialize(int a1, int a2, int a3); // AwDlgSlider_serialize (446990)
	virtual int update(int ms); // AwDlgSlider_onMouseMove (446C30)
	virtual int hitTest(int x, int y); // AwDlgSlider_hitTest (446B00)
	virtual int postLoad(); // AwDlgSlider_update (446AA0)
	virtual int draw(void *screen, void *offset); // AwDlgSlider_draw (446E20)
	virtual int onLButtonDown(); // AwDlgSlider_beginDrag (446B30)
	virtual int onLButtonUp(); // AwDlgSlider_endDrag (446B70)
};
// ---- end CAwDlgSlider ----

// ---- CAwDlgRestartQuerry ----
// base CAwMultiLineMessage, size 0x408, vtable 0x4f6b58, create 0x447110
class CAwDlgRestartQuerry : public CAwMultiLineMessage {
public:
	virtual int open(int deleteOnClose, int parent); // AwDlgRestartQuerry_open (4472C0)
};
// ---- end CAwDlgRestartQuerry ----

// ---- CAwDlgRestart ----
// base CAwMultiLineMessage, size 0x458, vtable 0x4f6bbc, create 0x447570
class CAwDlgRestart : public CAwMultiLineMessage {
public:
	virtual int handleMessage(int cmd, int parId); // AwDlgRestart_handleMessage (447970)
	virtual int update(int ms); // AwDlgRestart_update (447920)
	virtual int open(int deleteOnClose, int parent); // AwDlgRestart_open (4477E0)
	virtual int onResult(); // AwDlgRestart_vfn23 (4479B0)
	virtual void buildLines(); // AwDlgRestart_clearText (4476F0)
};
// ---- end CAwDlgRestart ----

// ---- CAwDlgRestartEnd ----
// base CAwDlgRestart, size 0x458, vtable 0x4f6c24, create 0x4479d0
class CAwDlgRestartEnd : public CAwDlgRestart {
public:
	virtual void buildLines(); // AwDlgRestartEnd_clearText (447AE0)
};
// ---- end CAwDlgRestartEnd ----

// ---- CDlgCreditsMenu ----
// base CAwDialog, size 0x3E0, vtable 0x4f6c8c, create 0x447c30
class CDlgCreditsMenu : public CAwDialog {
public:
	virtual int open(int deleteOnClose, int parent); // AwDlgCreditsMenu_open (447D10)
};
// ---- end CDlgCreditsMenu ----

// ---- CCredits ----
// base CAwDlgItem, size 0x188, vtable 0x4f6cf0, create 0x447d50
class CCredits : public CAwDlgItem {
public:
	virtual int serialize(int a1, int a2, int a3); // Credits_serialize (447EE0)
	virtual int postLoad(); // Credits_start (447FC0)
	virtual void tick(int ms); // Credits_update (448070)
};
// ---- end CCredits ----

// ---- CHintScreen ----
// base CAwModalObject, size 0x140, vtable 0x4f6ed0, create 0x44eba0
class CHintScreen : public CAwModalObject {
public:
	virtual int handleMessage(int cmd, int parId); // HintScreen_handleMessage (44EE70)
	virtual int update(int ms); // HintScreen_update (44EE50)
	virtual int draw(void *screen); // HintScreen_draw (44EED0)
};
// ---- end CHintScreen ----

// ---- CLogo ----
// base CAwModalObject, size 0x120, vtable 0x4f6f28, create 0x44ff60
class CLogo : public CAwModalObject {
public:
	virtual int handleMessage(int cmd, int parId); // Logo_handleMessage (4501B0)
	virtual int update(int ms); // Logo_onFinish (450120)
	virtual void updateFrame(int ms); // Logo_update (4500D0)
	virtual int draw(void *screen); // Logo_draw (450140)
	virtual int load(); // Logo_vfn20 (450240)
	virtual int unload(); // Logo_vfn21 (450210)
};
// ---- end CLogo ----

// ---- CRegion ----
// base CSerializable, size 0xF0, vtable 0x4f6ff4, create 0x4509b0
class CRegion : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // Region_serialize (4516D0)
	virtual void unused(int a1); // nullsub_5 (4516C0)
};
// ---- end CRegion ----

// ---- CMessageParam ----
// base CSerializable, size 0x8, vtable 0x4f6fdc, create 0x450a40
class CMessageParam : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // MessageParam_serialize (451550)
};
// ---- end CMessageParam ----

// ---- CMessage ----
// base CStaticGameObject, size 0x28, vtable 0x4f6fb0, create 0x450b50
class CMessage : public CStaticGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // Message_serialize (451280)
};
// ---- end CMessage ----

// ---- CFloatPoint ----
// base CSerializable, size 0x20, vtable 0x4f709c, create 0x452410
class CFloatPoint : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // FloatPoint_serialize (4525C0)
};
// ---- end CFloatPoint ----

// ---- CFloatRect ----
// base CSerializable, size 0x28, vtable 0x4f70b4, create 0x452a20
class CFloatRect : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // FloatRect_serialize (452BD0)
};
// ---- end CFloatRect ----

// ---- CPhysObjState ----
// base CSerializable, size 0x78, vtable 0x4f70cc, create 0x452ec0
class CPhysObjState : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // PhysObjState_serialize (453130)
};
// ---- end CPhysObjState ----

// ---- CCursorFollower ----
// base CPhysicalObject, size 0x1E8, vtable 0x4f7168, create 0x454840
class CCursorFollower : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CursorFollower_serialize (454930)
	virtual int update(int ms); // CursorFollower_update (4549D0)
};
// ---- end CCursorFollower ----

// ---- CLadder ----
// base CVisibleObject, size 0x118, vtable 0x4f71dc, create 0x454b00
class CLadder : public CVisibleObject {
public:
	virtual int serialize(int a1, int a2, int a3); // Ladder_serialize (454C60)
	virtual int clone(); // Ladder_clone (454BB0)
};
// ---- end CLadder ----

// ---- CScrollBinder ----
// base CGameObject, size 0x198, vtable 0x4f729c, create 0x455360
class CScrollBinder : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // ScrollBinder_serialize (455520)
	virtual int debugDraw(void *screen, int offset); // ScrollBinder_drawDebug (455BD0)
	virtual int setPosition(int x, int y); // ScrollBinder_setPos (455E70)
	virtual int attachBody(int a1); // ScrollBinder_attachBody (455600)
	virtual int afterMove(int ms); // ScrollBinder_update (455980)
	virtual void moveBodyTo(int x, int y); // ScrollBinder_setPos3 (455F10)
};
// ---- end CScrollBinder ----

// ---- CComposite ----
// base CPhysicalObject, size 0x1F0, vtable 0x4f7308, create 0x456070
class CComposite : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // Composite_serialize (456210)
	virtual int postLoad(); // Composite_updateBounds (456760)
	virtual int attachBody(int a1); // Composite_attachBody (4564D0)
};
// ---- end CComposite ----

// ---- CSceneContainer ----
// base CSerializable, size 0x24, vtable 0x4f73c0, create 0x456a00
class CSceneContainer : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // SceneContainer_serialize (457300)
};
// ---- end CSceneContainer ----

// ---- CProject ----
// base CSerializable, size 0x280, vtable 0x4f73d8, create 0x456a90
class CProject : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // Project_serialize (457DB0)
	virtual void saveProgress(); // nullsub_1 (401A30)
	virtual int drawNoScene(); // Project_drawNoScene (459220)
};
// ---- end CProject ----

// ---- CPlayerData ----
// base CSerializable, size 0x10, vtable 0x4f7390, create 0x456c20
class CPlayerData : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // PlayerData_serialize (456D00)
};
// ---- end CPlayerData ----

// ---- CHelperGraphicIds ----
// base CSerializable, size 0x20, vtable 0x4f73a8, create 0x456f70
class CHelperGraphicIds : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // HelperGraphicIds_serialize (457060)
};
// ---- end CHelperGraphicIds ----

// ---- CAwInvItem ----
// base CStaticGameObject, size 0x34, vtable 0x4f7470, create 0x45a3e0
class CAwInvItem : public CStaticGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // AwInvItem_serialize (45A6A0)
};
// ---- end CAwInvItem ----

// ---- CAwInvStock ----
// base CSerializable, size 0x18, vtable 0x4f7488, create 0x45a980
class CAwInvStock : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // AwInvStock_serialize (45AB20)
};
// ---- end CAwInvStock ----

// ---- CAwPickable ----
// base CAwPicture, size 0x178, vtable 0x4f74a0, create 0x45ae40
class CAwPickable : public CAwPicture {
public:
	virtual int serialize(int a1, int a2, int a3); // CAwPickable_vf5 (45B050)
	virtual int update(int ms); // CAwPickable_vf8 (45B130)
	virtual int clone(); // CAwPickable_clone (45AF30)
	virtual int load(); // CAwPickable_vf16 (45B2D0)
};
// ---- end CAwPickable ----

// ---- CAwAniPickable ----
// base CAwPickable, size 0x2C8, vtable 0x4f74ec, create 0x45b4c0
class CAwAniPickable : public CAwPickable {
public:
	virtual int serialize(int a1, int a2, int a3); // CAwAniPickable_vf5 (45B6E0)
	virtual int update(int ms); // CAwAniPickable_vf8 (45B7B0)
	virtual int clone(); // CAwAniPickable_clone (45B5A0)
	virtual int load(); // CAwAniPickable_vf16 (45B7E0)
	virtual int unload(); // CAwAniPickable_vf17 (45B920)
	virtual int draw(void *screen, void *offset); // CAwAniPickable_vf18 (45B940)
};
// ---- end CAwAniPickable ----

// ---- CPassage ----
// base CSerializable, size 0x14, vtable 0x4f7538, create 0x45b9a0
class CPassage : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // CPassage_vf5 (45BA80)
};
// ---- end CPassage ----

// ---- CKeyToMessage ----
// base CSerializable, size 0x10, vtable 0x4f7568, create 0x45c390
class CKeyToMessage : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // CKeyToMessage_vf5 (45C5E0)
};
// ---- end CKeyToMessage ----

// ---- CAwDynamicDxPicture ----
// base CVisibleObject, size 0x148, vtable 0x4f760c, create 0x45e590
class CAwDynamicDxPicture : public CVisibleObject {
public:
	virtual int debugDraw(void *screen, int offset); // CAwDynamicDxPicture_vf9 (45EA20)
	virtual int load(); // CAwDynamicDxPicture_vf16 (45EA80)
	virtual int unload(); // CAwDynamicDxPicture_vf17 (45EA40)
	virtual int draw(void *screen, void *offset); // CAwDynamicDxPicture_vf18 (45E7E0)
};
// ---- end CAwDynamicDxPicture ----

// ---- CDxPhase ----
// base CSerializable, size 0x38, vtable 0x4f7658, create 0x45ee00
class CDxPhase : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // CDxPhase_vf5 (45F010)
	virtual int ensureTexture(); // CDxPhase_vf6 (45F700)
};
// ---- end CDxPhase ----

// ---- CDxMovement ----
// base CSerializable, size 0x34, vtable 0x4f7678, create 0x45f720
class CDxMovement : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // CDxMovement_vf5 (45F8A0)
	virtual int ensureTextures(); // CDxMovement_vf6 (45FE80)
};
// ---- end CDxMovement ----

// ---- CMovingPicture ----
// base CAwPicture, size 0x178, vtable 0x4f76a8, create 0x45fec0
class CMovingPicture : public CAwPicture {
public:
	virtual int serialize(int a1, int a2, int a3); // CMovingPicture_vf5 (4601A0)
	virtual int update(int ms); // CMovingPicture_vf8 (4600F0)
	virtual int postLoad(); // CMovingPicture_vf13 (460270)
};
// ---- end CMovingPicture ----

// ---- CBeam ----
// base CVisibleObject, size 0x140, vtable 0x4f76f4, create 0x4602b0
class CBeam : public CVisibleObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CBeam_vf5 (4605A0)
	virtual int update(int ms); // CBeam_vf8 (460940)
	virtual int postLoad(); // CBeam_vf13 (460640)
	virtual int load(); // CBeam_vf16 (460740)
	virtual int unload(); // CBeam_vf17 (460820)
	virtual int draw(void *screen, void *offset); // CBeam_vf18 (4606A0)
	virtual int buildQuad(float x, float y); // nullsub_12 (489DD0)
	virtual int updateAlpha(); // CBeam_vf20 (4609F0)
};
// ---- end CBeam ----

// ---- CBlinkingPicture ----
// base CBeam, size 0x158, vtable 0x4f7748, create 0x460cc0
class CBlinkingPicture : public CBeam {
public:
	virtual int serialize(int a1, int a2, int a3); // CBlinkingPicture_vf5 (460DD0)
	virtual int buildQuad(float x, float y); // CBlinkingPicture_vf19 (460EF0)
	virtual int updateAlpha(); // CBlinkingPicture_vf20 (4610A0)
};
// ---- end CBlinkingPicture ----

// ---- CFader ----
// base CAwDynamicDxPicture, size 0x158, vtable 0x4f779c, create 0x4611d0
class CFader : public CAwDynamicDxPicture {
public:
	virtual int update(int ms); // CFader_vf8 (461330)
};
// ---- end CFader ----

// ---- CDxAnimatedObject ----
// base CVisibleObject, size 0x150, vtable 0x4f783c, create 0x4620e0
class CDxAnimatedObject : public CVisibleObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CDxAnimatedObject_vf5 (462250)
	virtual int update(int ms); // CDxAnimatedObject_vf8 (462360)
	virtual int load(); // CDxAnimatedObject_vf16 (4622C0)
	virtual int unload(); // CDxAnimatedObject_vf17 (462350)
	virtual int draw(void *screen, void *offset); // CDxAnimatedObject_vf18 (4623B0)
};
// ---- end CDxAnimatedObject ----

// ---- CMovingAni ----
// base CAnimatedObject, size 0x168, vtable 0x4f78b0, create 0x462550
class CMovingAni : public CAnimatedObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CMovingAni_vf5 (462730)
	virtual int update(int ms); // CMovingAni_vf8 (462800)
	virtual int debugDraw(void *screen, int offset); // CMovingAni_vf9 (4628E0)
};
// ---- end CMovingAni ----

// ---- CFish ----
// base CMovingAni, size 0x190, vtable 0x4f7904, create 0x462970
class CFish : public CMovingAni {
public:
	virtual int serialize(int a1, int a2, int a3); // CFish_vf5 (462D10)
	virtual int update(int ms); // CFish_vf8 (463070)
	virtual int debugDraw(void *screen, int offset); // CFish_vf9 (463190)
	virtual int postLoad(); // CFish_vf13 (463010)
};
// ---- end CFish ----

// ---- CPathItem ----
// base CPhysicalObject, size 0x1F8, vtable 0x4f7a98, create 0x4694b0
class CPathItem : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CPathItem_vf5 (469680)
	virtual int update(int ms); // CPathItem_vf8 (4699B0)
	virtual int debugDraw(void *screen, int offset); // CPathItem_vf9 (469810)
	virtual int clone(); // CPathItem_clone (469580)
};
// ---- end CPathItem ----

// ---- CMovementId ----
// base CSerializable, size 0xC, vtable 0x4f7b0c, create 0x4699f0
class CMovementId : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // CMovementId_vf5 (469B00)
};
// ---- end CMovementId ----

// ---- CWalkerEnemy ----
// base CCharacter, size 0x290, vtable 0x4f7b24, create 0x469b90
class CWalkerEnemy : public CCharacter {
public:
	virtual int serialize(int a1, int a2, int a3); // CWalkerEnemy_vf5 (469CA0)
	virtual int handleMessage(int cmd, int parId); // CWalkerEnemy_vf6 (469E00)
	virtual int update(int ms); // CWalkerEnemy_vf8 (469E30)
	virtual int debugDraw(void *screen, int offset); // CWalkerEnemy_vf9 (46A3D0)
	virtual int postLoad(); // CWalkerEnemy_vf13 (46A2E0)
	virtual int afterMove(int ms); // CWalkerEnemy_vf23 (46A150)
	virtual int takeDamage(int damage, int type); // CWalkerEnemy_vf26 (46A560)
};
// ---- end CWalkerEnemy ----

// ---- CSearchRect ----
// base CFloatRect, size 0x30, vtable 0x4f7cd8, create 0x46d170
class CSearchRect : public CFloatRect {
public:
	virtual int serialize(int a1, int a2, int a3); // CSearchRect_vf5 (46D300)
};
// ---- end CSearchRect ----

// ---- CSearchRects ----
// base CSerializable, size 0x1C, vtable 0x4f7cf0, create 0x46d4a0
class CSearchRects : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // CSearchRects_vf5 (46D620)
};
// ---- end CSearchRects ----

// ---- CDialogSequence ----
// base CSerializable, size 0x24, vtable 0x4f7d1c, create 0x46da90
class CDialogSequence : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // CDialogSequence_vf5 (46DBA0)
};
// ---- end CDialogSequence ----

// ---- CActiveZone ----
// base CPhysicalObject, size 0x1E0, vtable 0x4f7e28, create 0x46fca0
class CActiveZone : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CActiveZone_vf5 (46FE70)
	virtual int handleMessage(int cmd, int parId); // CActiveZone_vf6 (46FEE0)
	virtual int debugDraw(void *screen, int offset); // CActiveZone_vf9 (46FF40)
	virtual int clone(); // CActiveZone_clone (46FDA0)
};
// ---- end CActiveZone ----

// ---- CPassiveEnemyBase ----
// base CPhysicalObject, size 0x1F8, vtable 0x4f7f18, create 0x4708f0
class CPassiveEnemyBase : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CPassiveEnemyBase_vf5 (470AE0)
	virtual int handleMessage(int cmd, int parId); // CPassiveEnemyBase_vf6 (470E50)
	virtual int update(int ms); // CPassiveEnemyBase_vf8 (470D10)
	virtual int debugDraw(void *screen, int offset); // CPassiveEnemyBase_vf9 (470C90)
	virtual int clone(); // CPassiveEnemyBase_clone (4709E0)
	virtual int activate(int invId); // CPassiveEnemyBase_vf21 (470E90)
	virtual int fire(); // nullsub_2 (403E10)
};
// ---- end CPassiveEnemyBase ----

// ---- CPassiveEnemy ----
// base CPassiveEnemyBase, size 0x3F8, vtable 0x4f7f90, create 0x470f10
class CPassiveEnemy : public CPassiveEnemyBase {
public:
	virtual int serialize(int a1, int a2, int a3); // CPassiveEnemy_vf5 (471160)
	virtual int clone(); // CPassiveEnemy_clone (471010)
	virtual int fire(); // CPassiveEnemy_vf29 (471230)
};
// ---- end CPassiveEnemy ----

// ---- CAwDelayDoor ----
// base CAwDoor, size 0x210, vtable 0x4f807c, create 0x471910
class CAwDelayDoor : public CAwDoor {
public:
	virtual int serialize(int a1, int a2, int a3); // CAwDelayDoor_vf5 (471AA0)
	virtual int handleMessage(int cmd, int parId); // CAwDelayDoor_vf6 (471B10)
	virtual int update(int ms); // CAwDelayDoor_vf8 (471B60)
	virtual int clone(); // CAwDelayDoor_clone (4719D0)
};
// ---- end CAwDelayDoor ----

// ---- CProximityTrigger ----
// base CGameObject, size 0x168, vtable 0x4f80f0, create 0x471bc0
class CProximityTrigger : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CProximityTrigger_vf5 (471D60)
	virtual int update(int ms); // CProximityTrigger_vf8 (471EA0)
	virtual int debugDraw(void *screen, int offset); // CHeroTrigger_vf9 (472390)
};
// ---- end CProximityTrigger ----

// ---- CSpawner ----
// base CGameObject, size 0x128, vtable 0x4f81b8, create 0x472800
class CSpawner : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CSpawner_vf5 (472900)
	virtual int debugDraw(void *screen, int offset); // CSpawner_vf9 (472A60)
	virtual int postLoad(); // CSpawner_vf13 (472CD0)
};
// ---- end CSpawner ----

// ---- CAwContactKiller ----
// base CPhysicalObject, size 0x1F0, vtable 0x4f81f8, create 0x472cf0
class CAwContactKiller : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CAwContactKiller_vf5 (472DF0)
	virtual int postLoad(); // CAwContactKiller_vf13 (472F70)
	virtual int restartSound(); // CAwContactKiller_vf15 (472FA0)
	virtual int attachBody(int a1); // CAwContactKiller_vf22 (472F10)
	virtual int onContact(int info); // CAwContactKiller_vf24 (472F40)
};
// ---- end CAwContactKiller ----

// ---- CAwBalance ----
// base CPhysicalObject, size 0x4E0, vtable 0x4f82e8, create 0x473290
class CAwBalance : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CAwBalance_vf5 (473520)
	virtual int update(int ms); // CAwBalance_vf8 (473C90)
	virtual int debugDraw(void *screen, int offset); // CAwBalance_vf9 (474620)
	virtual int postLoad(); // CAwBalance_vf13 (473FE0)
	virtual int load(); // CAwBalance_vf16 (4746A0)
	virtual int unload(); // CAwBalance_vf17 (474700)
	virtual int draw(void *screen, void *offset); // CAwBalance_vf18 (474750)
	virtual int afterMove(int ms); // CAwBalance_vf23 (473EC0)
};
// ---- end CAwBalance ----

// ---- CAwBridge ----
// base CAwButton, size 0x250, vtable 0x4f8390, create 0x4748d0
class CAwBridge : public CAwButton {
public:
	virtual int serialize(int a1, int a2, int a3); // CAwBridge_vf5 (4749C0)
	virtual int handleMessage(int cmd, int parId); // CAwBridge_vf6 (474A30)
	virtual int activate(int invId); // CAwBridge_vf21 (474A60)
};
// ---- end CAwBridge ----

// ---- CAwCylinderKiller ----
// base CAwContactKiller, size 0x1F0, vtable 0x4f8404, create 0x474af0
class CAwCylinderKiller : public CAwContactKiller {
public:
	virtual int attachBody(int a1); // CAwCylinderKiller_vf22 (474BD0)
};
// ---- end CAwCylinderKiller ----

// ---- CSwPool ----
// base CPhysicalObject, size 0x3D8, vtable 0x4f8478, create 0x474fa0
class CSwPool : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CSwPool_vf5 (475290)
	virtual int handleMessage(int cmd, int parId); // CSwPool_vf6 (4758E0)
	virtual int update(int ms); // CSwPool_vf8 (475A80)
	virtual int debugDraw(void *screen, int offset); // CSwPool_vf9 (476540)
	virtual int postLoad(); // CSwPool_vf13 (475FC0)
	virtual int load(); // CSwPool_vf16 (476190)
	virtual int unload(); // loc_4761B0 (4761B0)
	virtual int draw(void *screen, void *offset); // CSwPool_vf18 (476470)
	virtual int activate(int invId); // CSwPool_vf21 (475D10)
	virtual void *getGridRect(void *out); // CSwPool_vf28 (476140)
};
// ---- end CSwPool ----

// ---- CPump ----
// base CPhysicalObject, size 0x208, vtable 0x4f8500, create 0x476640
class CPump : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CPump_vf5 (476810)
	virtual int handleMessage(int cmd, int parId); // CPump_vf6 (476C70)
	virtual int update(int ms); // CPump_vf8 (476D50)
	virtual int postLoad(); // CPump_vf13 (476F20)
	virtual int activate(int invId); // CPump_vf21 (476CB0)
	virtual int onPush(int flags); // CPump_vf29 (476E30)
};
// ---- end CPump ----

// ---- CPumpEx ----
// base CPump, size 0x238, vtable 0x4f8578, create 0x476f80
class CPumpEx : public CPump {
public:
	virtual int serialize(int a1, int a2, int a3); // CPumpEx_vf5 (4770F0)
	virtual int postLoad(); // CPumpEx_vf13 (4773B0)
	virtual int activate(int invId); // CPumpEx_vf21 (4775A0)
	virtual int onPush(int flags); // CPumpEx_vf29 (477840)
};
// ---- end CPumpEx ----

// ---- CLift ----
// base CPhysicalObject, size 0x228, vtable 0x4f8604, create 0x477950
class CLift : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CLift_vf5 (477B70)
	virtual int debugDraw(void *screen, int offset); // CLift_vf9 (4782F0)
	virtual int postLoad(); // CLift_vf13 (477F30)
	virtual int restartSound(); // CLift_vf15 (478130)
	virtual int afterMove(int ms); // CLift_vf23 (478160)
};
// ---- end CLift ----

// ---- CControlledLift ----
// base CLift, size 0x228, vtable 0x4f8678, create 0x4789c0
class CControlledLift : public CLift {
public:
	virtual int serialize(int a1, int a2, int a3); // CControlledLift_vf5 (478AA0)
	virtual int handleMessage(int cmd, int parId); // CWaitedLift_vf6 (479350)
	virtual int update(int ms); // CControlledLift_vf8 (478AC0)
};
// ---- end CControlledLift ----

// ---- CAutoLift ----
// base CLift, size 0x228, vtable 0x4f86ec, create 0x478b30
class CAutoLift : public CLift {
public:
	virtual int serialize(int a1, int a2, int a3); // CAutoLift_vf5 (478C10)
	virtual int handleMessage(int cmd, int parId); // CAutoLift_vf6 (478D20)
	virtual int update(int ms); // CAutoLift_vf8 (478C80)
};
// ---- end CAutoLift ----

// ---- CAutoReturnedLift ----
// base CLift, size 0x230, vtable 0x4f8760, create 0x478dc0
class CAutoReturnedLift : public CLift {
public:
	virtual int serialize(int a1, int a2, int a3); // CAutoReturnedLift_vf5 (478EA0)
	virtual int handleMessage(int cmd, int parId); // CWaitedLift_vf6 (479350)
	virtual int update(int ms); // CAutoReturnedLift_vf8 (478F10)
};
// ---- end CAutoReturnedLift ----

// ---- CEmptyReturnedLift ----
// base CLift, size 0x228, vtable 0x4f87d4, create 0x479020
class CEmptyReturnedLift : public CLift {
public:
	virtual int handleMessage(int cmd, int parId); // CWaitedLift_vf6 (479350)
	virtual int update(int ms); // CEmptyReturnedLift_vf8 (4790E0)
};
// ---- end CEmptyReturnedLift ----

// ---- CWaitedLift ----
// base CLift, size 0x228, vtable 0x4f8848, create 0x479190
class CWaitedLift : public CLift {
public:
	virtual int serialize(int a1, int a2, int a3); // CControlledLift_vf5 (478AA0)
	virtual int handleMessage(int cmd, int parId); // CWaitedLift_vf6 (479350)
	virtual int update(int ms); // CWaitedLift_vf8 (479270)
};
// ---- end CWaitedLift ----

// ---- CKillingBeam ----
// base CBeam, size 0x198, vtable 0x4f88bc, create 0x4793b0
class CKillingBeam : public CBeam {
public:
	virtual int serialize(int a1, int a2, int a3); // CKillingBeam_vf5 (479570)
	virtual int handleMessage(int cmd, int parId); // CKillingBeam_vf6 (4798E0)
	virtual int update(int ms); // CKillingBeam_vf8 (4797E0)
	virtual int debugDraw(void *screen, int offset); // CKillingBeam_vf9 (479A80)
	virtual int postLoad(); // CKillingBeam_vf13 (479770)
	virtual int restartSound(); // CKillingBeam_vf15 (4797B0)
	virtual int load(); // CKillingBeam_vf16 (4799F0)
	virtual int draw(void *screen, void *offset); // CKillingBeam_vf18 (479A30)
	virtual int buildQuad(float x, float y); // CKillingBeam_vf19 (479B90)
	virtual int toggle(int flag); // CKillingBeam_vf21 (479940)
};
// ---- end CKillingBeam ----

// ---- CSignalBeam ----
// base CBeam, size 0x170, vtable 0x4f892c, create 0x47a640
class CSignalBeam : public CBeam {
public:
	virtual int serialize(int a1, int a2, int a3); // CSignalBeam_vf5 (47A7D0)
	virtual int handleMessage(int cmd, int parId); // CSignalBeam_vf6 (47A990)
	virtual int update(int ms); // CSignalBeam_vf8 (47A930)
	virtual int debugDraw(void *screen, int offset); // CSignalBeam_vf9 (47AC70)
	virtual int postLoad(); // CSignalBeam_vf13 (47B060)
	virtual int buildQuad(float x, float y); // CSignalBeam_vf19 (47AD60)
};
// ---- end CSignalBeam ----

// ---- CReflectorState ----
// base CSerializable, size 0x24, vtable 0x4f8984, create 0x47b1e0
class CReflectorState : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // CReflectorState_vf5 (47B2C0)
};
// ---- end CReflectorState ----

// ---- CBeamReflector ----
// base CPhysicalObject, size 0x218, vtable 0x4f899c, create 0x47b5d0
class CBeamReflector : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CBeamReflector_vf5 (47B830)
	virtual int handleMessage(int cmd, int parId); // CBeamReflector_vf6 (47BC90)
	virtual int update(int ms); // CBeamReflector_vf8 (47BC80)
	virtual int activate(int invId); // CBeamReflector_vf21 (47BD10)
};
// ---- end CBeamReflector ----

// ---- CBeamDetector ----
// base CPhysicalObject, size 0x270, vtable 0x4f8a38, create 0x47c0a0
class CBeamDetector : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CBeamDetector_vf5 (47C340)
	virtual int handleMessage(int cmd, int parId); // CBeamDetector_vf6 (47C4F0)
	virtual int clone(); // CBeamDetector_clone (47C1A0)
};
// ---- end CBeamDetector ----

// ---- CBeamDetectorEx ----
// base CBeamDetector, size 0x300, vtable 0x4f8aac, create 0x47c590
class CBeamDetectorEx : public CBeamDetector {
public:
	virtual int serialize(int a1, int a2, int a3); // CBeamDetectorEx_vf5 (47C840)
	virtual int handleMessage(int cmd, int parId); // CBeamDetectorEx_vf6 (47C970)
	virtual int clone(); // CBeamDetectorEx_clone (47C6B0)
};
// ---- end CBeamDetectorEx ----

// ---- CParticle ----
// base CVisibleObject, size 0x180, vtable 0x4f8b20, create 0x47ca50
class CParticle : public CVisibleObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CParticle_vf5 (47CCB0)
	virtual int update(int ms); // CParticle_vf8 (47CF50)
	virtual int debugDraw(void *screen, int offset); // CParticle_vf9 (47CE80)
	virtual int load(); // CParticle_vf16 (47D080)
	virtual int unload(); // CParticle_vf17 (47D0D0)
	virtual int draw(void *screen, void *offset); // CParticle_vf18 (47CE30)
	virtual int restartLife(); // CParticle_vf19 (47D0E0)
};
// ---- end CParticle ----

// ---- CParticleSystem ----
// base CPhysicalObject, size 0x380, vtable 0x4f8b70, create 0x47d170
class CParticleSystem : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // CParticleSystem_vf5 (47D340)
	virtual int handleMessage(int cmd, int parId); // CParticleSystem_vf6 (47DAC0)
	virtual int update(int ms); // CParticleSystem_vf8 (47D690)
	virtual int debugDraw(void *screen, int offset); // CParticleSystem_vf9 (47D4F0)
	virtual int postLoad(); // CParticleSystem_vf13 (47DA90)
	virtual int load(); // CParticleSystem_vf16 (47DB20)
	virtual int unload(); // CParticleSystem_vf17 (47DB70)
	virtual int draw(void *screen, void *offset); // CParticleSystem_vf18 (47D480)
	virtual int activate(int invId); // CParticleSystem_vf21 (47DAF0)
	virtual int afterMove(int ms); // CParticleSystem_vf23 (47D960)
};
// ---- end CParticleSystem ----

// ---- CMovingBlock ----
// base CFloatingPlatform, size 0x2C8, vtable 0x4f8bf8, create 0x47dbb0
class CMovingBlock : public CFloatingPlatform {
public:
	virtual int update(int ms); // MovingBlock_update (47E400)
	virtual int debugDraw(void *screen, int offset); // MovingBlock_drawDebug (47E9E0)
	virtual int postLoad(); // CMovingBlock_vf13 (47DCB0)
	virtual int activate(int invId); // MovingBlock_toggle (47EB90)
	virtual int attachBody(int a1); // CMovingBlock_vf22 (47DEE0)
	virtual int afterMove(int ms); // CMovingBlock_vf23 (47E290)
	virtual int onContact(int info); // CMovingBlock_vf24 (47E120)
	virtual int nextItem(); // MovingBlock_nextItem (47E580)
	virtual int createLine(); // nullsub_1 (401A30)
	virtual int removeLine(); // nullsub_1 (401A30)
};
// ---- end CMovingBlock ----

// ---- CScrollBindingZone ----
// base CGameObject, size 0x118, vtable 0x4f8c78, create 0x47ebc0
class CScrollBindingZone : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // ScrollBindingZone_serialize (47ECA0)
	virtual int debugDraw(void *screen, int offset); // ScrollBindingZone_drawDebug (47ED70)
};
// ---- end CScrollBindingZone ----

// ---- CScrollBindingController ----
// base CGameObject, size 0x128, vtable 0x4f8cb8, create 0x47ee70
class CScrollBindingController : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // ScrollBindingController_serialize (47F010)
	virtual int update(int ms); // ScrollBindingController_update (47F2D0)
	virtual int debugDraw(void *screen, int offset); // ScrollBindingController_drawDebug (47F390)
};
// ---- end CScrollBindingController ----

// ---- CSynchItemStore ----
// base CSerializable, size 0x30, vtable 0x4f8d84, create 0x47f6a0
class CSynchItemStore : public CSerializable {
public:
	virtual int serialize(int a1, int a2, int a3); // SynchItemStore_serialize (47F860)
	virtual int resolveItems(); // SynchItemStore_resolveItems (47FB20)
};
// ---- end CSynchItemStore ----

// ---- CSynchronizer ----
// base CGameObject, size 0x128, vtable 0x4f8da0, create 0x47fd80
class CSynchronizer : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // Synchronizer_serialize (47FF20)
	virtual int handleMessage(int cmd, int parId); // Synchronizer_onMessage (480430)
	virtual int update(int ms); // Synchronizer_update (480270)
	virtual int debugDraw(void *screen, int offset); // Synchronizer_drawDebug (480300)
	virtual int postLoad(); // Synchronizer_postLoad (480230)
	virtual int toggle(int flag); // Synchronizer_toggle (480460)
};
// ---- end CSynchronizer ----

// ---- CSynchronizerEx ----
// base CGameObject, size 0x158, vtable 0x4f8df8, create 0x480490
class CSynchronizerEx : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // SynchronizerEx_serialize (480640)
	virtual int handleMessage(int cmd, int parId); // SynchronizerEx_onMessage (480AF0)
	virtual int update(int ms); // SynchronizerEx_update (480B20)
	virtual int debugDraw(void *screen, int offset); // Synchronizer_drawDebug (480300)
	virtual int postLoad(); // SynchronizerEx_postLoad (480900)
	virtual int load(int a1); // Synchronizer_toggle (480460)
};
// ---- end CSynchronizerEx ----

// ---- CFixedJoint ----
// base CGameObject, size 0x118, vtable 0x4f8e50, create 0x480d00
class CFixedJoint : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // FixedJoint_serialize (480DE0)
	virtual int postLoad(); // FixedJoint_postLoad (480E80)
};
// ---- end CFixedJoint ----

// ---- CSliderJoint ----
// base CGameObject, size 0x120, vtable 0x4f8e90, create 0x480f10
class CSliderJoint : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // SliderJoint_serialize (480FF0)
	virtual int postLoad(); // SliderJoint_postLoad (4810D0)
};
// ---- end CSliderJoint ----

// ---- CTransporter ----
// base CPhysicalObject, size 0x240, vtable 0x4f8ed0, create 0x4811c0
class CTransporter : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // Transporter_serialize (481580)
	virtual int handleMessage(int cmd, int parId); // Transporter_onMessage (481EB0)
	virtual int update(int ms); // Transporter_update (481F20)
	virtual int debugDraw(void *screen, int offset); // Transporter_drawDebug (481DB0)
	virtual int postLoad(); // Transporter_postLoad (481B00)
	virtual int clone(); // Transporter_clone (481340)
	virtual int restartSound(); // Transporter_restartSound (481D80)
	virtual int load(); // Transporter_show (482070)
	virtual int unload(); // Transporter_hide (4820D0)
	virtual int draw(void *screen, void *offset); // Transporter_draw (482120)
	virtual int afterMove(int ms); // Transporter_updateBounds (481A40)
};
// ---- end CTransporter ----

// ---- CBatut ----
// base CPhysicalObject, size 0x1E8, vtable 0x4f8f68, create 0x482180
class CBatut : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // Batut_serialize (482310)
	virtual int clone(); // Batut_clone (482240)
	virtual int onContact(int info); // Batut_onContact (4823B0)
};
// ---- end CBatut ----

// ---- CBouncingBullet ----
// base CBullet, size 0x210, vtable 0x4f8fdc, create 0x4824b0
class CBouncingBullet : public CBullet {
public:
	virtual int serialize(int a1, int a2, int a3); // BouncingBullet_serialize (4825E0)
	virtual int update(int ms); // BouncingBullet_update (4829C0)
	virtual int postLoad(); // BouncingBullet_postLoad (4826C0)
	virtual int onContact(int info); // BouncingBullet_onContact (482730)
	virtual int isOutOfRange(); // BouncingBullet_returnFalse (4829F0)
};
// ---- end CBouncingBullet ----

// ---- CBouncingLauncher ----
// base CPhysicalObject, size 0x408, vtable 0x4f9058, create 0x482a00
class CBouncingLauncher : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // BouncingLauncher_serialize (482B80)
	virtual int handleMessage(int cmd, int parId); // CPassiveEnemyBase_vf6 (470E50)
	virtual int update(int ms); // CPassiveEnemyBase_vf8 (470D10)
	virtual int debugDraw(void *screen, int offset); // CPassiveEnemyBase_vf9 (470C90)
	virtual int clone(); // CPassiveEnemyBase_clone (4709E0)
	virtual int activate(int invId); // BouncingLauncher_start (482D60)
	virtual int roleMovement(); // BouncingLauncher_fire (482C60)
};
// ---- end CBouncingLauncher ----

// ---- CMassiveBullet ----
// base CBullet, size 0x208, vtable 0x4f90d0, create 0x482d90
class CMassiveBullet : public CBullet {
public:
	virtual int serialize(int a1, int a2, int a3); // MassiveBullet_serialize (482EB0)
	virtual int handleMessage(int cmd, int parId); // MassiveBullet_onMessage (483380)
	virtual int update(int ms); // MassiveBullet_update (4833B0)
	virtual int postLoad(); // MassiveBullet_postLoad (482F50)
	virtual int attachBody(int a1); // MassiveBullet_attachBody (482F80)
	virtual int afterMove(int ms); // MassiveBullet_updateBounds (483290)
	virtual int onContact(int info); // MassiveBullet_onContact (483030)
	virtual int takeDamage(int damage, int type); // MassiveBullet_hit (483550)
};
// ---- end CMassiveBullet ----

// ---- CMassiveSource ----
// base CPassiveEnemyBase, size 0x410, vtable 0x4f9160, create 0x4835f0
class CMassiveSource : public CPassiveEnemyBase {
public:
	virtual int serialize(int a1, int a2, int a3); // MassiveSource_serialize (483780)
	virtual int handleMessage(int cmd, int parId); // MassiveSource_onMessage (483910)
	virtual int activate(int invId); // MassiveSource_start (483940)
	virtual int fire(); // MassiveSource_fire (483980)
};
// ---- end CMassiveSource ----

// ---- CContactDoor ----
// base CAwDoor, size 0x208, vtable 0x4f91d8, create 0x483b20
class CContactDoor : public CAwDoor {
public:
	virtual int serialize(int a1, int a2, int a3); // ContactDoor_serialize (483C90)
	virtual int handleMessage(int cmd, int parId); // ContactDoor_onMessage (483D00)
	virtual int update(int ms); // ContactDoor_update (483DA0)
	virtual int clone(); // ContactDoor_clone (483BD0)
	virtual int onContact(int info); // ContactDoor_onContact (483D50)
};
// ---- end CContactDoor ----

// ---- CDoorLamp ----
// base CAnimatedObject, size 0x168, vtable 0x4f924c, create 0x483e40
class CDoorLamp : public CAnimatedObject {
public:
	virtual int serialize(int a1, int a2, int a3); // DoorLamp_serialize (483F40)
	virtual int update(int ms); // DoorLamp_update (484130)
	virtual int postLoad(); // DoorLamp_postLoad (484100)
};
// ---- end CDoorLamp ----

// ---- CEater ----
// base CAwContactKiller, size 0x210, vtable 0x4f92a0, create 0x484230
class CEater : public CAwContactKiller {
public:
	virtual int serialize(int a1, int a2, int a3); // Eater_serialize (4843A0)
	virtual int handleMessage(int cmd, int parId); // Eater_onMessage (484780)
	virtual int debugDraw(void *screen, int offset); // Eater_drawDebug (484630)
	virtual int postLoad(); // Eater_postLoad (4844B0)
	virtual int afterMove(int ms); // Eater_updateBounds (484530)
	virtual int onContact(int info); // Eater_onContact (484750)
};
// ---- end CEater ----

// ---- CVolumeBullet ----
// base CBullet, size 0x218, vtable 0x4f9314, create 0x4847c0
class CVolumeBullet : public CBullet {
public:
	virtual int serialize(int a1, int a2, int a3); // VolumeBullet_serialize (484980)
	virtual int update(int ms); // VolumeBullet_update (484D20)
	virtual int debugDraw(void *screen, int offset); // VolumeBullet_drawDebug (484D90)
	virtual int postLoad(); // VolumeBullet_postLoad (484C70)
	virtual int onContact(int info); // VolumeBullet_onContact (484A20)
	virtual int assign(void *src); // VolumeBullet_copyFrom (484930)
};
// ---- end CVolumeBullet ----

// ---- CBubblePlatform ----
// base CLine, size 0x1F8, vtable 0x4f9390, create 0x484fa0
class CBubblePlatform : public CLine {
public:
	virtual int serialize(int a1, int a2, int a3); // BubblePlatform_serialize (4850F0)
	virtual int update(int ms); // BubblePlatform_update (485310)
	virtual int postLoad(); // BubblePlatform_postLoad (4852A0)
	virtual int restartSound(); // BubblePlatform_restartSound (4852F0)
	virtual int attachBody(int a1); // BubblePlatform_attachBody (485200)
};
// ---- end CBubblePlatform ----

// ---- CBubbleSource ----
// base CAnimatedObject, size 0x350, vtable 0x4f9404, create 0x485360
class CBubbleSource : public CAnimatedObject {
public:
	virtual int serialize(int a1, int a2, int a3); // BubbleSource_serialize (4854E0)
	virtual int update(int ms); // BubbleSource_update (485690)
	virtual int debugDraw(void *screen, int offset); // BubbleSource_drawDebug (4857B0)
};
// ---- end CBubbleSource ----

// ---- CSignalLamp ----
// base CAnimatedObject, size 0x150, vtable 0x4f9458, create 0x485840
class CSignalLamp : public CAnimatedObject {
public:
	virtual int serialize(int a1, int a2, int a3); // SignalLamp_serialize (485930)
	virtual int handleMessage(int cmd, int parId); // SignalLamp_onMessage (4859A0)
	virtual int postLoad(); // SignalLamp_postLoad (485A10)
	virtual int toggle(int flag); // SignalLamp_toggle (4859D0)
};
// ---- end CSignalLamp ----

// ---- CSignalLampEx ----
// base CSignalLamp, size 0x150, vtable 0x4f94b0, create 0x485a40
class CSignalLampEx : public CSignalLamp {
public:
	virtual int handleMessage(int cmd, int parId); // SignalLampEx_onMessage (485B00)
};
// ---- end CSignalLampEx ----

// ---- CAwButtonHint ----
// base CAwButton, size 0x268, vtable 0x4f9508, create 0x485b60
class CAwButtonHint : public CAwButton {
public:
	virtual int serialize(int a1, int a2, int a3); // AwButtonHint_serialize (485FB0)
	virtual int handleMessage(int cmd, int parId); // AwButtonHint_onMessage (486230)
	virtual int update(int ms); // AwButtonHint_update (485E30)
	virtual int postLoad(); // AwButtonHint_postLoad (486120)
	virtual int clone(); // AwButtonHint_clone (485C90)
	virtual int activate(int invId); // AwButtonHint_press (4861D0)
};
// ---- end CAwButtonHint ----

// ---- CPoolBeam ----
// base CKillingBeam, size 0x198, vtable 0x4f957c, create 0x4862c0
class CPoolBeam : public CKillingBeam {
public:
	virtual int update(int ms); // nullsub_5 (4516C0)
	virtual int toggle(int flag); // PoolBeam_toggle (4863B0)
};
// ---- end CPoolBeam ----

// ---- CMovingBlockSwitcher ----
// base CGameObject, size 0x140, vtable 0x4f95d4, create 0x4863e0
class CMovingBlockSwitcher : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // MovingBlockSwitcher_serialize (4865B0)
	virtual int handleMessage(int cmd, int parId); // MovingBlockSwitcher_onMessage (486A80)
	virtual int update(int ms); // MovingBlockSwitcher_update (486AD0)
	virtual int postLoad(); // MovingBlockSwitcher_postLoad (486870)
};
// ---- end CMovingBlockSwitcher ----

// ---- CPressPart ----
// base CPhysicalObject, size 0x1F8, vtable 0x4f9614, create 0x486bb0
class CPressPart : public CPhysicalObject {
public:
	virtual int serialize(int a1, int a2, int a3); // PressPart_serialize (486CB0)
	virtual int update(int ms); // PressPart_update (4871A0)
	virtual int attachBody(int a1); // PressPart_attachBody (486E10)
	virtual int onContact(int info); // PressPart_onContact (4870D0)
};
// ---- end CPressPart ----

// ---- CPress ----
// base CGameObject, size 0x138, vtable 0x4f9690, create 0x4871c0
class CPress : public CGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // Press_serialize (4872D0)
	virtual int handleMessage(int cmd, int parId); // Press_onMessage (4874A0)
	virtual int update(int ms); // Press_update (4874E0)
	virtual int postLoad(); // Press_postLoad (487420)
};
// ---- end CPress ----

// ---- CSaveIndicator ----
// base CAnimatedObject, size 0x150, vtable 0x4f96d0, create 0x4876f0
class CSaveIndicator : public CAnimatedObject {
public:
	virtual int serialize(int a1, int a2, int a3); // SaveIndicator_serialize (487850)
	virtual int handleMessage(int cmd, int parId); // SaveIndicator_onMessage (4877D0)
	virtual int postLoad(); // SaveIndicator_postLoad (4878F0)
};
// ---- end CSaveIndicator ----

// ---- CFpsIndicator ----
// base CVisibleObject, size 0x230, vtable 0x4f98e0, create 0x489970
class CFpsIndicator : public CVisibleObject {
public:
	virtual int serialize(int a1, int a2, int a3); // FpsIndicator_serialize (489D60)
	virtual int update(int ms); // FpsIndicator_update (489CB0)
	virtual int debugDraw(void *screen, int offset); // nullsub_12 (489DD0)
	virtual int draw(void *screen, void *offset); // FpsIndicator_draw (489C50)
};
// ---- end CFpsIndicator ----

// ---- CAwInvDisplay ----
// base CVisibleObject, size 0x538, vtable 0x4f992c, create 0x489a00
class CAwInvDisplay : public CVisibleObject {
public:
	virtual int serialize(int a1, int a2, int a3); // AwInvDisplay_serialize (48A320)
	virtual int postLoad(); // AwInvDisplay_postLoad (48A670)
	virtual int unload(); // AwInvDisplay_hide (48A590)
	virtual int draw(void *screen, void *offset); // AwInvDisplay_draw (48A0F0)
	virtual int removeItem(int a1); // AwInvDisplay_removeInvItemById (48A650)
	virtual int addItem(int a1); // AwInvDisplay_addInvItem (48A5F0)
	virtual int getLastItem(); // AwInvDisplay_getLastInvItem (48A630)
	virtual int setHero(int a1); // AwInvDisplay_setHero (489EB0)
};
// ---- end CAwInvDisplay ----

// ---- CAwRecBin ----
// base CAwInvDisplay, size 0x540, vtable 0x4f9988, create 0x489a80
class CAwRecBin : public CAwInvDisplay {
public:
	virtual int serialize(int a1, int a2, int a3); // AwRecBin_serialize (48A860)
	virtual int draw(void *screen, void *offset); // AwRecBin_draw (48A7B0)
	virtual int removeItem(int a1); // AwRecBin_removeItem (48A900)
	virtual int addItem(int a1); // AwRecBin_setItem (48A880)
	virtual int getLastItem(); // AwRecBin_getItem (48A940)
	virtual int setHero(int a1); // nullsub_24 (48A710)
};
// ---- end CAwRecBin ----

// ---- CAwInvCtrl ----
// base CScene, size 0x3D0, vtable 0x4f99e4, create 0x489b20
class CAwInvCtrl : public CScene {
public:
	virtual int serialize(int a1, int a2, int a3); // AwInvCtrl_serialize (48AAC0)
	virtual int handleMessage(int cmd, int parId); // AwInvCtrl_onMessage (48AAE0)
	virtual void updateFrame(int ms); // nullsub_24 (48A710)
	virtual int draw(void *screen); // AwInvCtrl_draw (48ADA0)
	virtual int load(); // j_Scene_enter (48B120)
	virtual int unload(); // j_Scene_vfn21 (48B130)
};
// ---- end CAwInvCtrl ----

// ---- CRepository ----
// base CStaticGameObject, size 0x3C, vtable 0x4f9a50, create 0x48b250
class CRepository : public CStaticGameObject {
public:
	virtual int serialize(int a1, int a2, int a3); // Repository_serialize (48B2E0)
};
// ---- end CRepository ----

// The classes by name (the CRuntimeClass chain of the original)
struct ClassInfo {
	const char *name;
	uint32 size;       // sizeof of the original object
	uint32 createAddr; // CreateObject of the original
	CSerializable *(*create)();
};

const ClassInfo *findClassInfo(const char *name);
CSerializable *createObject(const char *name);
extern const int kClassCount;

} // End of namespace Lostpilots

} // End of namespace NGI

#endif
