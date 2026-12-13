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
#include "ngi/xmlwriter.h"
#include "ngi/pilot7/framework.h"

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
	Scene *source = scene;
	if (*node.attrStr("scene", ""))
		source = g_ngi->findScene(static_cast<int16>(ids.find(node.attrStr("scene", ""))));
	// an unknown scene is a crash in the original
	if (source)
		addAni(source, ids.find(node.attrStr("id", "")));
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		if (child.name() != "BHVR_MOVE")
			continue;
		BehaviorMove move;
		move._staticId = ids.find(child.attrStr("static", ""));
		move._movementId = ids.find(child.attrStr("id", ""));
		move._queueId = ids.find(child.attrStr("queue", ""));
		move._delay = child.attrInt("delay", 0);
		move._percent = child.attrInt("percent", 0);
		move.setEnabled(child.attrBool("enable", true));
		move._mirror = child.attrBool("mirror", false);
		for (BehaviorAniItem &item : _items)
			item._moves.push_back(move);
	}
}

// CBehaviorAni::GetAniId (F322C)
uint BehaviorAni::getAniId() const {
	return _items.empty() ? 0 : _items[0]._ani->getKey();
}

// the queue of a copy, a clone under the key copy << 16 | queue (F48D4, F3378)
static void copyQueue(Scene *scene, uint key, uint queueId, uint copy) {
	if (scene->findMessageQueue(key))
		return;
	MessageQueue *source = scene->findMessageQueue(queueId);
	if (!source) {
		warning("CBehaviorAni: the queue %u of the copy %u is not in the scene", queueId, copy);
		return;
	}
	MessageQueue *queue = new MessageQueue(source, 0, 0);
	queue->checkId(key);
	queue->setObjectCopyAll(copy);
	scene->addQueue(queue, key);
}

// CBehaviorAni::AddAni (F48D4)
void BehaviorAni::addAni(Scene *scene, uint key) {
	AniObject *ani = scene->findAniObjectById(static_cast<int>(key & 0xFFFF), static_cast<int>(key >> 16));
	if (!ani)
		return;
	BehaviorAniItem item;
	item._ani = ani;
	if (!_items.empty()) {
		for (const BehaviorMove &first : _items[0]._moves) {
			BehaviorMove move = first;
			if (move._queueId != 0) {
				const uint queueKey = (static_cast<uint>(static_cast<uint16>(ani->_copyId)) << 16) | static_cast<uint>(move._queueId);
				copyQueue(scene, queueKey, move._queueId, static_cast<uint16>(ani->_copyId));
				move._queueId = queueKey;
			}
			item._moves.push_back(move);
		}
	}
	_items.push_back(item);
}

// CBehaviorAni::RemoveAni (F440C)
void BehaviorAni::removeAni(uint key) {
	for (uint i = 0; i < _items.size(); i++) {
		if (_items[i]._ani->getKey() == key) {
			_items.remove_at(i);
			return;
		}
	}
}

// CBehaviorAni::UpdateAll (F3378)
void BehaviorAni::updateAll(Scene *scene) {
	for (uint i = 1; i < _items.size(); i++) {
		BehaviorAniItem &item = _items[i];
		item._active = -1;
		for (uint j = 0; j < item._moves.size(); j++) {
			const BehaviorMove &first = _items[0]._moves[j];
			BehaviorMove &move = item._moves[j];
			move._staticId = first._staticId;
			move._movementId = first._movementId;
			move._delay = first._delay;
			move._percent = first._percent;
			move.setEnabled(first.isEnabled());
			move._mirror = first._mirror;
			move._timer = 0;
			// the item's own queue is tested, the first item's queue is copied
			if (move._queueId != 0) {
				const uint copy = static_cast<uint16>(item._ani->_copyId);
				const uint queueKey = (copy << 16) | static_cast<uint>(first._queueId);
				copyQueue(scene, queueKey, first._queueId, copy);
				move._queueId = queueKey;
			}
		}
	}
}

