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

#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

template<class T>
static CSerializable *make() {
	return new T();
}

const ClassInfo g_classInfos[] = {
	{ "CSerializable", 0x4, 0x450930, &make<CSerializable>, nullptr },
	{ "CInputController", 0x18, 0x45c6b0, &make<CInputController>, "CSerializable" },
	{ "CStaticGameObject", 0x14, 0x450ad0, &make<CStaticGameObject>, "CSerializable" },
	{ "CFloatPoint", 0x20, 0x452410, &make<CFloatPoint>, "CSerializable" },
	{ "CFloatRect", 0x28, 0x452a20, &make<CFloatRect>, "CSerializable" },
	{ "CRegion", 0xF0, 0x4509b0, &make<CRegion>, "CSerializable" },
	{ "CGameObject", 0x110, 0x450be0, &make<CGameObject>, "CStaticGameObject" },
	{ "CAwModalObject", 0x110, 0x448460, &make<CAwModalObject>, "CGameObject" },
	{ "CMoviePlayer", 0x160, 0x487d40, &make<CMoviePlayer>, "CAwModalObject" },
	{ "CScene", 0x3B0, 0x4485d0, &make<CScene>, "CAwModalObject" },
	{ "CAwDialog", 0x3E0, 0x4447a0, &make<CAwDialog>, "CScene" },
	{ "CDlgLoadMenu", 0x3E0, 0x4010f0, &make<CDlgLoadMenu>, "CAwDialog" },
	{ "CDefineKeysDialog", 0x400, 0x401420, &make<CDefineKeysDialog>, "CAwDialog" },
	{ "CAwMultiLineMessage", 0x408, 0x446e40, &make<CAwMultiLineMessage>, "CAwDialog" },
	{ "CNewKeyDialog", 0x408, 0x401c70, &make<CNewKeyDialog>, "CAwMultiLineMessage" },
	{ "CVisibleObject", 0x118, 0x450c60, &make<CVisibleObject>, "CGameObject" },
	{ "CAwPicture", 0x150, 0x45d570, &make<CAwPicture>, "CVisibleObject" },
	{ "CAwDlgItem", 0x158, 0x445a90, &make<CAwDlgItem>, "CAwPicture" },
	{ "CAwDlgButton", 0x1A8, 0x445be0, &make<CAwDlgButton>, "CAwDlgItem" },
	{ "CKeyButton", 0x1A8, 0x401f70, &make<CKeyButton>, "CAwDlgButton" },
	{ "CAnimatedObject", 0x148, 0x461430, &make<CAnimatedObject>, "CVisibleObject" },
	{ "CPhysicalObject", 0x1D8, 0x4533a0, &make<CPhysicalObject>, "CAnimatedObject" },
	{ "CLine", 0x1E0, 0x454c80, &make<CLine>, "CPhysicalObject" },
	{ "CSlugaLine", 0x200, 0x402310, &make<CSlugaLine>, "CLine" },
	{ "CBullet", 0x200, 0x46fff0, &make<CBullet>, "CPhysicalObject" },
	{ "CShefBullet", 0x200, 0x4027e0, &make<CShefBullet>, "CBullet" },
	{ "CCharacter", 0x270, 0x4635a0, &make<CCharacter>, "CPhysicalObject" },
	{ "CHero", 0x400, 0x4658d0, &make<CHero>, "CCharacter" },
	{ "CHeroShef", 0x808, 0x4029b0, &make<CHeroShef>, "CHero" },
	{ "CHeroSluga", 0x6F8, 0x403380, &make<CHeroSluga>, "CHero" },
	{ "CHeroKollega", 0x418, 0x404310, &make<CHeroKollega>, "CHero" },
	{ "CLoc1Guard", 0x6A0, 0x405570, &make<CLoc1Guard>, "CShooterEnemy" },
	{ "CChasingEnemy", 0x2E8, 0x46b520, &make<CChasingEnemy>, "CCharacter" },
	{ "CLoc1Rat", 0x2F0, 0x4059d0, &make<CLoc1Rat>, "CChasingEnemy" },
	{ "CFixedBeam", 0x1F0, 0x4064b0, &make<CFixedBeam>, "CPhysicalObject" },
	{ "CAwWeight", 0x1E0, 0x472fd0, &make<CAwWeight>, "CPhysicalObject" },
	{ "CLoc1Weight", 0x1E0, 0x406940, &make<CLoc1Weight>, "CAwWeight" },
	{ "CLoc1Intro", 0x180, 0x406ae0, &make<CLoc1Intro>, "CAnimatedObject" },
	{ "CLoc2GravityBullet", 0x200, 0x407110, &make<CLoc2GravityBullet>, "CBullet" },
	{ "CShooterEnemy", 0x2A0, 0x46a710, &make<CShooterEnemy>, "CCharacter" },
	{ "CLoc2Nean", 0x6A0, 0x407390, &make<CLoc2Nean>, "CShooterEnemy" },
	{ "CLoc2Knight", 0x2E8, 0x407910, &make<CLoc2Knight>, "CChasingEnemy" },
	{ "CLoc2Mummy", 0x300, 0x407af0, &make<CLoc2Mummy>, "CChasingEnemy" },
	{ "CLoc2Brick", 0x1E8, 0x4084c0, &make<CLoc2Brick>, "CPhysicalObject" },
	{ "CFloatingPlatform", 0x228, 0x46e030, &make<CFloatingPlatform>, "CPhysicalObject" },
	{ "CLoc2Floating", 0x238, 0x408920, &make<CLoc2Floating>, "CFloatingPlatform" },
	{ "CLoc2Water", 0x150, 0x408b10, &make<CLoc2Water>, "CAnimatedObject" },
	{ "CLoc3Sniper", 0x6A8, 0x408e20, &make<CLoc3Sniper>, "CShooterEnemy" },
	{ "CLoc3Bomb", 0x200, 0x409a70, &make<CLoc3Bomb>, "CPhysicalObject" },
	{ "CLoc3Bomber", 0x420, 0x40a850, &make<CLoc3Bomber>, "CPhysicalObject" },
	{ "CAwDoor", 0x200, 0x4713d0, &make<CAwDoor>, "CPhysicalObject" },
	{ "CLoc3Door", 0x290, 0x40be30, &make<CLoc3Door>, "CAwDoor" },
	{ "CAwButton", 0x248, 0x46f1a0, &make<CAwButton>, "CPhysicalObject" },
	{ "CLoc3CycledButton", 0x248, 0x40c220, &make<CLoc3CycledButton>, "CAwButton" },
	{ "CLoc3DoubleButton", 0x248, 0x40c470, &make<CLoc3DoubleButton>, "CLoc3CycledButton" },
	{ "CLoc3Robot", 0x2E8, 0x40c720, &make<CLoc3Robot>, "CChasingEnemy" },
	{ "CLoc3SignalLamp", 0x1E0, 0x40cee0, &make<CLoc3SignalLamp>, "CPhysicalObject" },
	{ "CLoc4Sniper", 0x6A0, 0x40d110, &make<CLoc4Sniper>, "CShooterEnemy" },
	{ "CLoc4Doberman", 0x2F0, 0x40dd50, &make<CLoc4Doberman>, "CChasingEnemy" },
	{ "CLoc4BlockDestructor", 0x1E0, 0x40eac0, &make<CLoc4BlockDestructor>, "CPhysicalObject" },
	{ "CLoc4Prisoner", 0x448, 0x40edf0, &make<CLoc4Prisoner>, "CChasingEnemy" },
	{ "CDestructableObject", 0x1E8, 0x47f3d0, &make<CDestructableObject>, "CPhysicalObject" },
	{ "CLoc4DestructableBase", 0x200, 0x40f9e0, &make<CLoc4DestructableBase>, "CDestructableObject" },
	{ "CLoc4Destructable", 0x248, 0x4100a0, &make<CLoc4Destructable>, "CLoc4DestructableBase" },
	{ "CLoc4VisCntrl", 0x138, 0x4102f0, &make<CLoc4VisCntrl>, "CGameObject" },
	{ "CLoc5Rocketer", 0xAD0, 0x410a90, &make<CLoc5Rocketer>, "CLoc4Sniper" },
	{ "CLoc5Sceleton", 0x2E8, 0x411100, &make<CLoc5Sceleton>, "CChasingEnemy" },
	{ "CLoc5Jumper", 0x2F0, 0x4112a0, &make<CLoc5Jumper>, "CLoc4Doberman" },
	{ "CLoc5DelaySwitch", 0x168, 0x411390, &make<CLoc5DelaySwitch>, "CGameObject" },
	{ "CLoc5TetrisController", 0x140, 0x411700, &make<CLoc5TetrisController>, "CGameObject" },
	{ "CLoc5PairedShooterController", 0x120, 0x411f90, &make<CLoc5PairedShooterController>, "CGameObject" },
	{ "CHeroTrigger", 0x170, 0x471f20, &make<CHeroTrigger>, "CGameObject" },
	{ "CDialogTrigger", 0x198, 0x4724e0, &make<CDialogTrigger>, "CHeroTrigger" },
	{ "CLoc5FinalTrigger", 0x1A0, 0x412280, &make<CLoc5FinalTrigger>, "CDialogTrigger" },
	{ "CJumpDebugger", 0x138, 0x4140c0, &make<CJumpDebugger>, "CVisibleObject" },
	{ "CLoc4MovingBlockDebugger", 0x118, 0x4146f0, &make<CLoc4MovingBlockDebugger>, "CGameObject" },
	{ "CLoopsDebugger", 0x5F0, 0x414910, &make<CLoopsDebugger>, "CPhysicalObject" },
	{ "CAwDlgYesNoParams", 0x14, 0x445450, &make<CAwDlgYesNoParams>, "CSerializable" },
	{ "CAwDlgYesNo", 0x3F8, 0x445660, &make<CAwDlgYesNo>, "CAwDialog" },
	{ "CAwDebugButton", 0x1A8, 0x446000, &make<CAwDebugButton>, "CAwDlgButton" },
	{ "CAwDlgButtonYesNo", 0x1C0, 0x4461d0, &make<CAwDlgButtonYesNo>, "CAwDlgButton" },
	{ "CAwDlgLabel", 0x158, 0x4463f0, &make<CAwDlgLabel>, "CAwDlgItem" },
	{ "CAwDlgMessage", 0x3F0, 0x4464f0, &make<CAwDlgMessage>, "CAwDialog" },
	{ "CAwDlgSlider", 0x1C8, 0x446890, &make<CAwDlgSlider>, "CAwDlgButton" },
	{ "CAwDlgRestartQuerry", 0x408, 0x447110, &make<CAwDlgRestartQuerry>, "CAwMultiLineMessage" },
	{ "CAwDlgRestart", 0x458, 0x447570, &make<CAwDlgRestart>, "CAwMultiLineMessage" },
	{ "CAwDlgRestartEnd", 0x458, 0x4479d0, &make<CAwDlgRestartEnd>, "CAwDlgRestart" },
	{ "CDlgCreditsMenu", 0x3E0, 0x447c30, &make<CDlgCreditsMenu>, "CAwDialog" },
	{ "CCredits", 0x188, 0x447d50, &make<CCredits>, "CAwDlgItem" },
	{ "CHintScreen", 0x140, 0x44eba0, &make<CHintScreen>, "CAwModalObject" },
	{ "CLogo", 0x120, 0x44ff60, &make<CLogo>, "CAwModalObject" },
	{ "CMessageParam", 0x8, 0x450a40, &make<CMessageParam>, "CSerializable" },
	{ "CMessage", 0x28, 0x450b50, &make<CMessage>, "CStaticGameObject" },
	{ "CPhysObjState", 0x78, 0x452ec0, &make<CPhysObjState>, "CSerializable" },
	{ "CCursorFollower", 0x1E8, 0x454840, &make<CCursorFollower>, "CPhysicalObject" },
	{ "CLadder", 0x118, 0x454b00, &make<CLadder>, "CVisibleObject" },
	{ "CScrollBinder", 0x198, 0x455360, &make<CScrollBinder>, "CGameObject" },
	{ "CComposite", 0x1F0, 0x456070, &make<CComposite>, "CPhysicalObject" },
	{ "CSceneContainer", 0x24, 0x456a00, &make<CSceneContainer>, "CStaticGameObject" },
	{ "CPlayerData", 0x10, 0x456c20, &make<CPlayerData>, "CSerializable" },
	{ "CHelperGraphicIds", 0x20, 0x456f70, &make<CHelperGraphicIds>, "CSerializable" },
	{ "CProject", 0x280, 0x456a90, &make<CProject>, "CSerializable" },
	{ "CAwInvItem", 0x34, 0x45a3e0, &make<CAwInvItem>, "CStaticGameObject" },
	{ "CAwInvStock", 0x18, 0x45a980, &make<CAwInvStock>, "CSerializable" },
	{ "CAwPickable", 0x178, 0x45ae40, &make<CAwPickable>, "CAwPicture" },
	{ "CAwAniPickable", 0x2C8, 0x45b4c0, &make<CAwAniPickable>, "CAwPickable" },
	{ "CPassage", 0x14, 0x45b9a0, &make<CPassage>, "CSerializable" },
	{ "CKeyToMessage", 0x10, 0x45c390, &make<CKeyToMessage>, "CSerializable" },
	{ "CAwDynamicDxPicture", 0x148, 0x45e590, &make<CAwDynamicDxPicture>, "CVisibleObject" },
	{ "CDxPhase", 0x38, 0x45ee00, &make<CDxPhase>, "CSerializable" },
	{ "CDxMovement", 0x34, 0x45f720, &make<CDxMovement>, "CSerializable" },
	{ "CMovingPicture", 0x178, 0x45fec0, &make<CMovingPicture>, "CAwPicture" },
	{ "CBeam", 0x140, 0x4602b0, &make<CBeam>, "CVisibleObject" },
	{ "CBlinkingPicture", 0x158, 0x460cc0, &make<CBlinkingPicture>, "CBeam" },
	{ "CFader", 0x158, 0x4611d0, &make<CFader>, "CAwDynamicDxPicture" },
	{ "CDxAnimatedObject", 0x150, 0x4620e0, &make<CDxAnimatedObject>, "CVisibleObject" },
	{ "CMovingAni", 0x168, 0x462550, &make<CMovingAni>, "CAnimatedObject" },
	{ "CFish", 0x190, 0x462970, &make<CFish>, "CMovingAni" },
	{ "CPathItem", 0x1F8, 0x4694b0, &make<CPathItem>, "CPhysicalObject" },
	{ "CMovementId", 0xC, 0x4699f0, &make<CMovementId>, "CSerializable" },
	{ "CWalkerEnemy", 0x290, 0x469b90, &make<CWalkerEnemy>, "CCharacter" },
	{ "CSearchRect", 0x30, 0x46d170, &make<CSearchRect>, "CFloatRect" },
	{ "CSearchRects", 0x1C, 0x46d4a0, &make<CSearchRects>, "CSerializable" },
	{ "CDialogSequence", 0x24, 0x46da90, &make<CDialogSequence>, "CSerializable" },
	{ "CActiveZone", 0x1E0, 0x46fca0, &make<CActiveZone>, "CPhysicalObject" },
	{ "CPassiveEnemyBase", 0x1F8, 0x4708f0, &make<CPassiveEnemyBase>, "CPhysicalObject" },
	{ "CPassiveEnemy", 0x3F8, 0x470f10, &make<CPassiveEnemy>, "CPassiveEnemyBase" },
	{ "CAwDelayDoor", 0x210, 0x471910, &make<CAwDelayDoor>, "CAwDoor" },
	{ "CProximityTrigger", 0x168, 0x471bc0, &make<CProximityTrigger>, "CGameObject" },
	{ "CSpawner", 0x128, 0x472800, &make<CSpawner>, "CGameObject" },
	{ "CAwContactKiller", 0x1F0, 0x472cf0, &make<CAwContactKiller>, "CPhysicalObject" },
	{ "CAwBalance", 0x4E0, 0x473290, &make<CAwBalance>, "CPhysicalObject" },
	{ "CAwBridge", 0x250, 0x4748d0, &make<CAwBridge>, "CAwButton" },
	{ "CAwCylinderKiller", 0x1F0, 0x474af0, &make<CAwCylinderKiller>, "CAwContactKiller" },
	{ "CSwPool", 0x3D8, 0x474fa0, &make<CSwPool>, "CPhysicalObject" },
	{ "CPump", 0x208, 0x476640, &make<CPump>, "CPhysicalObject" },
	{ "CPumpEx", 0x238, 0x476f80, &make<CPumpEx>, "CPump" },
	{ "CLift", 0x228, 0x477950, &make<CLift>, "CPhysicalObject" },
	{ "CControlledLift", 0x228, 0x4789c0, &make<CControlledLift>, "CLift" },
	{ "CAutoLift", 0x228, 0x478b30, &make<CAutoLift>, "CLift" },
	{ "CAutoReturnedLift", 0x230, 0x478dc0, &make<CAutoReturnedLift>, "CLift" },
	{ "CEmptyReturnedLift", 0x228, 0x479020, &make<CEmptyReturnedLift>, "CLift" },
	{ "CWaitedLift", 0x228, 0x479190, &make<CWaitedLift>, "CLift" },
	{ "CKillingBeam", 0x198, 0x4793b0, &make<CKillingBeam>, "CBeam" },
	{ "CSignalBeam", 0x170, 0x47a640, &make<CSignalBeam>, "CBeam" },
	{ "CReflectorState", 0x24, 0x47b1e0, &make<CReflectorState>, "CSerializable" },
	{ "CBeamReflector", 0x218, 0x47b5d0, &make<CBeamReflector>, "CPhysicalObject" },
	{ "CBeamDetector", 0x270, 0x47c0a0, &make<CBeamDetector>, "CPhysicalObject" },
	{ "CBeamDetectorEx", 0x300, 0x47c590, &make<CBeamDetectorEx>, "CBeamDetector" },
	{ "CParticle", 0x180, 0x47ca50, &make<CParticle>, "CVisibleObject" },
	{ "CParticleSystem", 0x380, 0x47d170, &make<CParticleSystem>, "CPhysicalObject" },
	{ "CMovingBlock", 0x2C8, 0x47dbb0, &make<CMovingBlock>, "CFloatingPlatform" },
	{ "CScrollBindingZone", 0x118, 0x47ebc0, &make<CScrollBindingZone>, "CGameObject" },
	{ "CScrollBindingController", 0x128, 0x47ee70, &make<CScrollBindingController>, "CGameObject" },
	{ "CSynchItemStore", 0x30, 0x47f6a0, &make<CSynchItemStore>, "CSerializable" },
	{ "CSynchronizer", 0x128, 0x47fd80, &make<CSynchronizer>, "CGameObject" },
	{ "CSynchronizerEx", 0x158, 0x480490, &make<CSynchronizerEx>, "CSynchronizer" },
	{ "CFixedJoint", 0x118, 0x480d00, &make<CFixedJoint>, "CGameObject" },
	{ "CSliderJoint", 0x120, 0x480f10, &make<CSliderJoint>, "CGameObject" },
	{ "CTransporter", 0x240, 0x4811c0, &make<CTransporter>, "CPhysicalObject" },
	{ "CBatut", 0x1E8, 0x482180, &make<CBatut>, "CPhysicalObject" },
	{ "CBouncingBullet", 0x210, 0x4824b0, &make<CBouncingBullet>, "CBullet" },
	{ "CBouncingLauncher", 0x408, 0x482a00, &make<CBouncingLauncher>, "CPhysicalObject" },
	{ "CMassiveBullet", 0x208, 0x482d90, &make<CMassiveBullet>, "CBullet" },
	{ "CMassiveSource", 0x410, 0x4835f0, &make<CMassiveSource>, "CPassiveEnemyBase" },
	{ "CContactDoor", 0x208, 0x483b20, &make<CContactDoor>, "CAwDoor" },
	{ "CDoorLamp", 0x168, 0x483e40, &make<CDoorLamp>, "CAnimatedObject" },
	{ "CEater", 0x210, 0x484230, &make<CEater>, "CAwContactKiller" },
	{ "CVolumeBullet", 0x218, 0x4847c0, &make<CVolumeBullet>, "CBullet" },
	{ "CBubblePlatform", 0x1F8, 0x484fa0, &make<CBubblePlatform>, "CLine" },
	{ "CBubbleSource", 0x350, 0x485360, &make<CBubbleSource>, "CAnimatedObject" },
	{ "CSignalLamp", 0x150, 0x485840, &make<CSignalLamp>, "CAnimatedObject" },
	{ "CSignalLampEx", 0x150, 0x485a40, &make<CSignalLampEx>, "CSignalLamp" },
	{ "CAwButtonHint", 0x268, 0x485b60, &make<CAwButtonHint>, "CAwButton" },
	{ "CPoolBeam", 0x198, 0x4862c0, &make<CPoolBeam>, "CKillingBeam" },
	{ "CMovingBlockSwitcher", 0x140, 0x4863e0, &make<CMovingBlockSwitcher>, "CGameObject" },
	{ "CPressPart", 0x1F8, 0x486bb0, &make<CPressPart>, "CPhysicalObject" },
	{ "CPress", 0x138, 0x4871c0, &make<CPress>, "CGameObject" },
	{ "CSaveIndicator", 0x150, 0x4876f0, &make<CSaveIndicator>, "CAnimatedObject" },
	{ "CFpsIndicator", 0x230, 0x489970, &make<CFpsIndicator>, "CVisibleObject" },
	{ "CAwInvDisplay", 0x538, 0x489a00, &make<CAwInvDisplay>, "CVisibleObject" },
	{ "CAwRecBin", 0x540, 0x489a80, &make<CAwRecBin>, "CAwInvDisplay" },
	{ "CAwInvCtrl", 0x3D0, 0x489b20, &make<CAwInvCtrl>, "CScene" },
	{ "CRepository", 0x3C, 0x48b250, &make<CRepository>, "CStaticGameObject" },
};

