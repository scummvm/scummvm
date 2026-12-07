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

#ifndef NGI_BASESETTINGS_H
#define NGI_BASESETTINGS_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/gobject.h"

namespace NGI {

/** CBasePlayer (ED0FC): a profile of the game, +8 its number */
class BasePlayer : public GObject {
public:
	explicit BasePlayer(int index) : _index(index) {}

	int _index;
};

/** CBaseSettings: the saves of the game (settings.sav), the profiles, the saving flag */
class BaseSettings : public GObject {
public:
	/** CBaseSettings::CBaseSettings (ED41C); the profiles are made by the derived class */
	explicit BaseSettings(int players);
	/** CBaseSettings::~CBaseSettings (ED1AC): the profiles go */
	~BaseSettings() override;

	/** CBaseSettings::CleanXml (ED124): every profile is cleaned */
	void cleanXml() override;
	/** CBaseSettings::SaveXml (ED156) and LoadXml (ED180): the object, then the profiles */
	void saveXml(bool temp) override;
	void loadXml(bool temp) override;
	/** CBaseSettings::GetSavePath (ED3A8): Saves/settings.sav */
	Common::String getSavePath(bool temp) override;
	/** CBaseSettings::GetXmlData (ED50C) and SetXmlData (ED66C) */
	void getXmlData(Common::String &text) override;
	void setXmlData(const XmlNode &node) override;

	// the save and load of the MFC archive stay visible
	using CObject::save;
	using CObject::load;
	/** CBaseSettings::Save (ED264): the game saves when the saving is on (slot 11) */
	virtual void save();
	/** CBaseSettings::Load (ED27A): the game cleans itself and loads (slot 12) */
	virtual void load();
	/** CBaseSettings::GetCurSavePath (ED146): the folder of the current profile (slot 13) */
	virtual Common::String getCurSavePath(bool temp);
	/** CBaseSettings::GetPlayerSavePath (ED320): Saves/NN (slot 14) */
	virtual Common::String getPlayerSavePath(int index);

	/** CBaseSettings::SetCurPlayer (ED212): the profile changes, the settings are saved */
	void setCurPlayer(int index);
	/** CBaseSettings::SetSaving (ED21E): the game is saved first when the saving goes off */
	void setSaving(bool saving);
	/** CBaseSettings::DeletePlayer (ED2C8): the folder and the state of the profile */
	void deletePlayer(int index);

	/** +28 */
	bool getSaving() const { return _saving; }

	int _player; // +8: the current profile
	/** +13: the settings file was not there at the start */
	bool _firstRun;
	/** +16, owned */
	Common::Array<BasePlayer *> _players;
	bool _saving; // +28
	Common::String _localization; // +32
};

} // End of namespace NGI

#endif // NGI_BASESETTINGS_H
