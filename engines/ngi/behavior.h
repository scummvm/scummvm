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
	/** +0 of CBehaviorMove (F49EC): the statics the move starts from (the XML layout) */
	int _staticId = 0;
	int _delay = 0;
	uint32 _percent = 0;
	int _flags = 0;
	int _movementId = 0;
	/** +8: the queue; the move of a copy has the key of its queue, copy << 16 | queue (F48D4) */
	int _queueId = 0;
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

/** BehaviorAniItem (F4734): one animation of a CBehaviorAni, with its own moves */
struct BehaviorAniItem {
	AniObject *_ani = nullptr;
	/** +4: the index of the move that runs, -1 for none */
	int _active = -1;
	Common::Array<BehaviorMove> _moves;
};

struct BehaviorAnim {
	int _staticsId;
	int _flags;
	Common::Array<BehaviorMove> _behaviorMoves;

	BehaviorAnim();
	BehaviorAnim(GameVar *var, Scene *sc, AniObject *ani, uint32 *minDelay);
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
	/** CBehaviorAni +0 (from 201509): the animation of the BHVR_ANI and its copies */
	Common::Array<BehaviorAniItem> _items;

	BehaviorAni() { clear(); }
	/** CBehaviorAni::CBehaviorAni (F49EC) */
	BehaviorAni(Scene *scene, const XmlNode &node);

	void clear();
	BehaviorMove &addMove(int16 staticsId);
	/** CBehaviorAni::GetXmlData (F38CC): the moves of the first item */
	void getXmlData(Common::String &text) const;
	/** CBehaviorAni::GetAniId (F322C): the key of the first animation, 0 without one */
	uint getAniId() const;
	/** CBehaviorAni::AddAni (F48D4): an item for the animation of the key */
	void addAni(Scene *scene, uint key);
	/** CBehaviorAni::RemoveAni (F440C) */
	void removeAni(uint key);
	/** CBehaviorAni::UpdateAll (F3378): the moves of the copies follow the first item */
	void updateAll(Scene *scene);
	/** CBehaviorAni::SetXmlData (F3B44): the moves of the first item by the index of the child */
	void setXmlData(const XmlNode &node);
	/** CBehaviorAni::GetQueue (F32B4) */
	BehaviorMove *getQueue(uint queueId);
	/** CBehaviorAni::EnableMove (F324C) */
	void enableMove(uint id, bool enable);
	/** CBehaviorAni::EnableAllQueues (F3314) */
	void enableAllQueues(bool enable);
	bool update(uint32 elapsed, Scene *scene, bool behavered);
	/** CBehaviorAni::CanMove (F2FC4), for one item */
	bool canMove(uint item, Scene *scene, bool behavered) const;
	/** CBehaviorAni::TryStartMove (F306E), for one item */
	bool tryStartMove(uint item, const BehaviorMove &move, Scene *scene);
	/** CBehaviorAni::IsBehavered (F2F88) */
	bool isBehavered() const;
	/** CBehaviorAni::ResetTimer (F2DE0) */
	void resetTimer();
	/** CBehaviorAni::ResetTimerForItem (F2E40) */
	void resetTimerForItem(uint item);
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
	/** CBehaviorSound::GetXmlData (F3CFC) */
	void getXmlData(Common::String &text) const;
	/** CBehaviorSound::SetXmlData (F34C8) */
	void setXmlData(const XmlNode &node);
	/** CBehaviorSound::Stop (F4010) */
	void stop();
	/** CBehaviorSound::IsBehavered (F406A) */
	bool isBehavered(int sceneId) const;
	/** CBehaviorSound::TryPlaySound (F40B4) */
	bool tryPlaySound(int sceneId);
	/** CBehaviorSound::Update (F41D8): the scene 0 is the current one */
	bool update(uint32 elapsed, int sceneId = 0);
};