const int kClassCount = ARRAYSIZE(g_classInfos);

const ClassInfo *g_extraClassInfos = nullptr;
int g_extraClassCount = 0;

const ClassInfo *findClassInfo(const char *name) {
	for (int i = 0; i < g_extraClassCount; i++) {
		if (!strcmp(g_extraClassInfos[i].name, name))
			return &g_extraClassInfos[i];
	}

	for (int i = 0; i < kClassCount; i++) {
		if (!strcmp(g_classInfos[i].name, name))
			return &g_classInfos[i];
	}

	return nullptr;
}

// MFC GetRuntimeClass of every class (vtable slot 0)
const ClassInfo *CSerializable::getRuntimeClass() const {
	return &g_classInfos[0];
}

const ClassInfo *CInputController::getRuntimeClass() const {
	return &g_classInfos[1];
}

const ClassInfo *CStaticGameObject::getRuntimeClass() const {
	return &g_classInfos[2];
}

const ClassInfo *CFloatPoint::getRuntimeClass() const {
	return &g_classInfos[3];
}

const ClassInfo *CFloatRect::getRuntimeClass() const {
	return &g_classInfos[4];
}

const ClassInfo *CRegion::getRuntimeClass() const {
	return &g_classInfos[5];
}

const ClassInfo *CGameObject::getRuntimeClass() const {
	return &g_classInfos[6];
}

