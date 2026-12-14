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

static const ClassInfo kClasses[] = {
	{ "CSerializable", 0x4, 0x450930, &make<CSerializable> },
	{ "CInputController", 0x18, 0x45c6b0, &make<CInputController> },
	{ "CStaticGameObject", 0x14, 0x450ad0, &make<CStaticGameObject> },
	{ "CGameObject", 0x110, 0x450be0, &make<CGameObject> },
	{ "CAwModalObject", 0x110, 0x448460, &make<CAwModalObject> },
	{ "CMoviePlayer", 0x160, 0x487d40, &make<CMoviePlayer> },
	{ "CScene", 0x3B0, 0x4485d0, &make<CScene> },
	{ "CAwDialog", 0x3E0, 0x4447a0, &make<CAwDialog> },
	{ "CDlgLoadMenu", 0x3E0, 0x4010f0, &make<CDlgLoadMenu> },
	{ "CDefineKeysDialog", 0x400, 0x401420, &make<CDefineKeysDialog> },
	{ "CAwMultiLineMessage", 0x408, 0x446e40, &make<CAwMultiLineMessage> },
	{ "CNewKeyDialog", 0x408, 0x401c70, &make<CNewKeyDialog> },
	{ "CVisibleObject", 0x118, 0x450c60, &make<CVisibleObject> },
	{ "CAwPicture", 0x150, 0x45d570, &make<CAwPicture> },
	{ "CAwDlgItem", 0x158, 0x445a90, &make<CAwDlgItem> },
	{ "CAwDlgButton", 0x1A8, 0x445be0, &make<CAwDlgButton> },
	{ "CKeyButton", 0x1A8, 0x401f70, &make<CKeyButton> },
	{ "CAnimatedObject", 0x148, 0x461430, &make<CAnimatedObject> },
	{ "CPhysicalObject", 0x1D8, 0x4533a0, &make<CPhysicalObject> },
	{ "CLine", 0x1E0, 0x454c80, &make<CLine> },
	{ "CSlugaLine", 0x200, 0x402310, &make<CSlugaLine> },
	{ "CBullet", 0x200, 0x46fff0, &make<CBullet> },
	{ "CShefBullet", 0x200, 0x4027e0, &make<CShefBullet> },
	{ "CCharacter", 0x270, 0x4635a0, &make<CCharacter> },
	{ "CHero", 0x400, 0x4658d0, &make<CHero> },
	{ "CHeroShef", 0x808, 0x4029b0, &make<CHeroShef> },
	{ "CHeroSluga", 0x6F8, 0x403380, &make<CHeroSluga> },
	{ "CHeroKollega", 0x418, 0x404310, &make<CHeroKollega> },
	{ "CLoc1Guard", 0x6A0, 0x405570, &make<CLoc1Guard> },
	{ "CChasingEnemy", 0x2E8, 0x46b520, &make<CChasingEnemy> },
	{ "CLoc1Rat", 0x2F0, 0x4059d0, &make<CLoc1Rat> },
	{ "CFixedBeam", 0x1F0, 0x4064b0, &make<CFixedBeam> },
	{ "CAwWeight", 0x1E0, 0x472fd0, &make<CAwWeight> },
	{ "CLoc1Weight", 0x1E0, 0x406940, &make<CLoc1Weight> },
	{ "CLoc1Intro", 0x180, 0x406ae0, &make<CLoc1Intro> },
	{ "CLoc2GravityBullet", 0x200, 0x407110, &make<CLoc2GravityBullet> },
	{ "CShooterEnemy", 0x2A0, 0x46a710, &make<CShooterEnemy> },
	{ "CLoc2Nean", 0x6A0, 0x407390, &make<CLoc2Nean> },
	{ "CLoc2Knight", 0x2E8, 0x407910, &make<CLoc2Knight> },
	{ "CLoc2Mummy", 0x300, 0x407af0, &make<CLoc2Mummy> },
	{ "CLoc2Brick", 0x1E8, 0x4084c0, &make<CLoc2Brick> },
	{ "CFloatingPlatform", 0x228, 0x46e030, &make<CFloatingPlatform> },
	{ "CLoc2Floating", 0x238, 0x408920, &make<CLoc2Floating> },
	{ "CLoc2Water", 0x150, 0x408b10, &make<CLoc2Water> },
	{ "CLoc3Sniper", 0x6A8, 0x408e20, &make<CLoc3Sniper> },
	{ "CLoc3Bomb", 0x200, 0x409a70, &make<CLoc3Bomb> },
	{ "CLoc3Bomber", 0x420, 0x40a850, &make<CLoc3Bomber> },
	{ "CAwDoor", 0x200, 0x4713d0, &make<CAwDoor> },
	{ "CLoc3Door", 0x290, 0x40be30, &make<CLoc3Door> },
	{ "CAwButton", 0x248, 0x46f1a0, &make<CAwButton> },
	{ "CLoc3CycledButton", 0x248, 0x40c220, &make<CLoc3CycledButton> },
	{ "CLoc3DoubleButton", 0x248, 0x40c470, &make<CLoc3DoubleButton> },
	{ "CLoc3Robot", 0x2E8, 0x40c720, &make<CLoc3Robot> },
	{ "CLoc3SignalLamp", 0x1E0, 0x40cee0, &make<CLoc3SignalLamp> },
	{ "CLoc4Sniper", 0x6A0, 0x40d110, &make<CLoc4Sniper> },
	{ "CLoc4Doberman", 0x2F0, 0x40dd50, &make<CLoc4Doberman> },
	{ "CLoc4BlockDestructor", 0x1E0, 0x40eac0, &make<CLoc4BlockDestructor> },
	{ "CLoc4Prisoner", 0x448, 0x40edf0, &make<CLoc4Prisoner> },
	{ "CDestructableObject", 0x1E8, 0x47f3d0, &make<CDestructableObject> },
	{ "CLoc4DestructableBase", 0x200, 0x40f9e0, &make<CLoc4DestructableBase> },
	{ "CLoc4Destructable", 0x248, 0x4100a0, &make<CLoc4Destructable> },
	{ "CLoc4VisCntrl", 0x138, 0x4102f0, &make<CLoc4VisCntrl> },
	{ "CLoc5Rocketer", 0xAD0, 0x410a90, &make<CLoc5Rocketer> },
	{ "CLoc5Sceleton", 0x2E8, 0x411100, &make<CLoc5Sceleton> },
	{ "CLoc5Jumper", 0x2F0, 0x4112a0, &make<CLoc5Jumper> },
	{ "CLoc5DelaySwitch", 0x168, 0x411390, &make<CLoc5DelaySwitch> },
	{ "CLoc5TetrisController", 0x140, 0x411700, &make<CLoc5TetrisController> },
	{ "CLoc5PairedShooterController", 0x120, 0x411f90, &make<CLoc5PairedShooterController> },
	{ "CHeroTrigger", 0x170, 0x471f20, &make<CHeroTrigger> },
	{ "CDialogTrigger", 0x198, 0x4724e0, &make<CDialogTrigger> },
	{ "CLoc5FinalTrigger", 0x1A0, 0x412280, &make<CLoc5FinalTrigger> },
	{ "CJumpDebugger", 0x138, 0x4140c0, &make<CJumpDebugger> },
	{ "CLoc4MovingBlockDebugger", 0x118, 0x4146f0, &make<CLoc4MovingBlockDebugger> },
	{ "CLoopsDebugger", 0x5F0, 0x414910, &make<CLoopsDebugger> },
	{ "CAwDlgYesNoParams", 0x14, 0x445450, &make<CAwDlgYesNoParams> },
	{ "CAwDlgYesNo", 0x3F8, 0x445660, &make<CAwDlgYesNo> },
	{ "CAwDebugButton", 0x1A8, 0x446000, &make<CAwDebugButton> },
	{ "CAwDlgButtonYesNo", 0x1C0, 0x4461d0, &make<CAwDlgButtonYesNo> },
	{ "CAwDlgLabel", 0x158, 0x4463f0, &make<CAwDlgLabel> },
	{ "CAwDlgMessage", 0x3F0, 0x4464f0, &make<CAwDlgMessage> },
	{ "CAwDlgSlider", 0x1C8, 0x446890, &make<CAwDlgSlider> },
	{ "CAwDlgRestartQuerry", 0x408, 0x447110, &make<CAwDlgRestartQuerry> },
	{ "CAwDlgRestart", 0x458, 0x447570, &make<CAwDlgRestart> },
	{ "CAwDlgRestartEnd", 0x458, 0x4479d0, &make<CAwDlgRestartEnd> },
	{ "CDlgCreditsMenu", 0x3E0, 0x447c30, &make<CDlgCreditsMenu> },
	{ "CCredits", 0x188, 0x447d50, &make<CCredits> },
	{ "CHintScreen", 0x140, 0x44eba0, &make<CHintScreen> },
	{ "CLogo", 0x120, 0x44ff60, &make<CLogo> },
	{ "CRegion", 0xF0, 0x4509b0, &make<CRegion> },
	{ "CMessageParam", 0x8, 0x450a40, &make<CMessageParam> },
	{ "CMessage", 0x28, 0x450b50, &make<CMessage> },
	{ "CFloatPoint", 0x20, 0x452410, &make<CFloatPoint> },
	{ "CFloatRect", 0x28, 0x452a20, &make<CFloatRect> },
	{ "CPhysObjState", 0x78, 0x452ec0, &make<CPhysObjState> },
	{ "CCursorFollower", 0x1E8, 0x454840, &make<CCursorFollower> },
	{ "CLadder", 0x118, 0x454b00, &make<CLadder> },
	{ "CScrollBinder", 0x198, 0x455360, &make<CScrollBinder> },
	{ "CComposite", 0x1F0, 0x456070, &make<CComposite> },
	{ "CSceneContainer", 0x24, 0x456a00, &make<CSceneContainer> },
	{ "CProject", 0x280, 0x456a90, &make<CProject> },
	{ "CPlayerData", 0x10, 0x456c20, &make<CPlayerData> },
	{ "CHelperGraphicIds", 0x20, 0x456f70, &make<CHelperGraphicIds> },
	{ "CAwInvItem", 0x34, 0x45a3e0, &make<CAwInvItem> },
	{ "CAwInvStock", 0x18, 0x45a980, &make<CAwInvStock> },
	{ "CAwPickable", 0x178, 0x45ae40, &make<CAwPickable> },
	{ "CAwAniPickable", 0x2C8, 0x45b4c0, &make<CAwAniPickable> },
	{ "CPassage", 0x14, 0x45b9a0, &make<CPassage> },
	{ "CKeyToMessage", 0x10, 0x45c390, &make<CKeyToMessage> },
	{ "CAwDynamicDxPicture", 0x148, 0x45e590, &make<CAwDynamicDxPicture> },
	{ "CDxPhase", 0x38, 0x45ee00, &make<CDxPhase> },
	{ "CDxMovement", 0x34, 0x45f720, &make<CDxMovement> },
	{ "CMovingPicture", 0x178, 0x45fec0, &make<CMovingPicture> },
	{ "CBeam", 0x140, 0x4602b0, &make<CBeam> },
	{ "CBlinkingPicture", 0x158, 0x460cc0, &make<CBlinkingPicture> },
	{ "CFader", 0x158, 0x4611d0, &make<CFader> },
	{ "CDxAnimatedObject", 0x150, 0x4620e0, &make<CDxAnimatedObject> },
	{ "CMovingAni", 0x168, 0x462550, &make<CMovingAni> },
	{ "CFish", 0x190, 0x462970, &make<CFish> },
	{ "CPathItem", 0x1F8, 0x4694b0, &make<CPathItem> },
	{ "CMovementId", 0xC, 0x4699f0, &make<CMovementId> },
	{ "CWalkerEnemy", 0x290, 0x469b90, &make<CWalkerEnemy> },
	{ "CSearchRect", 0x30, 0x46d170, &make<CSearchRect> },
	{ "CSearchRects", 0x1C, 0x46d4a0, &make<CSearchRects> },
	{ "CDialogSequence", 0x24, 0x46da90, &make<CDialogSequence> },
	{ "CActiveZone", 0x1E0, 0x46fca0, &make<CActiveZone> },
	{ "CPassiveEnemyBase", 0x1F8, 0x4708f0, &make<CPassiveEnemyBase> },
	{ "CPassiveEnemy", 0x3F8, 0x470f10, &make<CPassiveEnemy> },
	{ "CAwDelayDoor", 0x210, 0x471910, &make<CAwDelayDoor> },
	{ "CProximityTrigger", 0x168, 0x471bc0, &make<CProximityTrigger> },
	{ "CSpawner", 0x128, 0x472800, &make<CSpawner> },
	{ "CAwContactKiller", 0x1F0, 0x472cf0, &make<CAwContactKiller> },
	{ "CAwBalance", 0x4E0, 0x473290, &make<CAwBalance> },
	{ "CAwBridge", 0x250, 0x4748d0, &make<CAwBridge> },
	{ "CAwCylinderKiller", 0x1F0, 0x474af0, &make<CAwCylinderKiller> },
	{ "CSwPool", 0x3D8, 0x474fa0, &make<CSwPool> },
	{ "CPump", 0x208, 0x476640, &make<CPump> },
	{ "CPumpEx", 0x238, 0x476f80, &make<CPumpEx> },
	{ "CLift", 0x228, 0x477950, &make<CLift> },
	{ "CControlledLift", 0x228, 0x4789c0, &make<CControlledLift> },
	{ "CAutoLift", 0x228, 0x478b30, &make<CAutoLift> },
	{ "CAutoReturnedLift", 0x230, 0x478dc0, &make<CAutoReturnedLift> },
	{ "CEmptyReturnedLift", 0x228, 0x479020, &make<CEmptyReturnedLift> },
	{ "CWaitedLift", 0x228, 0x479190, &make<CWaitedLift> },
	{ "CKillingBeam", 0x198, 0x4793b0, &make<CKillingBeam> },
	{ "CSignalBeam", 0x170, 0x47a640, &make<CSignalBeam> },
	{ "CReflectorState", 0x24, 0x47b1e0, &make<CReflectorState> },
	{ "CBeamReflector", 0x218, 0x47b5d0, &make<CBeamReflector> },
	{ "CBeamDetector", 0x270, 0x47c0a0, &make<CBeamDetector> },
	{ "CBeamDetectorEx", 0x300, 0x47c590, &make<CBeamDetectorEx> },
	{ "CParticle", 0x180, 0x47ca50, &make<CParticle> },
	{ "CParticleSystem", 0x380, 0x47d170, &make<CParticleSystem> },
	{ "CMovingBlock", 0x2C8, 0x47dbb0, &make<CMovingBlock> },
	{ "CScrollBindingZone", 0x118, 0x47ebc0, &make<CScrollBindingZone> },
	{ "CScrollBindingController", 0x128, 0x47ee70, &make<CScrollBindingController> },
	{ "CSynchItemStore", 0x30, 0x47f6a0, &make<CSynchItemStore> },
	{ "CSynchronizer", 0x128, 0x47fd80, &make<CSynchronizer> },
	{ "CSynchronizerEx", 0x158, 0x480490, &make<CSynchronizerEx> },
	{ "CFixedJoint", 0x118, 0x480d00, &make<CFixedJoint> },
	{ "CSliderJoint", 0x120, 0x480f10, &make<CSliderJoint> },
	{ "CTransporter", 0x240, 0x4811c0, &make<CTransporter> },
	{ "CBatut", 0x1E8, 0x482180, &make<CBatut> },
	{ "CBouncingBullet", 0x210, 0x4824b0, &make<CBouncingBullet> },
	{ "CBouncingLauncher", 0x408, 0x482a00, &make<CBouncingLauncher> },
	{ "CMassiveBullet", 0x208, 0x482d90, &make<CMassiveBullet> },
	{ "CMassiveSource", 0x410, 0x4835f0, &make<CMassiveSource> },
	{ "CContactDoor", 0x208, 0x483b20, &make<CContactDoor> },
	{ "CDoorLamp", 0x168, 0x483e40, &make<CDoorLamp> },
	{ "CEater", 0x210, 0x484230, &make<CEater> },
	{ "CVolumeBullet", 0x218, 0x4847c0, &make<CVolumeBullet> },
	{ "CBubblePlatform", 0x1F8, 0x484fa0, &make<CBubblePlatform> },
	{ "CBubbleSource", 0x350, 0x485360, &make<CBubbleSource> },
	{ "CSignalLamp", 0x150, 0x485840, &make<CSignalLamp> },
	{ "CSignalLampEx", 0x150, 0x485a40, &make<CSignalLampEx> },
	{ "CAwButtonHint", 0x268, 0x485b60, &make<CAwButtonHint> },
	{ "CPoolBeam", 0x198, 0x4862c0, &make<CPoolBeam> },
	{ "CMovingBlockSwitcher", 0x140, 0x4863e0, &make<CMovingBlockSwitcher> },
	{ "CPressPart", 0x1F8, 0x486bb0, &make<CPressPart> },
	{ "CPress", 0x138, 0x4871c0, &make<CPress> },
	{ "CSaveIndicator", 0x150, 0x4876f0, &make<CSaveIndicator> },
	{ "CFpsIndicator", 0x230, 0x489970, &make<CFpsIndicator> },
	{ "CAwInvDisplay", 0x538, 0x489a00, &make<CAwInvDisplay> },
	{ "CAwRecBin", 0x540, 0x489a80, &make<CAwRecBin> },
	{ "CAwInvCtrl", 0x3D0, 0x489b20, &make<CAwInvCtrl> },
	{ "CRepository", 0x3C, 0x48b250, &make<CRepository> },
};

const int kClassCount = ARRAYSIZE(kClasses);

const ClassInfo *findClassInfo(const char *name) {
	for (int i = 0; i < kClassCount; i++) {
		if (!strcmp(kClasses[i].name, name))
			return &kClasses[i];
	}

	return nullptr;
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
