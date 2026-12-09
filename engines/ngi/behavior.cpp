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

#include "ngi/ngi.h"

#include "ngi/objects.h"
#include "ngi/behavior.h"
#include "ngi/statics.h"
#include "ngi/messages.h"
#include "ngi/xmlnode.h"

namespace NGI {

BehaviorController::BehaviorController() {
	_scene = nullptr;
	_isActive = true;
}

BehaviorController::~BehaviorController() {
	clear();
}

void BehaviorController::clear() {
	_behaviors.clear();
	_sounds.clear();
	_music.clear();
}

// CBehaviorController::CBehaviorController (F4C0C)
BehaviorController::BehaviorController(Scene *scene, const XmlNode &node) : _scene(scene), _isActive(true) {
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		if (child.name() == "BHVR_ANI") {
			_behaviors.push_back(BehaviorAni(scene, child));
		} else if (child.name() == "BHVR_SOUND" || child.name() == "BHVR_MUSIC") {
			// some scenes keep an unfinished entry with an empty id: it never plays (percent 0)
			if (!*child.attrStr("id", ""))
				continue;
			(child.name() == "BHVR_MUSIC" ? _music : _sounds).push_back(BehaviorSound(scene, child));
		}
	}
}

// CBehaviorController::EnableAllMusic (F36E4)
void BehaviorController::enableAllMusic() {
	for (BehaviorSound &track : _music)
		track.enable(true);
}

// CBehaviorController::DisableAllMusic (F4040)
void BehaviorController::disableAllMusic() {
	for (BehaviorSound &track : _music) {
		track.stop();
		track.enable(false);
	}
}

// CBehaviorController::GetBehaviorSound (F380A)
BehaviorSound *BehaviorController::getBehaviorSound(uint soundId) {
	for (BehaviorSound &sound : _sounds) {
		if (sound._soundId == soundId)
			return &sound;
	}
	return nullptr;
}

// CBehaviorController::GetBehaviorMusic (F382C)
BehaviorSound *BehaviorController::getBehaviorMusic(uint soundId) {
	for (BehaviorSound &track : _music) {
		if (track._soundId == soundId)
			return &track;
	}
	return nullptr;
}

// CBehaviorController::EnableSound (F3696)
void BehaviorController::enableSound(uint soundId, bool enable) {
	for (BehaviorSound &sound : _sounds) {
		if (sound._soundId == soundId)
			sound.enable(enable);
	}
	for (BehaviorSound &track : _music) {
		if (track._soundId == soundId)
			track.enable(enable);
	}
}

// CBehaviorAni::CBehaviorAni (F49EC)
BehaviorAni::BehaviorAni(Scene *scene, const XmlNode &node) {
	clear();
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	_flags = node.attrInt("flags", 0);
	_sourceSceneId = scene->_sceneId;
	if (*node.attrStr("scene", ""))
		_sourceSceneId = static_cast<int16>(ids.find(node.attrStr("scene", "")));
	_objectId = static_cast<int16>(ids.find(node.attrStr("id", "")));
	// CBehaviorAni::AddAni (F48D4): FindAni of the source scene, the first entry only
	Scene *source = scene;
	if (*node.attrStr("scene", ""))
		source = g_ngi->findScene(_sourceSceneId);
	if (source)
		_ani = source->findAniObjectById(_objectId, 0);
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		if (child.name() != "BHVR_MOVE")
			continue;
		// an empty static is an unfinished entry (id 0, percent 0): it never starts
		BehaviorMove &move = addMove(static_cast<int16>(ids.find(child.attrStr("static", ""))));
		move._movementId = static_cast<int16>(ids.find(child.attrStr("id", "")));
		move._queueId = static_cast<int16>(ids.find(child.attrStr("queue", "")));
		move._delay = child.attrInt("delay", 0);
		move._percent = child.attrInt("percent", 0);
		if (!child.attrBool("enable", true))
			move._flags |= 1;
		move._mirror = child.attrBool("mirror", false);
	}
}

BehaviorMove &BehaviorAni::addMove(int16 staticsId) {
	// Keep XML order, including repeated groups for the same pose.
	if (_behaviorAnims.empty() || _behaviorAnims.back()._staticsId != staticsId) {
		_behaviorAnims.push_back(BehaviorAnim());
		_behaviorAnims.back()._staticsId = staticsId;
	}
	Common::Array<BehaviorMove> &moves = _behaviorAnims.back()._behaviorMoves;
	moves.push_back(BehaviorMove());
	return moves.back();
}