const ClassInfo *CAwModalObject::getRuntimeClass() const {
	return &g_classInfos[7];
}

const ClassInfo *CMoviePlayer::getRuntimeClass() const {
	return &g_classInfos[8];
}

const ClassInfo *CScene::getRuntimeClass() const {
	return &g_classInfos[9];
}

const ClassInfo *CAwDialog::getRuntimeClass() const {
	return &g_classInfos[10];
}

const ClassInfo *CDlgLoadMenu::getRuntimeClass() const {
	return &g_classInfos[11];
}

const ClassInfo *CDefineKeysDialog::getRuntimeClass() const {
	return &g_classInfos[12];
}

const ClassInfo *CAwMultiLineMessage::getRuntimeClass() const {
	return &g_classInfos[13];
}

const ClassInfo *CNewKeyDialog::getRuntimeClass() const {
	return &g_classInfos[14];
}

const ClassInfo *CVisibleObject::getRuntimeClass() const {
	return &g_classInfos[15];
}

const ClassInfo *CAwPicture::getRuntimeClass() const {
	return &g_classInfos[16];
}

const ClassInfo *CAwDlgItem::getRuntimeClass() const {
	return &g_classInfos[17];
}

const ClassInfo *CAwDlgButton::getRuntimeClass() const {
	return &g_classInfos[18];
}

