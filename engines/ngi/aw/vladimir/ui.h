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

#ifndef NGI_VLADIMIR_UI_H
#define NGI_VLADIMIR_UI_H

#include "common/array.h"
#include "common/str.h"
#include "common/str-array.h"

#include "ngi/aw/lostpilots/classes.h"

// The dialog, hint, controller and command classes of vladimir.exe on the layer

namespace NGI {

namespace Vladimir {

// the rows of g_classInfosDialogs: the registry searches them before the lostpilots table
enum {
	kClassAwDlgLabel,
	kClassKeyLabel,
	kClassAwDlgAniButton,
	kClassAwDlgMain,
	kClassDlgCreditsMenu,
	kClassDelayDialog,
	kClassHintPicture,
	kClassSheduledCommand,
	kClassZController,
	kDialogClassCount
};

extern const Lostpilots::ClassInfo g_classInfosDialogs[kDialogClassCount];

// base CAwDlgItem, size 376, vtable 50F580, create 44EA70 (the lostpilots label draws the name)
class CAwDlgLabel : public Lostpilots::CAwDlgLabel {
public:
	Common::StringArray _strings; // m_arStrings (+352)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override; // CAwDlgLabel_vf5 (44EBE0)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset) override; // CAwDlgLabel_vf16 (44ED00)
};

// base CAwDlgLabel, size 384, vtable 50D6AC, create 402180
class CKeyLabel : public CAwDlgLabel {
public:
	int _keyNum = 0; // m_nKeyNum (+376)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override; // CKeyLabel_vf5 (4024C0)
	virtual int postLoad() override; // CKeyLabel_vf14 (402380)
};

// base CAwDialog, size 992, vtable 50F310, create 44D730
class CAwDlgMain : public Lostpilots::CAwDialog {
public:
	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int onResult() override; // CAwDlgMain_vf25 (44D7F0)
};

// base CAwDlgButton, size 440, vtable 50F460, create 44E3E0
class CAwDlgAniButton : public Lostpilots::CAwDlgButton {
public:
	AniObject *_ani = nullptr; // +432

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset) override; // CAwDlgAniButton_vf16 (44E4C0)
	virtual int hitTest(int x, int y) override; // CAwDlgAniButton_vf13 (44E560)
	virtual int load() override; // CAwDlgAniButton_vf17 (44E5F0)
	virtual int unload() override; // CAwDlgAniButton_vf18 (44E660)

	// CAwDlgAniButton_setAniPos (44E5C0)
	void setAniPos(const Lostpilots::WinPoint &pos);
};

// base CAwDialog, size 1000, vtable 50F878, create 450520
class CDlgCreditsMenu : public Lostpilots::CDlgCreditsMenu {
public:
	int _idBack = 421; // +992, Dialog01

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int postLoad() override; // CDlgCreditsMenu_vf14 (450640)
	virtual int onResult() override; // CDlgCreditsMenu_vf25 (450670)
};

// base CAwDialog, size 1008, vtable 50F944, create 450AE0
class CDelayDialog : public Lostpilots::CAwDialog {
public:
	Lostpilots::CAwModalObject *_scene = nullptr; // +992, set by CVladimirScene
	int _maxDelay = 0; // m_nMaxDelay (+996)
	int _elapsed = 0; // +1000

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override; // CDelayDialog_vf5 (450BC0)
	virtual int update(int dt) override; // CDelayDialog_vf9 (450C60)
	virtual int draw(void *screen) override; // CDelayDialog_vf19 (450C30)
};

// base CAwPicture, size 360, vtable 50E6D8, create 41AE90
class CHintPicture : public Lostpilots::CAwPicture {
public:
	int _startDelay = 0; // m_nStartDelay (+336)
	int _putDelay = 0; // m_nPutDelay (+340)
	int _timer = 0; // +344
	int _blinkingNum = 0; // m_nBlinkingNum (+348)
	int _visible = 0; // +352

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override; // CHintPicture_vf5 (41B030)
	virtual int update(int dt) override; // CHintPicture_vf9 (41AF90)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset) override; // CHintPicture_vf16 (41B120)
};

// base CGameObject, size 320, vtable 51303C, create 4A0700
class CZController : public Lostpilots::CGameObject {
public:
	Common::Array<int> _idBasicObjs; // m_aIdBasicObjs (+272)
	Common::Array<Lostpilots::CGameObject *> _objects; // the objects of the ids (+292)
	Lostpilots::CScene *_scene = nullptr; // +312

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override; // CZController_serialize (4A0870)
	virtual int update(int dt) override; // CZController_update (4A0D10)
	virtual int postLoad() override; // CZController_postLoad (4A0B20)
};

// base CSerializable, size 80, vtable 512FB0, create 49ED10
class CSheduledCommand : public Lostpilots::CSerializable {
public:
	Command _command; // m_Command (+4)
	int _stateToSend = 0; // m_nStateToSend (+76)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override; // CSheduledCommand_serialize (49EE80)

	// CSheduledCommand_post (49EF50)
	void post();
};

// menu_openDialog01 (41CFA0): the main menu overlay; menu_openHelpDialog (41CFC0): help page 1
void menu_openDialog01();
void menu_openHelpDialog();

// drawTextGameFont (460620): the text with the game font of the project
void drawTextGameFont(const char *text, int x, int y);

// picture_isPixelOpaque (460670): the pixel of an animation at the point is not transparent
bool picture_isPixelOpaque(AniObject *ani, int x, int y);

// CAwPicture_assign (4669F0): assigns a picture (the texture and the tiles are not copied)
void CAwPicture_assign(Lostpilots::CAwPicture *dest, const Lostpilots::CAwPicture &src);

// Functions of the other classes that the dialogs call
// project_enterScene (462A70): the scene id, flag 1 stacks it on the modal list
// void project_enterScene(int id, int flag);
// CVladimirScene_getLayer (4A04B0): 0 to 2 by the object bottom and the ground, -1 none
// int CVladimirScene_getLayer(Lostpilots::CScene *scene, Lostpilots::CGameObject *obj);
// Repository_createAniObject (4A1DD0): noWrap is the third argument (repository.h)
AniObject *repositoryCreateAniObject(Lostpilots::CRepository *repo, int id, int noWrap);

} // End of namespace Vladimir

} // End of namespace NGI

#endif