// CBehaviorController::OnHide (F4020)
void BehaviorController::onHide() {
	for (uint i = 0; i < _sounds.size(); i++)
		_sounds[i].stop();
}

void BehaviorController::onShow(Scene &scene) {
	if (scene._putPrev) // CBehaviorController::OnShow: music only for a replacing scene (+37 == 0)
		return;
	for (int i = 0; i < g_ngi->_currSoundListCount; ++i) {
		SoundList &list = *g_ngi->_currSoundList1[i];
		for (int j = 0; j < list.getCount(); ++j) {
			Sound &sound = list.getSoundByIndex(j);
			if (sound.getFlags() != Sound::kMusic || !sound.isPlaying())
				continue;
			for (const BehaviorSound &track : _music)
				if (track._soundId == sound.getId() && track._enabled)
					return;
			sound.stop();
			return;
		}
	}
}

bool BehaviorMove::canStart(uint32 elapsed, uint32 randomMax) const {
	return !(_flags & 1) && (_delay <= 0 || elapsed >= (uint32)_delay) && _percent && g_ngi->_rnd.getRandomNumber(randomMax) <= _percent;
}

// CBehaviorAni::Stop(scene, flag) (F2F08): stops the movement and, if the flag allows, the queue
void BehaviorAni::stop(Scene *scene, bool stopQueues) {
	if (!_activeMove)
		return;
	if (_activeMove->_movementId) {
		if (_ani && _ani->_movement && _ani->_movement->_id == _activeMove->_movementId)
			_ani->stopMovement();
	} else if (_activeMove->_queueId != 0 && stopQueues) {
		MessageQueue *queue = scene ? scene->findMessageQueue(_activeMove->_queueId) : nullptr;
		if (queue)
			queue->stop(false);
	} else {
		return;
	}
	_activeMove = nullptr;
	resetTimer();
}

// CBehaviorAni::Update (F3110)
bool BehaviorAni::update(uint32 elapsed, Scene *scene, bool behavered) {
	if (!_ani)
		return false;
	if (canMove(scene, behavered)) {
		for (BehaviorAnim &anim : _behaviorAnims) {
			for (BehaviorMove &move : anim._behaviorMoves) {
				move._timer += elapsed;
				if (tryStartMove(anim._staticsId, move, scene)) {
					resetTimer();
					_activeMove = &move;
					return true;
				}
			}
		}
	} else if (_activeMove) {
		if (_activeMove->_movementId) {
			if (!_ani->_movement || _ani->_movement->_id != _activeMove->_movementId)
				_activeMove = nullptr;
		} else if (_activeMove->_queueId) {
			const MessageQueue *queue = scene->findMessageQueue(_activeMove->_queueId);
			if (queue && queue->_state == 0)
				_activeMove = nullptr;
		}
	}
	return false;
}

// CBehaviorAni::CanMove (F2FC4)
bool BehaviorAni::canMove(Scene *scene, bool behavered) const {
	if (_ani->_queue)
		return false;
	bool result = !_ani->_movement && (_ani->_flags & 4);
	if (_flags & 1)
		result &= !scene->isQueuesProcessed(true);
	if (_flags & 2)
		result &= !scene->isTalked(0);
	if (_flags & 12) {
		static bool warnedUntested = false;
		if (!warnedUntested)
			warning("STUB/untested: CBehaviorAni::CanMove flags 4 and 8 (no data of the game uses them)");
		warnedUntested = true;
	}
	if (_flags & 4)
		result &= !behavered;
	if (_flags & 8)
		result &= !scene->isAnyoneMoves();
	return _activeMove ? false : result;
}

// CBehaviorAni::TryStartMove (F306E)
bool BehaviorAni::tryStartMove(int staticsId, const BehaviorMove &move, Scene *scene) {
	if (!move.isEnabled() || move._timer < (uint32)move._delay)
		return false;
	const int curStatics = _ani->_statics ? _ani->_statics->_staticsId : 0;
	if (curStatics != staticsId || move._mirror != ((_ani->_flags & 8) != 0))
		return false;
	if (!move._percent || g_ngi->_rnd.getRandomNumber(99) > move._percent)
		return false;
	if (move._movementId) {
		_ani->startMovement(move._movementId, 0, -1);
		return true;
	}
	if (move._queueId) {
		runQueueByIdWithAni(_ani, move._queueId, kBehaviorQueue, scene);
		return true;
	}
	return false;
}