// CBehaviorAni::SetXmlData (F3B44)
void BehaviorAni::setXmlData(const XmlNode &node) {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	_flags = node.attrInt("flags", 0);
	if (_items.empty())
		return;
	_items[0]._active = -1;
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		if (child.name() != "BHVR_MOVE")
			continue;
		// the original writes at the index of the child
		if (i >= _items[0]._moves.size()) {
			warning("CBehaviorAni::SetXmlData: no move %u", i);
			continue;
		}
		BehaviorMove &move = _items[0]._moves[i];
		move._staticId = ids.find(child.attrStr("static", ""));
		move._movementId = ids.find(child.attrStr("id", ""));
		move._queueId = ids.find(child.attrStr("queue", ""));
		move._delay = child.attrInt("delay", 0);
		move._percent = child.attrInt("percent", 0);
		move.setEnabled(child.attrBool("enable", true));
		move._mirror = child.attrBool("mirror", false);
		move._timer = 0;
	}
}

// CBehaviorAni::GetQueue (F32B4)
BehaviorMove *BehaviorAni::getQueue(uint queueId) {
	for (BehaviorAniItem &item : _items) {
		for (BehaviorMove &move : item._moves) {
			if (static_cast<uint>(move._queueId) == queueId)
				return &move;
		}
	}
	return nullptr;
}

// CBehaviorAni::EnableMove (F324C)
void BehaviorAni::enableMove(uint id, bool enable) {
	for (BehaviorAniItem &item : _items) {
		for (BehaviorMove &move : item._moves) {
			if (static_cast<uint>(move._movementId) == id || static_cast<uint>(move._queueId) == id)
				move.setEnabled(enable);
		}
	}
}