const ClassInfo *CKeyButton::getRuntimeClass() const {
	return &g_classInfos[19];
}

const ClassInfo *CAnimatedObject::getRuntimeClass() const {
	return &g_classInfos[20];
}

const ClassInfo *CPhysicalObject::getRuntimeClass() const {
	return &g_classInfos[21];
}

const ClassInfo *CLine::getRuntimeClass() const {
	return &g_classInfos[22];
}

const ClassInfo *CSlugaLine::getRuntimeClass() const {
	return &g_classInfos[23];
}

const ClassInfo *CBullet::getRuntimeClass() const {
	return &g_classInfos[24];
}

const ClassInfo *CShefBullet::getRuntimeClass() const {
	return &g_classInfos[25];
}

const ClassInfo *CCharacter::getRuntimeClass() const {
	return &g_classInfos[26];
}

const ClassInfo *CHero::getRuntimeClass() const {
	return &g_classInfos[27];
}

const ClassInfo *CHeroShef::getRuntimeClass() const {
	return &g_classInfos[28];
}

const ClassInfo *CHeroSluga::getRuntimeClass() const {
	return &g_classInfos[29];
}

const ClassInfo *CHeroKollega::getRuntimeClass() const {
	return &g_classInfos[30];
}

const ClassInfo *CLoc1Guard::getRuntimeClass() const {
	return &g_classInfos[31];
}