// CBehaviorAni::IsBehavered (F2F88)
bool BehaviorAni::isBehavered() const {
	return (_flags & 4) && _activeMove;
}

// CBehaviorAni::ResetTimer (F2DE0)
void BehaviorAni::resetTimer() {
	for (BehaviorAnim &anim : _behaviorAnims) {
		for (BehaviorMove &move : anim._behaviorMoves)
			move._timer = 0;
	}
}

// CBehaviorSound::CBehaviorSound (F3850)
BehaviorSound::BehaviorSound(Scene *, const XmlNode &node) {
	_soundId = static_cast<uint16>(g_ngi->_gameProject->_objectIds.find(node.attrStr("id", "")));
	_delay = node.attrInt("delay", 0);
	_percent = node.attrInt("percent", 0);
	_elapsed = 0;
	_loop = node.attrInt("flags", 0) != 0;
	_enabled = node.attrBool("enable", true);
}

// CBehaviorSound::SetXmlData (F34C8)
void BehaviorSound::setXmlData(const XmlNode &node) {
	_enabled = node.attrBool("enable", true);
}

// CBehaviorSound::Stop (F4010)
void BehaviorSound::stop() {
	g_ngi->_soundManager.stop(_soundId);
}

bool BehaviorSound::update(uint32 elapsed) {
	Sound *sound = g_ngi->findSound(_soundId);
	if (!sound)
		return false;
	if (sound->isPlaying())
		return true;
	_elapsed += elapsed;
	// The original roll is inclusive, so zero still matches one roll out of 100.
	if (!_enabled || _elapsed < _delay || g_ngi->_rnd.getRandomNumber(99) > _percent)
		return false;
	_elapsed = 0;
	sound->play(_loop);
	return sound->isPlaying();
}

void BehaviorController::updateSounds(uint32 elapsed) {
	for (BehaviorSound &sound : _sounds)
		sound.update(elapsed);

	bool musicPlaying = false;
	for (const BehaviorSound &track : _music) {
		Sound *sound = g_ngi->findSound(track._soundId);
		if (sound && sound->isPlaying()) {
			musicPlaying = true;
			break;
		}
	}
	for (BehaviorSound &track : _music) {
		if (musicPlaying)
			track._elapsed = 0;
		else
			musicPlaying = track.update(elapsed);
	}
}

void BehaviorController::initBehavior(Scene *sc, GameVar *var) {
	debugC(2, kDebugBehavior, "BehaviorController::initBehavior(%d, %s)", sc->_sceneId, transCyrillic(var->_varName));

	clear();
	_scene = sc;

	GameVar *behvar = var->getSubVarByName("BEHAVIOR");
	if (!behvar)
		return;

	debugC(3, kDebugBehavior, "BehaviorController::initBehavior. have Variable");

	for (GameVar *subvar = behvar->_subVars; subvar; subvar = subvar->_nextVarObj) {
		debugC(3, kDebugBehavior, "BehaviorController::initBehavior. subVar %s", transCyrillic(subvar->_varName));
		if (subvar->_varName == "AMBIENT") {
			_behaviors.push_back(BehaviorAni());
			_behaviors.back().initAmbientBehavior(subvar, sc);
		} else {
			AniObject *ani = sc->getStaticANIObject1ByName(subvar->_varName, -1);
			if (ani) {
				for (uint i = 0; i < sc->_aniObjects.size(); i++) {
					if (sc->_aniObjects[i]->_id == ani->_id) {
						_behaviors.push_back(BehaviorAni());
						BehaviorAni &behinfo = _behaviors.back();
						behinfo.initObjectBehavior(subvar, sc, ani);
						behinfo._ani = sc->_aniObjects[i];
					}
				}
			}
		}
	}
}

// CBehaviorController::OnSetQueue (F3774): a new queue stops what its behavior started
void BehaviorController::onSetQueue(int aniId) {
	for (BehaviorAni &beh : _behaviors) {
		if (beh._ani && beh._ani->_id == aniId)
			beh.stop(_scene, true);
	}
}

