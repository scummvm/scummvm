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

#include "common/algorithm.h"

#include "ngi/ngi.h"
#include "ngi/dialogcontroller.h"
#include "ngi/pathmanager.h"
#include "ngi/scene.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/mobile/settings.h"

namespace NGI {

// CPlayer::CPlayer (19DD94)
Player::Player(int index) : BasePlayer(index) {
}

// CPlayer::CleanXml (19D91C)
void Player::cleanXml() {
	_time.clear();
}

// CPlayer::SetXmlData (19D944)
void Player::setXmlData(const XmlNode &node) {
	_time = node.attrStr("time", "");
}

// CPlayer::GetXmlData (19D96C)
void Player::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "PLAYER");
	xmlSerializeString(text, "time", _time);
	xmlCloseNodeWithAttr(text);
}

// CSettings::CSettings (19EB48)
Settings::Settings(int players) : BaseSettings(players), _sendNotif(true), _reviewState(false), _isFull(true), _isCompleted(false),
		_debugPurchase(false), _gcCanceled(false), _split(false) {
	for (int i = 0; i < players; i++)
		_players.push_back(new Player(i));

	for (int i = 0; i < 10; i++)
		_unlockChapters[i] = false;
}

// CSettings::CleanXml (19F394)
void Settings::cleanXml() {
	_isCompleted = false;
	BaseSettings::cleanXml();
	if (g_ngi->_help)
		g_ngi->_help->cleanXml();
	_reviewedScenes.clear();
}

// CSettings::GetXmlData (19E14C)
void Settings::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "SETTINGS");
	xmlSerializeU32(text, "player", _player);
	xmlSerializeU32(text, "sound", g_ngi->getSoundSetting());
	xmlSerializeU32(text, "music", g_ngi->getMusicSetting());
	xmlSerializeU32(text, "subtitles", g_ngi->dialogController().getRender());
	xmlSerializeU32(text, "reviewstate", _reviewState);
	xmlSerializeInt(text, "split", _split);
	xmlSerializeInt(text, "sendNotif", _sendNotif);

	// time_code: the full version is two bits among random ones
	uint32 code = ((g_ngi->_rnd.getRandomNumber(0x7FFFFFFF) << 16) | g_ngi->_rnd.getRandomNumber(0x7FFFFFFF)) & 0xFFF0F0FF;
	if (_isFull)
		code |= 0x10100;
	xmlSerializeU32(text, "time_code", static_cast<int>(code));
	xmlSerializeU32(text, "completed", _isCompleted);
	xmlSerializeU32(text, "debug", _debugPurchase);

	warnOnce("PP_GC_IsAuthorized (Game Center, no user is signed in)");
	_gcCanceled = true;
	xmlSerializeInt(text, "gc_canceled", _gcCanceled);
	xmlStartChildren(text);

	for (uint i = 0; i < _players.size(); i++)
		_players[i]->getXmlData(text);

	// the Facebook friends (CFriend, CSettings::m_friends) are not ported: none
	xmlOpenNode(text, "FB_FRIENDS");
	xmlCloseNode(text, "FB_FRIENDS");

	xmlOpenNode(text, "REVIEW_SCENES");
	for (uint i = 0; i < _reviewedScenes.size(); i++) {
		xmlOpenNodeWithAttr(text, "REVIEW_SCENE");
		xmlSerializeU32(text, "id", _reviewedScenes[i]);
		xmlCloseNodeWithAttr(text);
	}
	xmlCloseNode(text, "REVIEW_SCENES");
	xmlCloseNode(text, "SETTINGS");
}