const ClassInfo *CChasingEnemy::getRuntimeClass() const {
	return &g_classInfos[32];
}

const ClassInfo *CLoc1Rat::getRuntimeClass() const {
	return &g_classInfos[33];
}

const ClassInfo *CFixedBeam::getRuntimeClass() const {
	return &g_classInfos[34];
}

const ClassInfo *CAwWeight::getRuntimeClass() const {
	return &g_classInfos[35];
}

const ClassInfo *CLoc1Weight::getRuntimeClass() const {
	return &g_classInfos[36];
}

const ClassInfo *CLoc1Intro::getRuntimeClass() const {
	return &g_classInfos[37];
}

const ClassInfo *CLoc2GravityBullet::getRuntimeClass() const {
	return &g_classInfos[38];
}

const ClassInfo *CShooterEnemy::getRuntimeClass() const {
	return &g_classInfos[39];
}

const ClassInfo *CLoc2Nean::getRuntimeClass() const {
	return &g_classInfos[40];
}

const ClassInfo *CLoc2Knight::getRuntimeClass() const {
	return &g_classInfos[41];
}

const ClassInfo *CLoc2Mummy::getRuntimeClass() const {
	return &g_classInfos[42];
}

const ClassInfo *CLoc2Brick::getRuntimeClass() const {
	return &g_classInfos[43];
}

