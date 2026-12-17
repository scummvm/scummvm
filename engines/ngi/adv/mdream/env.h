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

#ifndef NGI_MDREAM_ENV_H
#define NGI_MDREAM_ENV_H

#include "ngi/adv/mdream/dispatcher.h"

namespace NGI {

namespace Mdream {

class Runtime;

/** The environment of the dispatcher: timers, display, music, stages and helpers of the runtime */
class RuntimeEnv : public DispatcherEnv {
public:
	explicit RuntimeEnv(Runtime *runtime);

	void tickTimersAndSounds(Message *msg) override;
	void timerRearm(TimedCommand *timer) override;
	void timerDisarm(TimedCommand *timer) override;
	void timerSetCounter(TimedCommand *timer, int value) override;
	void timerFire(TimedCommand *timer) override;
	int timerCounter(TimedCommand *timer) override;
	void timerSetCount(TimedCommand *timer, int count) override;
	int randomBagNext(RandomBag *bag) override;
	void releaseIdleSounds(Scene *scene) override;

	void cdQueueTrack(int track) override;
	void cdQueueRandomTrack() override;
	void cdPlayTrack(int track) override;
	void cdFadeStep(int mode) override;
	void cdStop() override;
	void postClose() override;
	void showCursor(bool show) override;
	void clearSceneScroll() override;
	void setCursorOver(int kind) override;
	bool cursorVisible() override;
	void cdPrepareTrack(int track) override;
	int cdCurrentTrack() override;

	void saveStage(int stage) override;
	bool restoreStage(int stage) override;
	void resetState(int stage) override;
	bool onClick(const Common::Point &pos) override;

	void playLoss() override;
	void playFinale() override;
	void playBearCatch() override;
	void fadeOut(int step) override;
	void setPalette(int fade) override;
	void enterScene(int sceneId) override;

	MessageQueue *makeWalkQueue(int x, int y) override;
	bool heroFacesRight() override;
	bool clickStick() override;
	AniObject *findNeighbourMushroom(int dir) override;
	int computeScroll(int scroll) override;
	void startStoneFall(int dir) override;
	MessageQueue *makeGoatSpeechQueue(int goatId) override;

	void aniGotoMovementEnd(AniObject *ani) override;
	void aniMoveToStaticChain(AniObject *ani, int staticId) override;
	void aniSetMessageQueue(AniObject *ani, MessageQueue *queue) override;
	bool aniPixelOverlap(AniObject *ani, AniObject *other) override;
	bool aniPixelOverlapGrid(AniObject *ani, AniObject *other, int &cell) override;
	void aniSetStepMotion(AniObject *ani, int x, int y, int stepX, int stepY, int flag) override;
	void aniStopMovement(AniObject *ani) override;
	void aniStopMovementClearAnimEx(AniObject *ani) override;
	void aniHide(AniObject *ani) override;
	void aniShow2(AniObject *ani, int x, int y, int movementId) override;
	void aniUpdate(AniObject *ani) override;
	void aniSetFlags10(AniObject *ani, bool on) override;
	void aniStartMovement(AniObject *ani, int movementId, int queueId, int x, int y) override;
	void aniStartAnimEx(AniObject *ani, int movementId, int queueId, int x, int y) override;
	MessageQueue *aniGetLinkedMovements(AniObject *ani, int x, int y, int movement1, int movement2, int staticId) override;
	int aniMovementTotalOffsetX(AniObject *ani, int movementId) override;
	bool aniGotoNextFrame(AniObject *ani) override;
	void queueNext(MessageQueue *queue) override;
	void aniMoveToStatic(AniObject *ani, int staticId) override;
	void aniUnloadMovements(AniObject *ani) override;

	void selectScene(int sceneId) override;
	void clearAniMovements() override;
	void resetScene() override;
	int loadStageWord() override;
	void createFinishedMarker() override;

	AlbumOverlay *createAlbumOrder(int index, int picture) override;
	AlbumOverlay *createAlbumPuzzle15(int piece, int size) override;
	AlbumOverlay *createAlbumPaint(int piece) override;
	AlbumOverlay *createAlbumJigsaw(int piece) override;
	void albumSetKind(AlbumOverlay *overlay, int bits) override;

	// czech_a.cpp: the calls into the game for MSG_TEST_DIST, the cursor and the hits
	Common::Point mousePos() override;
	int hitObjectAt(const Common::Point &pos) override;

	// czech_b.cpp: the calls into the game for the start, the end and the moves
	int aniMoveToStaticQueueId(AniObject *ani, int staticId) override;
	void releaseSounds(Scene *scene) override;
	void resetSceneKeepView(int sceneId) override;
	void randomBagReset(RandomBag *bag) override;

	// czech_c.cpp: the calls into the game for the falls, the clicks and the games
	void soundRewind(Scene *scene, int kind) override;
	int albumKind(AlbumOverlay *overlay) override;

private:
	Runtime *_runtime;
};

} // End of namespace Mdream

} // End of namespace NGI

#endif