// CBehaviorController::OnStartQueue (F3564), CBehaviorAni::OnStartQueue (F305C): flag 1 stops
void BehaviorController::onStartQueue() {
	for (BehaviorAni &beh : _behaviors) {
		if (beh._flags & 1)
			beh.stop(_scene, true);
	}
}

// CBehaviorController::OnStartTalk (F3542), CBehaviorAni::OnStartTalk (F304A): flag 2 stops
void BehaviorController::onStartTalk() {
	for (BehaviorAni &beh : _behaviors) {
		if (beh._flags & 2)
			beh.stop(_scene, true);
	}
}

// CBehaviorController::IsBehaveredAni (F34E8)
bool BehaviorController::isBehaveredAni() const {
	for (const BehaviorAni &beh : _behaviors) {
		if (beh.isBehavered())
			return true;
	}
	return false;
}

// CBehaviorController::ResetTimer (F3586)
void BehaviorController::resetTimer(int id) {
	for (BehaviorAni &beh : _behaviors) {
		if (beh._ani && beh._ani->_id == id)
			beh.resetTimer();
	}
	for (BehaviorSound &sound : _sounds) {
		if (sound._soundId == id)
			sound._elapsed = 0;
	}
	for (BehaviorSound &track : _music) {
		if (track._soundId == id)
			track._elapsed = 0;
	}
}

bool BehaviorController::update(uint32 elapsed) {
	if (!_isActive)
		return false;
	const bool timedBehaviors = g_ngi->_gameVersion >= 201509;
	bool changed = false;

	debugC(6, kDebugBehavior, "BehaviorController::update()");
	for (BehaviorAni &beh : _behaviors) {
		if (timedBehaviors) {
			changed |= beh.update(elapsed, _scene, isBehaveredAni());
			continue;
		}

		if (!beh._ani) {
			beh._counter++;
			if (beh._counter >= beh._counterMax)
				updateBehavior(beh, beh._behaviorAnims[0]);

			continue;
		}

		if (beh._ani->_movement || !(beh._ani->_flags & 4) || (beh._ani->_flags & 2)) {
			beh._staticsId = 0;
			continue;
		}

		if (beh._ani->_statics->_staticsId == beh._staticsId) {
			beh._counter++;
			if (beh._counter >= beh._counterMax) {
				if (beh._subIndex >= 0 && !(beh._flags & 1) && beh._ani->_messageQueueId <= 0) {
					assert(beh._ani);
					updateStaticAniBehavior(*beh._ani, beh._counter, beh._behaviorAnims[beh._subIndex]);
				}
			}
		} else {
			beh._staticsId = beh._ani->_statics->_staticsId;
			beh._counter = 0;
			beh._subIndex = -1;

			for (int j = 0; j < beh._animsCount; j++)
				if (beh._behaviorAnims[j]._staticsId == beh._staticsId) {
					beh._subIndex = j;
					break;
				}

		}
	}
	if (timedBehaviors)
		updateSounds(elapsed);
	return changed;
}

void BehaviorController::updateBehavior(BehaviorAni &behaviorInfo, BehaviorAnim &entry) {
	debugC(7, kDebugBehavior, "BehaviorController::updateBehavior() moves: %d", entry._behaviorMoves.size());
	for (uint i = 0; i < entry._behaviorMoves.size(); i++) {
		BehaviorMove &bhi = entry._behaviorMoves[i];
		if (!(bhi._flags & 1)) {
			if (bhi._flags & 2) {
				MessageQueue *mq = new MessageQueue(bhi._messageQueue, 0, 1);

				mq->next();

				bhi._flags &= 0xFFFFFFFD;
			} else if (behaviorInfo._counter >= bhi._delay && bhi._percent && g_ngi->_rnd.getRandomNumber(32767) <= entry._behaviorMoves[i]._percent) {
				MessageQueue *mq = new MessageQueue(bhi._messageQueue, 0, 1);

				mq->next();

				behaviorInfo._counter = 0;
			}
		}
	}
}