const ClassInfo *CFloatingPlatform::getRuntimeClass() const {
	return &g_classInfos[44];
}

const ClassInfo *CLoc2Floating::getRuntimeClass() const {
	return &g_classInfos[45];
}

const ClassInfo *CLoc2Water::getRuntimeClass() const {
	return &g_classInfos[46];
}

const ClassInfo *CLoc3Sniper::getRuntimeClass() const {
	return &g_classInfos[47];
}

const ClassInfo *CLoc3Bomb::getRuntimeClass() const {
	return &g_classInfos[48];
}

const ClassInfo *CLoc3Bomber::getRuntimeClass() const {
	return &g_classInfos[49];
}

const ClassInfo *CAwDoor::getRuntimeClass() const {
	return &g_classInfos[50];
}

const ClassInfo *CLoc3Door::getRuntimeClass() const {
	return &g_classInfos[51];
}

const ClassInfo *CAwButton::getRuntimeClass() const {
	return &g_classInfos[52];
}

const ClassInfo *CLoc3CycledButton::getRuntimeClass() const {
	return &g_classInfos[53];
}

const ClassInfo *CLoc3DoubleButton::getRuntimeClass() const {
	return &g_classInfos[54];
}

const ClassInfo *CLoc3Robot::getRuntimeClass() const {
	return &g_classInfos[55];
}

const ClassInfo *CLoc3SignalLamp::getRuntimeClass() const {
	return &g_classInfos[56];
}

const ClassInfo *CLoc4Sniper::getRuntimeClass() const {
	return &g_classInfos[57];
}

const ClassInfo *CLoc4Doberman::getRuntimeClass() const {
	return &g_classInfos[58];
}

const ClassInfo *CLoc4BlockDestructor::getRuntimeClass() const {
	return &g_classInfos[59];
}

const ClassInfo *CLoc4Prisoner::getRuntimeClass() const {
	return &g_classInfos[60];
}

const ClassInfo *CDestructableObject::getRuntimeClass() const {
	return &g_classInfos[61];
}

const ClassInfo *CLoc4DestructableBase::getRuntimeClass() const {
	return &g_classInfos[62];
}

const ClassInfo *CLoc4Destructable::getRuntimeClass() const {
	return &g_classInfos[63];
}

const ClassInfo *CLoc4VisCntrl::getRuntimeClass() const {
	return &g_classInfos[64];
}

const ClassInfo *CLoc5Rocketer::getRuntimeClass() const {
	return &g_classInfos[65];
}

const ClassInfo *CLoc5Sceleton::getRuntimeClass() const {
	return &g_classInfos[66];
}

const ClassInfo *CLoc5Jumper::getRuntimeClass() const {
	return &g_classInfos[67];
}

const ClassInfo *CLoc5DelaySwitch::getRuntimeClass() const {
	return &g_classInfos[68];
}

const ClassInfo *CLoc5TetrisController::getRuntimeClass() const {
	return &g_classInfos[69];
}

const ClassInfo *CLoc5PairedShooterController::getRuntimeClass() const {
	return &g_classInfos[70];
}

const ClassInfo *CHeroTrigger::getRuntimeClass() const {
	return &g_classInfos[71];
}

const ClassInfo *CDialogTrigger::getRuntimeClass() const {
	return &g_classInfos[72];
}

const ClassInfo *CLoc5FinalTrigger::getRuntimeClass() const {
	return &g_classInfos[73];
}

const ClassInfo *CJumpDebugger::getRuntimeClass() const {
	return &g_classInfos[74];
}

const ClassInfo *CLoc4MovingBlockDebugger::getRuntimeClass() const {
	return &g_classInfos[75];
}

const ClassInfo *CLoopsDebugger::getRuntimeClass() const {
	return &g_classInfos[76];
}

const ClassInfo *CAwDlgYesNoParams::getRuntimeClass() const {
	return &g_classInfos[77];
}

const ClassInfo *CAwDlgYesNo::getRuntimeClass() const {
	return &g_classInfos[78];
}

const ClassInfo *CAwDebugButton::getRuntimeClass() const {
	return &g_classInfos[79];
}

const ClassInfo *CAwDlgButtonYesNo::getRuntimeClass() const {
	return &g_classInfos[80];
}

const ClassInfo *CAwDlgLabel::getRuntimeClass() const {
	return &g_classInfos[81];
}

const ClassInfo *CAwDlgMessage::getRuntimeClass() const {
	return &g_classInfos[82];
}

const ClassInfo *CAwDlgSlider::getRuntimeClass() const {
	return &g_classInfos[83];
}

const ClassInfo *CAwDlgRestartQuerry::getRuntimeClass() const {
	return &g_classInfos[84];
}

const ClassInfo *CAwDlgRestart::getRuntimeClass() const {
	return &g_classInfos[85];
}

