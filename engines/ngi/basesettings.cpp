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

#include "common/config-manager.h"

#include "ngi/ngi.h"
#include "ngi/basesettings.h"
#include "ngi/dialogcontroller.h"
#include "ngi/pathmanager.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"

namespace NGI {

// CBaseSettings::CBaseSettings (ED41C)
BaseSettings::BaseSettings(int players) : _player(0), _firstRun(false), _saving(true) {
	if (!g_ngi->saveFiles().exist(getSavePath(false)))
		_firstRun = true;

	// sound 60 and music 30 of CGame until they are set; the volumes stay in the ConfMan (D60)
	const Common::String domain = ConfMan.getActiveDomainName();
	if (!ConfMan.hasKey("sfx_volume", domain))
		g_ngi->setSoundSetting(60);
	if (!ConfMan.hasKey("music_volume", domain))
		g_ngi->setMusicSetting(30);

	_localization = g_ngi->getResourceLocale(); // PP_GetLang
}

// CBaseSettings::~CBaseSettings (ED1AC)
BaseSettings::~BaseSettings() {
	for (uint i = 0; i < _players.size(); i++)
		delete _players[i];
}

// CBaseSettings::CleanXml (ED124)
void BaseSettings::cleanXml() {
	for (uint i = 0; i < _players.size(); i++)
		_players[i]->cleanXml();
}

// CBaseSettings::SaveXml (ED156)
void BaseSettings::saveXml(bool temp) {
	GObject::saveXml(temp);

	for (uint i = 0; i < _players.size(); i++)
		_players[i]->saveXml(temp);
}

// CBaseSettings::LoadXml (ED180)
void BaseSettings::loadXml(bool temp) {
	GObject::loadXml(temp);

	for (uint i = 0; i < _players.size(); i++)
		_players[i]->loadXml(temp);
}

// CBaseSettings::GetSavePath (ED3A8)
Common::String BaseSettings::getSavePath(bool temp) {
	return PathManager::globalSavePath() + "/" + "settings.sav";
}

// CBaseSettings::GetXmlData (ED50C)
void BaseSettings::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "SETTINGS");
	xmlSerializeU32(text, "player", _player);
	xmlSerializeU32(text, "sound", g_ngi->getSoundSetting());
	xmlSerializeU32(text, "music", g_ngi->getMusicSetting());
	xmlSerializeU32(text, "subtitles", g_ngi->dialogController().getRender());
	xmlSerializeString(text, "localization", _localization);
	xmlCloseNodeWithAttr(text);
}

// CBaseSettings::SetXmlData (ED66C)
void BaseSettings::setXmlData(const XmlNode &node) {
	_player = node.attrInt("player", 0);
	g_ngi->setSoundSetting(node.attrInt("sound", 60));
	g_ngi->setMusicSetting(node.attrInt("music", 30));
	g_ngi->dialogController().setRender(node.attrBool("subtitles", true));
	_localization = node.attrStr("localization", _localization.c_str());
}

// CBaseSettings::Save (ED264)
void BaseSettings::save() {
	if (_saving)
		g_ngi->saveXml(false);
}

// CBaseSettings::Load (ED27A)
void BaseSettings::load() {
	g_ngi->cleanXml(false);
	g_ngi->loadXml(false);
}

// CBaseSettings::GetCurSavePath (ED146)
Common::String BaseSettings::getCurSavePath(bool temp) {
	return getPlayerSavePath(_player);
}

// CBaseSettings::GetPlayerSavePath (ED320)
Common::String BaseSettings::getPlayerSavePath(int index) {
	return PathManager::projectPathInMyDoc(Common::String::format("Saves/%02d", index), "");
}

// CBaseSettings::SetCurPlayer (ED212)
void BaseSettings::setCurPlayer(int index) {
	_player = index;
	BaseSettings::saveXml(false);
}

// CBaseSettings::SetSaving (ED21E)
void BaseSettings::setSaving(bool saving) {
	if (!saving)
		save();

	_saving = saving;
}

// CBaseSettings::DeletePlayer (ED2C8)
void BaseSettings::deletePlayer(int index) {
	if (index <= 0 || index < static_cast<int>(_players.size())) {
		const Common::String path = getPlayerSavePath(index);

		if (!path.empty())
			g_ngi->saveFiles().deleteDirectory(path);
		// the original takes the profile of any index (a bad one is undefined there)
		if (index >= 0 && index < static_cast<int>(_players.size()))
			_players[index]->cleanXml();
	}
}

} // End of namespace NGI