void BehaviorController::updateStaticAniBehavior(AniObject &ani, int delay, const BehaviorAnim &beh) {
	debugC(6, kDebugBehavior, "BehaviorController::updateStaticAniBehavior(%s)", transCyrillic(ani._title));

	MessageQueue *mq = nullptr;

	if (beh._flags & 1) {
		uint rnd = g_ngi->_rnd.getRandomNumber(32767);
		uint runPercent = 0;
		for (uint i = 0; i < beh._behaviorMoves.size(); i++) {
			if (!(beh._behaviorMoves[i]._flags & 1) && beh._behaviorMoves[i]._percent) {
				if ((rnd >= runPercent && rnd <= runPercent + beh._behaviorMoves[i]._percent) || i == beh._behaviorMoves.size() - 1) {
					mq = new MessageQueue(beh._behaviorMoves[i]._messageQueue, 0, 1);
					break;
				}
				runPercent += beh._behaviorMoves[i]._percent;
			}
		}
	} else {
		for (const BehaviorMove &move : beh._behaviorMoves) {
			if (move.canStart(delay, 32767)) {
				mq = new MessageQueue(move._messageQueue, 0, 1);
				break;
			}
		}
	}

	if (mq) {
		mq->setObjectCopy(-1, ani._copyId);
		if (!mq->run(&ani)) {
			g_ngi->_globalMessageQueueList->deleteQueueById(mq->_id);
		}
	}
}

bool BehaviorController::enableAni(AniObject *obj, int aniId, int quId, int flag) {
	BehaviorMove *entry = getAniQueue(obj, aniId, quId);

	if (entry) {
		if (flag)
			entry->_flags &= 0xFFFFFFFE;
		else
			entry->_flags |= 1;
	} else
		return false;

	return true;
}

void BehaviorController::enableMoves(AniObject *ani, int queueId, bool enable) {
	for (BehaviorAni &behavior : _behaviors) {
		if (behavior._ani != ani)
			continue;
		for (BehaviorAnim &anim : behavior._behaviorAnims) {
			for (BehaviorMove &move : anim._behaviorMoves) {
				if (move._queueId != queueId && move._movementId != queueId)
					continue;
				if (enable)
					move._flags &= 0xFFFFFFFE;
				else
					move._flags |= 1;
			}
		}
	}
}

void BehaviorController::enableAllQueuesForAni(AniObject *ani, int flag) {
	for (uint i = 0; i < _behaviors.size(); i++) {
		BehaviorAni &beh = _behaviors[i];

		if (ani != beh._ani)
			continue;
		if (g_ngi->_gameVersion >= 201509) {
			// CBehaviorAni::EnableAllQueues (F3314): every move that has a queue
			for (BehaviorAnim &anim : beh._behaviorAnims) {
				for (BehaviorMove &move : anim._behaviorMoves) {
					if (move._queueId)
						move.setEnabled(flag != 0);
				}
			}
			continue;
		}
		if (flag)
			beh._flags &= 0xfffffffe;
		else
			beh._flags |= 1;
	}
}

// CBehaviorController::EnableAllQueuesForAni (F3664): the key of CBehaviorAni::GetAniId (F322C)
void BehaviorController::enableAllQueuesForAni(uint key, bool enable) {
	for (uint i = 0; i < _behaviors.size(); i++) {
		if (_behaviors[i]._ani && _behaviors[i]._ani->getKey() == key)
			enableAllQueuesForAni(_behaviors[i]._ani, enable);
	}
}

BehaviorMove *BehaviorController::getAniQueue(AniObject *ani, int id1, int id2) {
	for (uint i = 0; i < _behaviors.size(); i++) {
		if (_behaviors[i]._ani == ani) {
			for (uint j = 0; j < _behaviors[i]._behaviorAnims.size(); j++) {
				if (_behaviors[i]._behaviorAnims[j]._staticsId == id1) {
					for (uint k = 0; k < _behaviors[i]._behaviorAnims[j]._behaviorMoves.size(); k++) {
						BehaviorMove &move = _behaviors[i]._behaviorAnims[j]._behaviorMoves[k];
						if (move._queueId && move._queueId == id2)
							return &move;
					}
				}
			}
		}
	}

	return nullptr;
}

BehaviorMove *BehaviorController::getAniQueue(int aniId, int queueId) {
	for (BehaviorAni &behavior : _behaviors) {
		if (!behavior._ani || behavior._ani->_id != aniId)
			continue;
		for (BehaviorAnim &anim : behavior._behaviorAnims) {
			for (BehaviorMove &move : anim._behaviorMoves) {
				if (move._queueId == queueId)
					return &move;
			}
		}
		return nullptr;
	}

	return nullptr;
}

