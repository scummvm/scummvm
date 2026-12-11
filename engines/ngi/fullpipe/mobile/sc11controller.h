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

#ifndef NGI_FULLPIPE_SC11CONTROLLER_H
#define NGI_FULLPIPE_SC11CONTROLLER_H

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

class BitmapFont;
class GuiElement;
class PictureObject;

/** CSc11Controller: the swing arcade; field offsets as in the original */
class Sc11Controller : public FPController {
public:
	explicit Sc11Controller(int sceneId);

	void cleanXml() override;
	bool canSwipeMan(float x, float y) override;
	bool canShowHelp() override;
	void checkTutorial() override;
	void skipArcade() override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	void onKeyUp(uint32 key) override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseRKeyUp(uint32 id, float x, float y) override;
	void onRender(Common::Point scroll) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	void updateScroll() override;

	/** The right button (BTN_ARROW_JUMP or right mouse): jump off the swing, or the arcade is lost */
	void onRButtonDown();
	/** The upsell dialog was closed (CFPController has no virtual of this name) */
	void onCloseUpsell() override;

	/** The old SwingNextFunc2 (no caller in the original) */
	void swingNextFunc(AniObject *ani);
	void doEncline();
	void doDecline();
	void doUncline();
	void onArcadeClick();
	void doSwingerJumpdown();
	void leaveSwing();
	void tryHitMan();
	void doShowSwing();
	void doMoveSwinger();
	/** The physics of the swing, one step (every 60 ms, for the man and for the empty swing) */
	void swingNextFunc2(AniObject *ani);
	void doRestartMan();
	void doPutBoot();
	void hideButtons(uint32 elapsed);
	void updateButtons(uint32 elapsed);
	void doRetire();
	void doWinArcade();
	void startArcade();
	void doJumpToTruba();
	/** angle: how far the swing was from the angle that wins, 0 .. 1 */
	void doBumpTruba(double angle);
	void doMissTruba(double angle);
	void tryPutBoot();
	void doManToPipe();
	void readSettingsXml();

private:
	friend struct XmlCheck;

	/** The part of OnShow that decides the next tutorial */
	void setArcadeTutorial();

	/** +216: the next tutorial of the scene */
	Common::String _tutorial;
	float _swingK = 3.0f; // +220: sc_11_settings.xml SWING swingK, the softness of the swing
	float _minAngle = 0.0f; // +224: WIN minAngle (radians), set by ReadSettingsXml
	float _maxAngle = 0.0f; // +228: WIN maxAngle (radians)
	float _minSpeed = 16.0f; // +232: WIN minSpeed
	AniObject *_swingMan = nullptr; // +236: ANI_MAN11, the hero on the swing
	AniObject *_swing = nullptr; // +240: ANI_KACHELI, the empty swing
	AniObject *_swinger = nullptr; // +244: ANI_SWINGER, the uncle that sits (and swings) in the corner
	AniObject *_boots = nullptr; // +248: ANI_BOOTS_11
	PictureObject *_hint = nullptr; // +252: PIC_SC11_HINT
	GuiElement *_leftRightButton = nullptr; // +256: BTN_ARROW_LEFT_RIGHT
	GuiElement *_jumpButton = nullptr; // +260: BTN_ARROW_JUMP
	bool _swingerSwinging = true; // +264: the uncle swings
	bool _swingerStands = false; // +265: the uncle stands in the corner
	bool _scrollToTube = false; // +266: the camera follows the hero to the pipe (DoJumpToTruba)
	bool _field267 = false; // +267: set to 0 by OnShow, DoRetire and OnCloseUpsell, never read
	int _swingerEdge = 0; // +268: scene position at the last look (DoMoveSwinger runs past 534)
	int _crySound = 0; // +272: the sound of the cry (MSG_SC11_MANCRY)
	int _field276 = 0; // +276: never read
	float _oldSwingSpeed = 0.0f; // +280: the speed of the old SwingNextFunc
	int _swingCounter = 0; // +284: the steps of the swing (SwingNextFunc2)
	int _swingCounterPrevTurn = 0; // +288: the counter at the last touch
	int _swingDirection = 0; // +292: 0 straight, 1 leaning to one side, 2 to the other
	int _swingDirectionPrevTurn = 0; // +296: the side of the last touch
	int _hintCounter = 0; // +300: the steps of the arcade until the hint shows (720)
	double _swingAngle = 0.0; // +304: the angle of the swing (-1.5 .. 1.5)
	double _swingOldAngle = 0.0; // +312: the angle the swing is pulled to
	double _swingSpeed = 0.0; // +320
	double _swingAngleDiff = 0.0; // +328
	double _swingInertia = 0.01; // +336: the damping of the speed
	int _field344; // +344: never read
	int _field348; // +348: never read
	int _field352; // +352: never read
	int _field356; // +356: never read
	int _swingMaxAngle = 1; // +360: 1 straight, 4 leaning to the first side, -1 to the other
	uint32 _swingTimer = 0; // +364: the milliseconds of the physics (a step every 60)
	const BitmapFont *_font = nullptr; // +368: "dbg.xml", never used
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC11CONTROLLER_H
