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

#ifndef NGI_FULLPIPE_SC18CONTROLLER_H
#define NGI_FULLPIPE_SC18CONTROLLER_H

#include "common/array.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

class PictureObject;
class XmlNode;

/** CSc18Controller (the big wheel with the swings; CSc19Controller is the other side of it) */
class Sc18Controller : public FPController {
public:
	explicit Sc18Controller(int sceneId);
	~Sc18Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onRender(Common::Point scroll) override;
	void updateScroll() override;
	void defaultScroll() override;
	bool canSwipeMan(float x, float y) override;
	/** vtable slot 72 (288) */
	void onCloseUpsell() override;

	/** 201611: GetSavePath, GetXmlData, SetXmlData, CleanXml, StoreCells (1.0.4 18ADEC..18C9A8) */
	Common::String getSavePath(bool temp) override;
	void getXmlData(Common::String &text) override;
	void setXmlData(const XmlNode &node) override;
	void cleanXml() override;
	void storeCells();

	void setCloseUpsell();
	void saveState();
	void prepareBoyTo();
	void prepareGirlTo();
	void prepareManTo();
	void tickCellsNoswing();
	void doShowBoyJump();
	void doShowGirlJump();
	void doShowBoyJumpto();
	void doShowGirlJumpto();
	float getManDist();
	void resetCells();
	void initState();
	void prepareSwitch1819(uint entranceId);
	void tickCells();
	void doShowManJump();
	void doShowManJumpto();
	void updateNumRides();
	void onBoardClick();
	void createCells(AniObject *chair);
	void initSwitch1819();

protected:
	/** _WHEELCELL (64 bytes): one swing of the wheel */
	struct WheelCell {
		AniObject *ani = nullptr; // +0
		double angle = 0.0; // +8
		double startAngle = 0.0; // +16
		float homeX = 0.0f; // +24
		float homeY = 0.0f; // +28
		float x = 0.0f; // +32
		float y = 0.0f; // +36
		int kind = 0; // +40: 1 empty, 2 boy, 4 girl, 8 boy in the air, 16 girl in the air, 32 man
		int staticsId = 0; // +44
		int movementId = 0; // +48
		int frame = 0; // +52
		bool visible = false; // +56
	};

	/** +348: what a scene keeps when it is left; scenes 18 and 19 pass it on */
	struct State {
		float angle = 0.0f; // +348
		float lastAngle = 0.0f; // +352
		int boyCell = 0; // +356
		int targetCell = 0; // +360
		int manCell = 0; // +364
		int manJumpCell = 0; // +368
		int riderKind = 0; // +372
		int field376 = 0;
		int field380 = 0;
		int boyRides = 0; // +384
		int girlRides = 0; // +388
		bool boyWaiting = false; // +392
		bool manReady = false;
		bool manOnWheel = false;
		bool flag303 = false;
		int field396 = 0;
		bool flag308 = false; // +400
		bool girlWaiting = false;
		int boyMovementId = 0; // +404
		int girlMovementId = 0; // +408
		int boyFrame = 0; // +412
		int girlFrame = 0; // +416
	};

	bool _wheelRuns = true; // +215
	PictureObject *_wheel = nullptr; // +216
	float _angle = 0.0f; // +220
	float _lastAngle = 0.0f; // +224
	float _centerX = 0.0f; // +228
	float _centerY = 0.0f; // +232
	float _boyX = 0.0f; // +236
	float _boyY = 0.0f; // +240
	float _girlX = 0.0f; // +244
	float _girlY = 0.0f; // +248
	AniObject *_boy = nullptr; // +252
	AniObject *_girl = nullptr; // +256
	AniObject *_domino = nullptr; // +260
	int _boyCell = 0; // +264
	int _targetCell = 0; // +268
	int _manCell = -1; // +272
	int _manJumpCell = -1; // +276
	int _manRides = 3; // +280
	bool _wheelActive = false; // +284
	int _riderKind = -1; // +288
	int _boyRides = 0; // +292
	int _girlRides = 0; // +296
	bool _boyWaiting = true; // +300
	bool _manReady = false; // +301
	bool _manOnWheel = false; // +302
	bool _flag303 = false; // +303
	int _manJumpAngle = 13; // +304
	bool _flag308 = false; // +308
	bool _girlWaiting = true; // +309
	Common::Array<WheelCell> _cells; // +312
	AniObject *_chair = nullptr; // +324
	int _savedBoyMovementId = -1; // +328
	int _savedGirlMovementId = -1; // +332
	int _savedBoyFrame = -1; // +336
	int _savedGirlFrame = -1; // +340
	bool _keepCells = false; // +344
	State _state; // +348
	bool _closeUpsell = false; // +420
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC18CONTROLLER_H