const ClassInfo *CAwDlgRestartEnd::getRuntimeClass() const {
	return &g_classInfos[86];
}

const ClassInfo *CDlgCreditsMenu::getRuntimeClass() const {
	return &g_classInfos[87];
}

const ClassInfo *CCredits::getRuntimeClass() const {
	return &g_classInfos[88];
}

const ClassInfo *CHintScreen::getRuntimeClass() const {
	return &g_classInfos[89];
}

const ClassInfo *CLogo::getRuntimeClass() const {
	return &g_classInfos[90];
}

const ClassInfo *CMessageParam::getRuntimeClass() const {
	return &g_classInfos[91];
}

const ClassInfo *CMessage::getRuntimeClass() const {
	return &g_classInfos[92];
}

const ClassInfo *CPhysObjState::getRuntimeClass() const {
	return &g_classInfos[93];
}

const ClassInfo *CCursorFollower::getRuntimeClass() const {
	return &g_classInfos[94];
}

const ClassInfo *CLadder::getRuntimeClass() const {
	return &g_classInfos[95];
}

const ClassInfo *CScrollBinder::getRuntimeClass() const {
	return &g_classInfos[96];
}

const ClassInfo *CComposite::getRuntimeClass() const {
	return &g_classInfos[97];
}

const ClassInfo *CSceneContainer::getRuntimeClass() const {
	return &g_classInfos[98];
}

const ClassInfo *CPlayerData::getRuntimeClass() const {
	return &g_classInfos[99];
}

const ClassInfo *CHelperGraphicIds::getRuntimeClass() const {
	return &g_classInfos[100];
}

const ClassInfo *CProject::getRuntimeClass() const {
	return &g_classInfos[101];
}

const ClassInfo *CAwInvItem::getRuntimeClass() const {
	return &g_classInfos[102];
}

const ClassInfo *CAwInvStock::getRuntimeClass() const {
	return &g_classInfos[103];
}

const ClassInfo *CAwPickable::getRuntimeClass() const {
	return &g_classInfos[104];
}

const ClassInfo *CAwAniPickable::getRuntimeClass() const {
	return &g_classInfos[105];
}

const ClassInfo *CPassage::getRuntimeClass() const {
	return &g_classInfos[106];
}

const ClassInfo *CKeyToMessage::getRuntimeClass() const {
	return &g_classInfos[107];
}

const ClassInfo *CAwDynamicDxPicture::getRuntimeClass() const {
	return &g_classInfos[108];
}

const ClassInfo *CDxPhase::getRuntimeClass() const {
	return &g_classInfos[109];
}

const ClassInfo *CDxMovement::getRuntimeClass() const {
	return &g_classInfos[110];
}

const ClassInfo *CMovingPicture::getRuntimeClass() const {
	return &g_classInfos[111];
}

const ClassInfo *CBeam::getRuntimeClass() const {
	return &g_classInfos[112];
}

const ClassInfo *CBlinkingPicture::getRuntimeClass() const {
	return &g_classInfos[113];
}

const ClassInfo *CFader::getRuntimeClass() const {
	return &g_classInfos[114];
}

const ClassInfo *CDxAnimatedObject::getRuntimeClass() const {
	return &g_classInfos[115];
}

const ClassInfo *CMovingAni::getRuntimeClass() const {
	return &g_classInfos[116];
}

const ClassInfo *CFish::getRuntimeClass() const {
	return &g_classInfos[117];
}

const ClassInfo *CPathItem::getRuntimeClass() const {
	return &g_classInfos[118];
}

const ClassInfo *CMovementId::getRuntimeClass() const {
	return &g_classInfos[119];
}

const ClassInfo *CWalkerEnemy::getRuntimeClass() const {
	return &g_classInfos[120];
}

const ClassInfo *CSearchRect::getRuntimeClass() const {
	return &g_classInfos[121];
}

const ClassInfo *CSearchRects::getRuntimeClass() const {
	return &g_classInfos[122];
}

const ClassInfo *CDialogSequence::getRuntimeClass() const {
	return &g_classInfos[123];
}

const ClassInfo *CActiveZone::getRuntimeClass() const {
	return &g_classInfos[124];
}

const ClassInfo *CPassiveEnemyBase::getRuntimeClass() const {
	return &g_classInfos[125];
}

const ClassInfo *CPassiveEnemy::getRuntimeClass() const {
	return &g_classInfos[126];
}

const ClassInfo *CAwDelayDoor::getRuntimeClass() const {
	return &g_classInfos[127];
}

const ClassInfo *CProximityTrigger::getRuntimeClass() const {
	return &g_classInfos[128];
}

const ClassInfo *CSpawner::getRuntimeClass() const {
	return &g_classInfos[129];
}

const ClassInfo *CAwContactKiller::getRuntimeClass() const {
	return &g_classInfos[130];
}

const ClassInfo *CAwBalance::getRuntimeClass() const {
	return &g_classInfos[131];
}

const ClassInfo *CAwBridge::getRuntimeClass() const {
	return &g_classInfos[132];
}

const ClassInfo *CAwCylinderKiller::getRuntimeClass() const {
	return &g_classInfos[133];
}

const ClassInfo *CSwPool::getRuntimeClass() const {
	return &g_classInfos[134];
}

const ClassInfo *CPump::getRuntimeClass() const {
	return &g_classInfos[135];
}

