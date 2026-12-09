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

#ifndef NGI_BEHAVIOR_H
#define NGI_BEHAVIOR_H

#include "ngi/utils.h"

namespace NGI {

class AniObject;
class GameVar;
class MessageQueue;
class Scene;
class XmlNode;

struct BehaviorMove {
	MessageQueue *_messageQueue = nullptr;
	int _delay = 0;
	uint32 _percent = 0;
	int _flags = 0;
	int16 _movementId = 0;
	int16 _queueId = 0;
	bool _mirror = false;
	/** +12 of CBehaviorQueue: time since the move was last tried or started */
	uint32 _timer = 0;

	bool canStart(uint32 elapsed, uint32 randomMax) const;
	/** +24 of CBehaviorQueue (EnableMove): bit 1 of _flags, set when the queue is disabled */
	bool isEnabled() const { return !(_flags & 1); }
	void setEnabled(bool enabled) { if (enabled) _flags &= ~1; else _flags |= 1; }
	BehaviorMove() = default;
	BehaviorMove(GameVar *subvar, Scene *sc, int *delay);
};

struct BehaviorAnim {
	int _staticsId;
	int _flags;
	Common::Array<BehaviorMove> _behaviorMoves;

	BehaviorAnim();
	BehaviorAnim(GameVar *var, Scene *sc, AniObject *ani, int *minDelay);
};

struct BehaviorAni {
	AniObject *_ani;
	int _staticsId;
	int _counter;
	int _counterMax;
	int _flags;
	int _subIndex;
	int _animsCount;
	Common::Array<BehaviorAnim> _behaviorAnims;
	int16 _objectId = 0;
	int16 _sourceSceneId = 0;
	BehaviorMove *_activeMove = nullptr;

	BehaviorAni() { clear(); }
	/** CBehaviorAni::CBehaviorAni (F49EC): the animation is found as in AddAni (F48D4) */
	BehaviorAni(Scene *scene, const XmlNode &node);

	void clear();
	BehaviorMove &addMove(int16 staticsId);
	bool update(uint32 elapsed, Scene *scene, bool behavered);
	/** CBehaviorAni::CanMove (F2FC4) */
	bool canMove(Scene *scene, bool behavered) const;
	/** CBehaviorAni::TryStartMove (F306E) */
	bool tryStartMove(int staticsId, const BehaviorMove &move, Scene *scene);
	/** CBehaviorAni::IsBehavered (F2F88) */
	bool isBehavered() const;
	/** CBehaviorAni::ResetTimer (F2DE0), also ResetTimerForItem (F2E40) */
	void resetTimer();
	/** CBehaviorAni::Stop(scene, flag) (F2F08) */
	void stop(Scene *scene, bool stopQueues);
	void initAmbientBehavior(GameVar *var, Scene *sc);
	void initObjectBehavior(GameVar *var, Scene *sc, AniObject *ani);
};

// A scene can schedule the same shared sound with different delays and chances.
struct BehaviorSound {
	uint16 _soundId;
	uint32 _delay;
	uint32 _percent;
	uint32 _elapsed;
	bool _loop;
	bool _enabled;

	BehaviorSound() : _soundId(0), _delay(0), _percent(0), _elapsed(0), _loop(false), _enabled(false) {}
	/** CBehaviorSound::CBehaviorSound(scene, node) (F3850) */
	BehaviorSound(Scene *scene, const XmlNode &node);
	/** CBehaviorSound::Enable (F34E4) and IsEnabled (F34E0) */
	void enable(bool enable) { _enabled = enable; }
	bool isEnabled() const { return _enabled; }
	/** CBehaviorSound::SetXmlData (F34C8) */
	void setXmlData(const XmlNode &node);
	/** CBehaviorSound::Stop (F4010) */
	void stop();
	bool update(uint32 elapsed);
};

class BehaviorController : public CObject {
	friend struct LoadDump;
	Common::Array<BehaviorAni> _behaviors;
	Common::Array<BehaviorSound> _sounds;
	Common::Array<BehaviorSound> _music;
	Scene *_scene;
	bool _isActive;
	void updateSounds(uint32 elapsed);

  public:
	BehaviorController();
	/** CBehaviorController::CBehaviorController(scene, node) (F4C0C) */
	BehaviorController(Scene *scene, const XmlNode &node);
	~BehaviorController() override;

	void clear();

	void initBehavior(Scene *scene, GameVar *var);

	void enableAllMusic();
	/** CBehaviorController::EnableSound (F3696): switches the sounds and the music tracks of the id */
	void enableSound(uint soundId, bool enable);
	/** CBehaviorController::GetBehaviorSound (F380A), GetBehaviorMusic (F382C) */
	BehaviorSound *getBehaviorSound(uint soundId);
	BehaviorSound *getBehaviorMusic(uint soundId);
	/** CBehaviorController::DisableAllMusic: stops the tracks and switches them off */
	void disableAllMusic();
	void onShow(Scene &scene);
	/** CBehaviorController::OnHide (F4020): the sounds of the behaviors stop */
	void onHide();
	bool update(uint32 elapsed = 1);
	/** CBehaviorController::OnSetQueue (F3774) and OnStartQueue (F3564) */
	void onSetQueue(int aniId);
	void onStartQueue();
	/** CBehaviorController::OnStartTalk (F3542) */
	void onStartTalk();
	/** CBehaviorController::IsBehaveredAni (F34E8) */
	bool isBehaveredAni() const;
	/** CBehaviorController::ResetTimer (F3586) */
	void resetTimer(int id);
	void updateBehavior(BehaviorAni &behaviorInfo, BehaviorAnim &entry);
	void updateStaticAniBehavior(AniObject &ani, int delay, const BehaviorAnim &beh);

	bool enableAni(AniObject *obj, int aniId, int quId, int flag);
	/** CBehaviorController::EnableAni -> CBehaviorAni::EnableMove */
	void enableMoves(AniObject *ani, int queueId, bool enable);

	void enableAllQueuesForAni(AniObject *ani, int flag);
	/** CBehaviorController::EnableAllQueuesForAni (F3664): the animation by its key */
	void enableAllQueuesForAni(uint key, bool enable);

	BehaviorMove *getAniQueue(AniObject *ani, int id1, int id2);
	/** CBehaviorController::GetAniQueue (F362C) */
	BehaviorMove *getAniQueue(int aniId, int queueId);
};

} // End of namespace NGI

#endif /* NGI_BEHAVIOR_H */