void BehaviorAni::clear() {
	_ani = nullptr;
	_staticsId = 0;
	_counter = 0;
	_counterMax = 0;
	_flags = 0;
	_subIndex = 0;
	_animsCount = 0;
	_activeMove = nullptr;
	_behaviorAnims.clear();
}

void BehaviorAni::initAmbientBehavior(GameVar *var, Scene *sc) {
	debugC(4, kDebugBehavior, "BehaviorAni::initAmbientBehavior(%s)", transCyrillic(var->_varName));

	clear();
	_animsCount = 1;
	_counterMax = -1;

	_behaviorAnims.push_back(BehaviorAnim());
	BehaviorAnim &bi = _behaviorAnims.back();

	int movesCount = var->getSubVarsCount();
	bi._behaviorMoves.reserve(movesCount);
	for (int i = 0; i < movesCount; i++) {
		int delay;
		bi._behaviorMoves.push_back(BehaviorMove(var->getSubVarByIndex(i), sc, &delay));
		BehaviorMove &move = bi._behaviorMoves.back();

		if (move._delay < _counterMax)
			_counterMax = move._delay;
	}
}

void BehaviorAni::initObjectBehavior(GameVar *var, Scene *sc, AniObject *ani) {
	Common::String s((char *)transCyrillic(var->_varName));
	debugC(4, kDebugBehavior, "BehaviorAni::initObjectBehavior(%s, %d, %s)", s.c_str(), sc->_sceneId, transCyrillic(ani->_title));

	clear();

	_animsCount = var->getSubVarsCount();
	_counterMax = -1;

	while (var->_varType == 2) {
		if (strcmp(var->_value.stringValue, "ROOT"))
			break;

		GameVar *v1 = g_ngi->getGameLoaderGameVar()->getSubVarByName("BEHAVIOR")->getSubVarByName(ani->getName());
		if (v1 == var)
			return;

		sc = g_ngi->findScene(ani->_sceneId);
		clear();
		var = v1;
		_animsCount = var->getSubVarsCount();
		_counterMax = -1;
	}

	for (int i = 0; i < _animsCount; i++) {
		int maxDelay = 0;

		_behaviorAnims.push_back(BehaviorAnim(var->getSubVarByIndex(i), sc, ani, &maxDelay));

		if (maxDelay < _counterMax)
			_counterMax = maxDelay;
	}
}

BehaviorAnim::BehaviorAnim() {
	_staticsId = 0;
	_flags = 0;
}

BehaviorAnim::BehaviorAnim(GameVar *var, Scene *sc, AniObject *ani, int *minDelay) {
	_staticsId = 0;

	*minDelay = 0xffffffff;

	int totalPercent = 0;
	_flags = 0;

	Statics *st = ani->getStaticsByName(var->_varName);
	if (st)
		_staticsId = st->_staticsId;

	int movesCount = var->getSubVarsCount();
	if (movesCount) {
		_behaviorMoves.reserve(movesCount);
		for (int i = 0; i < movesCount; i++) {
			GameVar *subvar = var->getSubVarByIndex(i);
			int delay = 0;

			_behaviorMoves.push_back(BehaviorMove(subvar, sc, &delay));
			BehaviorMove &move = _behaviorMoves.back();
			totalPercent += delay;

			if (move._delay < *minDelay)
				*minDelay = move._delay;
		}

		if (!*minDelay && totalPercent == 1000)
			_flags |= 1;
	}
}

BehaviorMove::BehaviorMove(GameVar *subvar, Scene *sc, int *delay) {
	_messageQueue = sc->getMessageQueueByName(subvar->_varName);
	if (_messageQueue)
		_queueId = _messageQueue->_queueId;

	GameVar *vart = subvar->getSubVarByName("dwDelay");
	if (vart)
		_delay = vart->_value.intValue;

	*delay = 0;
	vart = subvar->getSubVarByName("dwPercent");
	if (vart) {
		_percent = 0x7FFF * vart->_value.intValue / 1000;
		*delay = vart->_value.intValue;
	}

	vart = subvar->getSubVarByName("dwFlags");
	if (vart && vart->_varType == 2 && strstr(vart->_value.stringValue, "QDESC_AUTOSTART"))
		_flags |= 2;
}

} // End of namespace NGI