const ClassInfo *CPumpEx::getRuntimeClass() const {
	return &g_classInfos[136];
}

const ClassInfo *CLift::getRuntimeClass() const {
	return &g_classInfos[137];
}

const ClassInfo *CControlledLift::getRuntimeClass() const {
	return &g_classInfos[138];
}

const ClassInfo *CAutoLift::getRuntimeClass() const {
	return &g_classInfos[139];
}

const ClassInfo *CAutoReturnedLift::getRuntimeClass() const {
	return &g_classInfos[140];
}

const ClassInfo *CEmptyReturnedLift::getRuntimeClass() const {
	return &g_classInfos[141];
}

const ClassInfo *CWaitedLift::getRuntimeClass() const {
	return &g_classInfos[142];
}

const ClassInfo *CKillingBeam::getRuntimeClass() const {
	return &g_classInfos[143];
}

const ClassInfo *CSignalBeam::getRuntimeClass() const {
	return &g_classInfos[144];
}

const ClassInfo *CReflectorState::getRuntimeClass() const {
	return &g_classInfos[145];
}

const ClassInfo *CBeamReflector::getRuntimeClass() const {
	return &g_classInfos[146];
}

const ClassInfo *CBeamDetector::getRuntimeClass() const {
	return &g_classInfos[147];
}

const ClassInfo *CBeamDetectorEx::getRuntimeClass() const {
	return &g_classInfos[148];
}

const ClassInfo *CParticle::getRuntimeClass() const {
	return &g_classInfos[149];
}

const ClassInfo *CParticleSystem::getRuntimeClass() const {
	return &g_classInfos[150];
}

const ClassInfo *CMovingBlock::getRuntimeClass() const {
	return &g_classInfos[151];
}

const ClassInfo *CScrollBindingZone::getRuntimeClass() const {
	return &g_classInfos[152];
}

const ClassInfo *CScrollBindingController::getRuntimeClass() const {
	return &g_classInfos[153];
}

const ClassInfo *CSynchItemStore::getRuntimeClass() const {
	return &g_classInfos[154];
}

const ClassInfo *CSynchronizer::getRuntimeClass() const {
	return &g_classInfos[155];
}

const ClassInfo *CSynchronizerEx::getRuntimeClass() const {
	return &g_classInfos[156];
}

const ClassInfo *CFixedJoint::getRuntimeClass() const {
	return &g_classInfos[157];
}

const ClassInfo *CSliderJoint::getRuntimeClass() const {
	return &g_classInfos[158];
}

const ClassInfo *CTransporter::getRuntimeClass() const {
	return &g_classInfos[159];
}

const ClassInfo *CBatut::getRuntimeClass() const {
	return &g_classInfos[160];
}

const ClassInfo *CBouncingBullet::getRuntimeClass() const {
	return &g_classInfos[161];
}

const ClassInfo *CBouncingLauncher::getRuntimeClass() const {
	return &g_classInfos[162];
}

const ClassInfo *CMassiveBullet::getRuntimeClass() const {
	return &g_classInfos[163];
}

const ClassInfo *CMassiveSource::getRuntimeClass() const {
	return &g_classInfos[164];
}

const ClassInfo *CContactDoor::getRuntimeClass() const {
	return &g_classInfos[165];
}

const ClassInfo *CDoorLamp::getRuntimeClass() const {
	return &g_classInfos[166];
}

const ClassInfo *CEater::getRuntimeClass() const {
	return &g_classInfos[167];
}

const ClassInfo *CVolumeBullet::getRuntimeClass() const {
	return &g_classInfos[168];
}

const ClassInfo *CBubblePlatform::getRuntimeClass() const {
	return &g_classInfos[169];
}

const ClassInfo *CBubbleSource::getRuntimeClass() const {
	return &g_classInfos[170];
}

const ClassInfo *CSignalLamp::getRuntimeClass() const {
	return &g_classInfos[171];
}

const ClassInfo *CSignalLampEx::getRuntimeClass() const {
	return &g_classInfos[172];
}

const ClassInfo *CAwButtonHint::getRuntimeClass() const {
	return &g_classInfos[173];
}

const ClassInfo *CPoolBeam::getRuntimeClass() const {
	return &g_classInfos[174];
}

const ClassInfo *CMovingBlockSwitcher::getRuntimeClass() const {
	return &g_classInfos[175];
}

const ClassInfo *CPressPart::getRuntimeClass() const {
	return &g_classInfos[176];
}

const ClassInfo *CPress::getRuntimeClass() const {
	return &g_classInfos[177];
}

const ClassInfo *CSaveIndicator::getRuntimeClass() const {
	return &g_classInfos[178];
}

const ClassInfo *CFpsIndicator::getRuntimeClass() const {
	return &g_classInfos[179];
}

const ClassInfo *CAwInvDisplay::getRuntimeClass() const {
	return &g_classInfos[180];
}

const ClassInfo *CAwRecBin::getRuntimeClass() const {
	return &g_classInfos[181];
}

const ClassInfo *CAwInvCtrl::getRuntimeClass() const {
	return &g_classInfos[182];
}

const ClassInfo *CRepository::getRuntimeClass() const {
	return &g_classInfos[183];
}

CSerializable *createObject(const char *name) {
	const ClassInfo *info = findClassInfo(name);

	if (!info) {
		warning("Lostpilots::createObject: unknown class %s", name);
		return nullptr;
	}

	return info->create();
}

} // End of namespace Lostpilots

} // End of namespace NGI
