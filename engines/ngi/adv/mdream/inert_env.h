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

#ifndef NGI_MDREAM_INERT_ENV_H
#define NGI_MDREAM_INERT_ENV_H

#include "ngi/statics.h"
#include "ngi/adv/mdream/dispatcher.h"

namespace NGI {

namespace Mdream {

/** The environment of the self tests: the calls without a real default do nothing and answer 0 */
class InertEnv : public DispatcherEnv {
public:
	void tickTimersAndSounds(Message *msg) override {
	}

	void timerRearm(TimedCommand *timer) override {
	}

	void timerDisarm(TimedCommand *timer) override {
	}

	void timerSetCounter(TimedCommand *timer, int value) override {
	}

	void timerFire(TimedCommand *timer) override {
	}

	int timerCounter(TimedCommand *timer) override {
		return 0;
	}

	void timerSetCount(TimedCommand *timer, int count) override {
	}

	int randomBagNext(RandomBag *bag) override {
		return 0;
	}

	void releaseIdleSounds(Scene *scene) override {
	}

	void cdQueueTrack(int track) override {
	}

	void cdQueueRandomTrack() override {
	}

	void cdPlayTrack(int track) override {
	}

	void cdFadeStep(int mode) override {
	}

	void cdStop() override {
	}

	void saveStage(int stage) override {
	}

	bool restoreStage(int stage) override {
		return false;
	}

	void resetState(int stage) override {
	}

	bool onClick(const Common::Point &pos) override {
		return false;
	}

	void playLoss() override {
	}

	void playFinale() override {
	}

	void playBearCatch() override {
	}

	void fadeOut(int step) override {
	}

	void setPalette(int fade) override {
	}

	void enterScene(int sceneId) override {
	}

	MessageQueue *makeWalkQueue(int x, int y) override {
		return nullptr;
	}

	bool heroFacesRight() override {
		return false;
	}

	bool clickStick() override {
		return false;
	}

	AniObject *findNeighbourMushroom(int dir) override {
		return nullptr;
	}

	int computeScroll(int scroll) override {
		return scroll;
	}

	void startStoneFall(int dir) override {
	}

	MessageQueue *makeGoatSpeechQueue(int goatId) override {
		return nullptr;
	}

	AlbumOverlay *createAlbumOrder(int index, int picture) override {
		return nullptr;
	}

	AlbumOverlay *createAlbumPuzzle15(int piece, int size) override {
		return nullptr;
	}

	AlbumOverlay *createAlbumPaint(int piece) override {
		return nullptr;
	}

	AlbumOverlay *createAlbumJigsaw(int piece) override {
		return nullptr;
	}

	void albumSetKind(AlbumOverlay *overlay, int bits) override {
	}

	void aniGotoMovementEnd(AniObject *ani) override {
	}

	void aniMoveToStaticChain(AniObject *ani, int staticId) override {
	}

	void aniMoveToStatic(AniObject *ani, int staticId) override {
	}

	void aniSetMessageQueue(AniObject *ani, MessageQueue *queue) override {
	}

	void aniStartMovement(AniObject *ani, int movementId, int queueId, int x, int y) override {
	}

	void aniStartAnimEx(AniObject *ani, int movementId, int queueId, int x, int y) override {
	}

	void aniSetStepMotion(AniObject *ani, int x, int y, int stepX, int stepY, int flag) override {
	}

	void aniStopMovement(AniObject *ani) override {
	}

	void aniStopMovementClearAnimEx(AniObject *ani) override {
	}

	void aniShow2(AniObject *ani, int x, int y, int movementId) override {
	}

	void aniHide(AniObject *ani) override {
	}

	// ends the movement, so that the loops that wait for it end
	void aniUpdate(AniObject *ani) override {
		ani->_flags &= ~1;
	}

	void aniSetFlags10(AniObject *ani, bool on) override {
	}

	void aniUnloadMovements(AniObject *ani) override {
	}

	MessageQueue *aniGetLinkedMovements(AniObject *ani, int x, int y, int movement1, int movement2, int staticId) override {
		return nullptr;
	}

	int aniMovementTotalOffsetX(AniObject *ani, int movementId) override {
		return 0;
	}

	bool aniPixelOverlap(AniObject *ani, AniObject *other) override {
		return false;
	}

	bool aniPixelOverlapGrid(AniObject *ani, AniObject *other, int &cell) override {
		return false;
	}

	bool aniGotoNextFrame(AniObject *ani) override {
		return false;
	}

	void queueNext(MessageQueue *queue) override {
	}

	void selectScene(int sceneId) override {
	}

	void clearAniMovements() override {
	}

	void resetScene() override {
	}

	void releaseSounds(Scene *scene) override {
	}

	void resetSceneKeepView(int sceneId) override {
	}

	void randomBagReset(RandomBag *bag) override {
	}

	void soundRewind(Scene *scene, int kind) override {
	}

	int albumKind(AlbumOverlay *overlay) override {
		return 0;
	}
};

} // End of namespace Mdream

} // End of namespace NGI

#endif