// CBehaviorAni::EnableAllQueues (F3314)
void BehaviorAni::enableAllQueues(bool enable) {
	for (BehaviorAniItem &item : _items) {
		for (BehaviorMove &move : item._moves) {
			if (move._queueId != 0)
				move.setEnabled(enable);
		}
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

// CBehaviorController::OnShow (F42C6): music only for a replacing scene (+37 == 0)
void BehaviorController::onShow(Scene &scene) {
	if (scene._putPrev)
		return;
	if (g_ngi->_gameVersion >= 201501) {
		const int musicId = g_ngi->_soundManager.getCurrentMusId();
		if (!musicId)
			return;
		for (const BehaviorSound &track : _music) {
			if (track._soundId == musicId && track.isEnabled()) {
				if (Sound *sound = g_ngi->_soundManager.getSound(musicId))
					sound->setSceneId(_scene->_sceneId);
				return;
			}
		}
		g_ngi->_soundManager.stop(musicId);
		return;
	}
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
	for (uint i = 0; i < _items.size(); i++) {
		BehaviorAniItem &item = _items[i];
		if (item._active == -1)
			continue;
		const BehaviorMove &move = item._moves[item._active];
		if (move._movementId) {
			item._ani->stopMovementById(move._movementId);
		} else if (move._queueId != 0 && stopQueues) {
			MessageQueue *queue = scene->findMessageQueue(move._queueId);
			if (queue)
				queue->stop(false);
		} else {
			continue;
		}
		item._active = -1;
		resetTimerForItem(i);
	}
}

// CBehaviorAni::Update (F3110)
bool BehaviorAni::update(uint32 elapsed, Scene *scene, bool behavered) {
	bool started = false;
	for (uint i = 0; i < _items.size(); i++) {
		BehaviorAniItem &item = _items[i];
		if (canMove(i, scene, behavered)) {
			for (uint j = 0; j < item._moves.size(); j++) {
				BehaviorMove &move = item._moves[j];
				move._timer += elapsed;
				if (tryStartMove(i, move, scene)) {
					resetTimerForItem(i);
					item._active = j;
					started = true;
					break;
				}
			}
		} else if (item._active != -1) {
			const BehaviorMove &move = item._moves[item._active];
			if (move._movementId) {
				if (!item._ani->currMovement() || move._movementId != item._ani->_lastMovementId)
					item._active = -1;
			} else if (move._queueId) {
				const MessageQueue *queue = scene->findMessageQueue(move._queueId);
				if (queue && queue->_state == 0)
					item._active = -1;
			}
		}
	}
	return started;
}

// CBehaviorAni::CanMove (F2FC4)
bool BehaviorAni::canMove(uint item, Scene *scene, bool behavered) const {
	const AniObject *ani = _items[item]._ani;
	if (ani->_queue)
		return false;
	bool result = !ani->currMovement() && (ani->_flags & 4);
	if (_flags & 1)
		result &= !scene->isQueuesProcessed(true);
	if (_flags & 2)
		result &= !scene->isTalked(0);
	// flags 4 and 8: no BHVR_ANI of any build's data uses them
	if (_flags & 4)
		result &= !behavered;
	if (_flags & 8)
		result &= !scene->isAnyoneMoves();
	return _items[item]._active == -1 ? result : false;
}

// CBehaviorAni::TryStartMove (F306E)
bool BehaviorAni::tryStartMove(uint item, const BehaviorMove &move, Scene *scene) {
	AniObject *ani = _items[item]._ani;
	if (!move.isEnabled() || move._timer < (uint32)move._delay)
		return false;
	if (ani->getStaticsId() != move._staticId || move._mirror != ((ani->_flags & 8) != 0))
		return false;
	if (!move._percent || g_ngi->_rnd.getRandomNumber(99) > move._percent)
		return false;
	if (move._movementId) {
		ani->startMovement(move._movementId, 0, -1);
		return true;
	}
	if (move._queueId) {
		runQueueByIdWithAni(ani, move._queueId, kBehaviorQueue, scene);
		return true;
	}
	return false;
}

// CBehaviorAni::IsBehavered (F2F88)
bool BehaviorAni::isBehavered() const {
	if (!(_flags & 4))
		return false;
	for (const BehaviorAniItem &item : _items) {
		if (item._active != -1)
			return true;
	}
	return false;
}

// CBehaviorAni::ResetTimer (F2DE0)
void BehaviorAni::resetTimer() {
	for (BehaviorAniItem &item : _items) {
		for (BehaviorMove &move : item._moves)
			move._timer = 0;
	}
}

// CBehaviorAni::ResetTimerForItem (F2E40)
void BehaviorAni::resetTimerForItem(uint item) {
	if (item >= _items.size())
		return;
	for (BehaviorMove &move : _items[item]._moves)
		move._timer = 0;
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

// CBehaviorSound::IsBehavered (F406A): the sound plays in the scene, 0 is the current one
bool BehaviorSound::isBehavered(int sceneId) const {
	if (!sceneId)
		sceneId = g_ngi->getCurrentScene()->_sceneId;
	return g_ngi->_soundManager.isPlayed(_soundId, sceneId);
}

// CBehaviorSound::TryPlaySound (F40B4)
bool BehaviorSound::tryPlaySound(int sceneId) {
	// the roll is inclusive, so zero still matches one roll out of 100
	if (!_enabled || _elapsed < _delay || g_ngi->_rnd.getRandomNumber(99) > _percent)
		return false;
	debugC(1, kDebugBehavior, "CBehaviorSound::TryPlaySound(), %d, scene %d", _soundId, sceneId);
	// the original also asks for an active window (CRender +93), which is always set here
	if (g_ngi->_soundManager.isPaused(_soundId, 0))
		g_ngi->_soundManager.resume(_soundId);
	else if (!g_ngi->_soundManager.isPlayed(_soundId, sceneId))
		g_ngi->_soundManager.playInScene(sceneId, _soundId, _loop, -1.0f, -1.0f, 0);
	_elapsed = 0;
	return _enabled;
}

// CBehaviorSound::Update (F41D8)
bool BehaviorSound::update(uint32 elapsed, int sceneId) {
	if (!sceneId)
		sceneId = g_ngi->getCurrentScene()->_sceneId;
	if (g_ngi->_soundManager.isPlayed(_soundId, sceneId))
		return true;
	_elapsed += elapsed;
	return tryPlaySound(sceneId);
}

// CBehaviorController::IsBehaveredMusic (F408A)
bool BehaviorController::isBehaveredMusic(int sceneId) const {
	for (const BehaviorSound &track : _music) {
		if (track.isBehavered(sceneId))
			return true;
	}
	return false;
}

// CBehaviorController::UpdateSound (F420C)
void BehaviorController::updateSound(uint32 elapsed) {
	for (BehaviorSound &sound : _sounds)
		sound.update(elapsed);
}

// CBehaviorController::UpdateMusic (F4232): the music of the topmost scene that is no overlay
void BehaviorController::updateMusic(uint32 elapsed) {
	int sceneId = 0;
	for (int i = static_cast<int>(g_ngi->_sceneStack.size()) - 1; i >= 0; i--) {
		const Scene *scene = g_ngi->getSceneInStack(i);
		if (!scene->_putPrev) {
			sceneId = scene->_sceneId;
			break;
		}
	}
	for (BehaviorSound &track : _music) {
		if (isBehaveredMusic(sceneId) || _scene->_sceneId != sceneId)
			track._elapsed = 0;
		else
			track.update(elapsed, sceneId);
	}
}

void BehaviorController::initBehavior(Scene *sc, GameVar *var) {
	if (g_ngi->usesEngine2004()) {
		Pilot7::BehaviorController_initBehavior(this, sc, var);
		return;
	}

	// the default scene of doSetScene (40C680) clears with a null scene and a null var
	if (!sc || !var) {
		clear();
		_scene = sc;
		return;
	}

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

// CBehaviorController::AddAni (F4D98): the items whose first animation has the id of the key
void BehaviorController::addAni(uint key) {
	for (uint i = 0; i < _behaviors.size(); i++) {
		if (_behaviors[i].getAniId() == static_cast<uint16>(key))
			_behaviors[i].addAni(_scene, key);
	}
}

// CBehaviorController::RemoveAni (F44B4)
void BehaviorController::removeAni(uint key) {
	for (uint i = 0; i < _behaviors.size(); i++) {
		if (_behaviors[i].getAniId() == static_cast<uint16>(key))
			_behaviors[i].removeAni(key);
	}
}

// CBehaviorController::GetBehaviorAni (F37DC)
BehaviorAni *BehaviorController::getBehaviorAni(uint key) {
	for (BehaviorAni &beh : _behaviors) {
		if (beh.getAniId() == key)
			return &beh;
	}
	return nullptr;
}

// CBehaviorController::SetXmlData (F3EB4)
void BehaviorController::setXmlData(const XmlNode &node) {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		const Common::String &name = child.name();
		if (name == "BHVR_ANI") {
			BehaviorAni *beh = getBehaviorAni(ids.find(child.attrStr("id", "")));
			if (beh)
				beh->setXmlData(child);
		} else if (name == "BHVR_SOUND" || name == "BHVR_MUSIC") {
			const uint soundId = ids.find(child.attrStr("id", ""));
			BehaviorSound *sound = name == "BHVR_SOUND" ? getBehaviorSound(soundId) : getBehaviorMusic(soundId);
			if (sound)
				sound->setXmlData(child);
		}
	}
	for (BehaviorAni &beh : _behaviors)
		beh.updateAll(_scene);
}

// CBehaviorAni::GetXmlData (F38CC)
void BehaviorAni::getXmlData(Common::String &text) const {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	xmlSerializeString(text, "id", ids.findName(getAniId()));
	xmlSerializeU32(text, "flags", _flags);
	xmlStartChildren(text);
	if (_items.empty())
		return;
	for (const BehaviorMove &move : _items[0]._moves) {
		xmlOpenNodeWithAttr(text, "BHVR_MOVE");
		xmlSerializeString(text, "static", ids.findName(move._staticId));
		xmlSerializeString(text, "id", ids.findName(move._movementId));
		xmlSerializeString(text, "queue", ids.findName(move._queueId));
		xmlSerializeInt(text, "delay", move._delay);
		xmlSerializeInt(text, "percent", move._percent);
		xmlSerializeInt(text, "enable", move.isEnabled() ? 1 : 0);
		xmlSerializeInt(text, "mirror", move._mirror ? 1 : 0);
		xmlCloseNodeWithAttr(text);
	}
}

// CBehaviorSound::GetXmlData (F3CFC)
void BehaviorSound::getXmlData(Common::String &text) const {
	xmlSerializeString(text, "id", g_ngi->_gameProject->_objectIds.findName(_soundId));
	xmlSerializeInt(text, "enable", _enabled ? 1 : 0);
}

// CBehaviorController::GetXmlData (F3D74)
void BehaviorController::getXmlData(Common::String &text) const {
	for (const BehaviorAni &beh : _behaviors) {
		xmlOpenNodeWithAttr(text, "BHVR_ANI");
		beh.getXmlData(text);
		xmlCloseNode(text, "BHVR_ANI");
	}
	for (const BehaviorSound &sound : _sounds) {
		xmlOpenNodeWithAttr(text, "BHVR_SOUND");
		sound.getXmlData(text);
		xmlCloseNodeWithAttr(text);
	}
	for (const BehaviorSound &music : _music) {
		xmlOpenNodeWithAttr(text, "BHVR_MUSIC");
		music.getXmlData(text);
		xmlCloseNodeWithAttr(text);
	}
}

// CBehaviorController::OnSetQueue (F3774): a new queue stops what its behavior started
void BehaviorController::onSetQueue(uint key) {
	for (BehaviorAni &beh : _behaviors) {
		if (beh.getAniId() == key)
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
void BehaviorController::resetTimer(uint key) {
	for (BehaviorAni &beh : _behaviors) {
		if (beh.getAniId() == key)
			beh.resetTimer();
	}
	for (BehaviorSound &sound : _sounds) {
		if (sound._soundId == key)
			sound._elapsed = 0;
	}
	for (BehaviorSound &track : _music) {
		if (track._soundId == key)
			track._elapsed = 0;
	}
}

bool BehaviorController::update(uint32 elapsed) {
	if (!_isActive)
		return false;
	const bool timedBehaviors = g_ngi->_gameVersion >= 201501;
	bool changed = false;

	debugC(6, kDebugBehavior, "BehaviorController::update()");
	for (BehaviorAni &beh : _behaviors) {
		if (timedBehaviors) {
			changed |= beh.update(elapsed, _scene, isBehaveredAni());
			continue;
		}

		// BehaviorController::update (401760) compares the counters unsigned
		if (!beh._ani) {
			beh._counter++;
			if ((uint)beh._counter >= (uint)beh._counterMax)
				updateBehavior(beh, beh._behaviorAnims[0]);

			continue;
		}

		if (beh._ani->currMovement() || !(beh._ani->_flags & 4) || (beh._ani->_flags & 2)) {
			beh._staticsId = 0;
			continue;
		}

		if (beh._ani->currStatics()->_id == beh._staticsId) {
			beh._counter++;
			if ((uint)beh._counter >= (uint)beh._counterMax) {
				if (beh._subIndex >= 0 && !(beh._flags & 1) && beh._ani->_messageQueueId <= 0) {
					assert(beh._ani);
					updateStaticAniBehavior(*beh._ani, beh._counter, beh._behaviorAnims[beh._subIndex]);
				}
			}
		} else {
			beh._staticsId = beh._ani->currStatics()->_id;
			beh._counter = 0;
			beh._subIndex = -1;

			for (int j = 0; j < beh._animsCount; j++)
				if (beh._behaviorAnims[j]._staticsId == beh._staticsId) {
					beh._subIndex = j;
					break;
				}

		}
	}
	if (timedBehaviors) {
		updateSound(elapsed);
		updateMusic(elapsed);
	}
	return changed;
}

void BehaviorController::updateBehavior(BehaviorAni &behaviorInfo, BehaviorAnim &entry) {
	if (g_ngi->usesEngine2004()) {
		Pilot7::BehaviorController_updateBehavior(&behaviorInfo, entry);
		return;
	}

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
	if (g_ngi->usesEngine2004()) {
		Pilot7::BehaviorController_updateStaticAniBehavior(&ani, delay, beh);
		return;
	}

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
			g_ngi->_globalMessageQueueList->deleteQueueById(mq->_listId);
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

// CBehaviorController::EnableAni (F35F4)
void BehaviorController::enableAni(uint key, uint id, bool enable) {
	for (BehaviorAni &beh : _behaviors) {
		if (beh.getAniId() == key)
			beh.enableMove(id, enable);
	}
}

void BehaviorController::enableMoves(AniObject *ani, int queueId, bool enable) {
	if (g_ngi->_gameVersion >= 201501) {
		if (ani)
			enableAni(ani->getKey(), queueId, enable);
		return;
	}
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
	if (g_ngi->_gameVersion >= 201501) {
		if (ani)
			enableAllQueuesForAni(ani->getKey(), flag != 0);
		return;
	}
	for (uint i = 0; i < _behaviors.size(); i++) {
		BehaviorAni &beh = _behaviors[i];

		if (ani != beh._ani)
			continue;
		if (flag)
			beh._flags &= 0xfffffffe;
		else
			beh._flags |= 1;
	}
}

// CBehaviorController::EnableAllQueuesForAni (F3664): the key of CBehaviorAni::GetAniId (F322C)
void BehaviorController::enableAllQueuesForAni(uint key, bool enable) {
	for (uint i = 0; i < _behaviors.size(); i++) {
		if (_behaviors[i].getAniId() == key)
			_behaviors[i].enableAllQueues(enable);
	}
}

BehaviorMove *BehaviorController::getAniQueue(AniObject *ani, int id1, int id2) {
	for (uint i = 0; i < _behaviors.size(); i++) {
		if (g_ngi->_gameVersion >= 201501) {
			if (_behaviors[i]._items.empty() || _behaviors[i]._items[0]._ani != ani)
				continue;
			for (BehaviorMove &move : _behaviors[i]._items[0]._moves) {
				if (move._staticId == id1 && move._queueId && move._queueId == id2)
					return &move;
			}
			continue;
		}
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

// CBehaviorController::GetAniQueue (F362C)
BehaviorMove *BehaviorController::getAniQueue(uint key, uint queueId) {
	for (BehaviorAni &beh : _behaviors) {
		if (beh.getAniId() == key)
			return beh.getQueue(queueId);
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
	_behaviorAnims.clear();
	_items.clear();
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

		// the delays are unsigned in the exe (401400)
		if ((uint)move._delay < (uint)_counterMax)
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
		uint32 minDelay = 0;

		_behaviorAnims.push_back(BehaviorAnim(var->getSubVarByIndex(i), sc, ani, &minDelay));

		if (minDelay < (uint)_counterMax)
			_counterMax = minDelay;
	}
}

BehaviorAnim::BehaviorAnim() {
	_staticsId = 0;
	_flags = 0;
}

BehaviorAnim::BehaviorAnim(GameVar *var, Scene *sc, AniObject *ani, uint32 *minDelay) {
	_staticsId = 0;

	*minDelay = 0xffffffff;

	int totalPercent = 0;
	_flags = 0;

	Statics *st = ani->getStaticsByName(var->_varName);
	if (st)
		_staticsId = st->_id;

	int movesCount = var->getSubVarsCount();
	if (movesCount) {
		_behaviorMoves.reserve(movesCount);
		for (int i = 0; i < movesCount; i++) {
			GameVar *subvar = var->getSubVarByIndex(i);
			int delay = 0;

			_behaviorMoves.push_back(BehaviorMove(subvar, sc, &delay));
			BehaviorMove &move = _behaviorMoves.back();
			totalPercent += delay;

			if ((uint32)move._delay < *minDelay)
				*minDelay = move._delay;
		}

		if (!*minDelay && totalPercent == 1000)
			_flags |= 1;
	}
}

BehaviorMove::BehaviorMove(GameVar *subvar, Scene *sc, int *delay) {
	_messageQueue = sc->getMessageQueueByName(subvar->_varName);
	if (_messageQueue)
		_queueId = _messageQueue->_id;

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