// CSettings::SetXmlData (19EC8C)
void Settings::setXmlData(const XmlNode &node) {
	_player = node.attrInt("player", 0);
	g_ngi->setSoundSetting(node.attrInt("sound", 60));
	g_ngi->setMusicSetting(node.attrInt("music", 30));
	g_ngi->dialogController().setRender(node.attrBool("subtitles", true));
	_reviewState = node.attrBool("reviewstate", false);
	_isFull = (node.attrInt("time_code", 0) & 0xF0F00) == 0x10100;
	_isCompleted = node.attrBool("completed", false);
	_debugPurchase = node.attrBool("debug", false);
	_split = node.attrBool("split", false);
	_unlockChapters[0] = _split;
	_sendNotif = node.attrBool("sendNotif", false);
	_gcCanceled = node.attrBool("gc_canceled", false);

	// the profile has the index of the child node, as in the original
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "PLAYER" && i < _players.size())
			_players[i]->setXmlData(node[i]);
	}

	const XmlNode &friends = node["FB_FRIENDS"];
	for (uint i = 0; i < friends.childCount(); i++) {
		if (friends[i].name() == "FB_FRIEND")
			warnOnce("CFriend (the Facebook friends of CSettings::m_friends) is not ported");
	}

	const XmlNode &reviews = node["REVIEW_SCENES"];
	for (uint i = 0; i < reviews.childCount(); i++) {
		if (reviews[i].name() == "REVIEW_SCENE")
			setReviewedOnScene(reviews[i].attrInt("id", 0));
	}
}

// CSettings::Save (19F138): the managers' SaveXml(0) after the game are the save sections (D60)
void Settings::save() {
	if (!_saving)
		return;

	if (!g_ngi->_sceneStack.empty()) {
		if (Scene *scene = g_ngi->getSceneInStack(0))
			scene->updateRoamingsParams();
	}
	BaseSettings::save();
}

// CSettings::GetCurSavePath (19E4EC)
Common::String Settings::getCurSavePath(bool temp) {
	return PathManager::projectPathInMyDoc("", temp ? "temp" : "Player");
}

// CSettings::GetPlayerSavePath (19E590)
Common::String Settings::getPlayerSavePath(int index) {
	if (index >= 0 && index < static_cast<int>(_players.size()) && !static_cast<Player *>(_players[index])->_time.empty())
		return PathManager::projectPathInMyDoc(static_cast<Player *>(_players[index])->_time, "");

	return Common::String();
}

// CSettings::GetTimeForSave (19DF28)
Common::String Settings::getTimeForSave(int index) const {
	if (index >= 0 && index < static_cast<int>(_players.size()))
		return static_cast<Player *>(_players[index])->_time;

	return Common::String();
}

// CSettings::IsReviewedOnScene (19DEC2)
bool Settings::isReviewedOnScene(uint sceneId) const {
	return Common::find(_reviewedScenes.begin(), _reviewedScenes.end(), sceneId) != _reviewedScenes.end();
}

// CSettings::SetReviewedOnScene (19F034)
void Settings::setReviewedOnScene(uint sceneId) {
	if (isReviewedOnScene(sceneId))
		return;

	uint position = 0;
	while (position < _reviewedScenes.size() && _reviewedScenes[position] < sceneId)
		position++;
	_reviewedScenes.insert_at(position, sceneId);
}

// CSettings::GetUnlockId (19DFDC)
Common::String Settings::getUnlockId() const {
	return "com.absolutist.fullpipepremium.unlock";
}

// CSettings::GetAdditionalUnlockId (19E00C)
Common::String Settings::getAdditionalUnlockId(int num) const {
	Common::String id("com.absolutist.fullpipepremium.");
	switch (num) {
	case 1:
		id += "in15";
		break;
	case 2:
		id += "in5";
		break;
	case 3:
		id += "hint1consumable";
		break;
	default:
		break;
	}
	return id;
}

// CSettings::GetAdditionalPurchaseNum (19E070)
int Settings::getAdditionalPurchaseNum(const Common::String &productId) const {
	for (int num = 1; num != 4; num++) {
		if (getAdditionalUnlockId(num) == productId)
			return num;
	}
	return -1;
}

// CSettings::IsChapterUnlocked (19E0C4)
bool Settings::isChapterUnlocked(int chapter) const {
	return _unlockChapters[chapter];
}

// CSettings::GetFirstLockedChapter (19E0E0)
int Settings::getFirstLockedChapter() const {
	for (int i = 0; i < 10; i++) {
		if (!_unlockChapters[i])
			return i;
	}
	return -1;
}

} // End of namespace NGI