class BehaviorController : public CObject {
	friend struct LoadDump;
	Common::Array<BehaviorAni> _behaviors;
	Common::Array<BehaviorSound> _sounds;
	Common::Array<BehaviorSound> _music;
	Scene *_scene;
	bool _isActive;

  public:
	BehaviorController();
	/** CBehaviorController::CBehaviorController(scene, node) (F4C0C) */
	BehaviorController(Scene *scene, const XmlNode &node);
	~BehaviorController() override;

	void clear();
	/** The items and the scene, for the pilot7 controller (pilot7/behavior.cpp) */
	Common::Array<BehaviorAni> &behaviors() { return _behaviors; }
	void setScene(Scene *scene) { _scene = scene; }

	virtual void initBehavior(Scene *scene, GameVar *var);
	/** CBehaviorController::AddAni, RemoveAni (F4D98, F44B4) */
	void addAni(uint key);
	void removeAni(uint key);
	/** CBehaviorController::GetXmlData (F3D74) */
	void getXmlData(Common::String &text) const;
	/** CBehaviorController::SetXmlData (F3EB4) */
	void setXmlData(const XmlNode &node);
	/** CBehaviorController::GetBehaviorAni (F37DC): the item whose first animation has the key */
	BehaviorAni *getBehaviorAni(uint key);

	void enableAllMusic();
	/** CBehaviorController::EnableSound (F3696): switches the sounds and the music tracks of the id */
	void enableSound(uint soundId, bool enable);
	/** CBehaviorController::GetBehaviorSound (F380A), GetBehaviorMusic (F382C) */
	BehaviorSound *getBehaviorSound(uint soundId);
	BehaviorSound *getBehaviorMusic(uint soundId);
	/** CBehaviorController::IsBehaveredMusic (F408A): a track plays in the scene */
	bool isBehaveredMusic(int sceneId) const;
	/** CBehaviorController::DisableAllMusic: stops the tracks and switches them off */
	void disableAllMusic();
	void onShow(Scene &scene);
	/** CBehaviorController::OnHide (F4020): the sounds of the behaviors stop */
	void onHide();
	bool update(uint32 elapsed = 1);
	/** CBehaviorController::UpdateSound, UpdateMusic (F420C, F4232) */
	void updateSound(uint32 elapsed);
	void updateMusic(uint32 elapsed);
	/** CBehaviorController::OnSetQueue (F3774) and OnStartQueue (F3564) */
	void onSetQueue(uint key);
	void onStartQueue();
	/** CBehaviorController::OnStartTalk (F3542) */
	void onStartTalk();
	/** CBehaviorController::IsBehaveredAni (F34E8) */
	bool isBehaveredAni() const;
	/** CBehaviorController::ResetTimer (F3586) */
	void resetTimer(uint key);
	virtual void updateBehavior(BehaviorAni &behaviorInfo, BehaviorAnim &entry);
	virtual void updateStaticAniBehavior(AniObject &ani, int delay, const BehaviorAnim &beh);
	/** The animation stays as it is for now (a talk holds it back) */
	virtual bool holdsStaticAni(const BehaviorAni &beh) { return false; }

	bool enableAni(AniObject *obj, int aniId, int quId, int flag);
	/** CBehaviorController::EnableAni (F35F4): the moves with the movement or queue id */
	void enableAni(uint key, uint id, bool enable);
	void enableMoves(AniObject *ani, int queueId, bool enable);

	void enableAllQueuesForAni(AniObject *ani, int flag);
	/** CBehaviorController::EnableAllQueuesForAni (F3664): the animation by its key */
	void enableAllQueuesForAni(uint key, bool enable);

	virtual BehaviorMove *getAniQueue(AniObject *ani, int id1, int id2);
	/** CBehaviorController::GetAniQueue (F362C): the key of the animation */
	BehaviorMove *getAniQueue(uint key, uint queueId);
};

} // End of namespace NGI

#endif /* NGI_BEHAVIOR_H */
