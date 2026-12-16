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

#ifndef NGI_FULLPIPE_SETTINGS_H
#define NGI_FULLPIPE_SETTINGS_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/basesettings.h"

namespace NGI {

namespace Fullpipe {

/** CPlayer (19DD94): a profile with the time of its last save, +12 */
class Player : public BasePlayer {
public:
	/** CPlayer::CPlayer (19DD94) */
	explicit Player(int index);

	/** CPlayer::CleanXml (19D91C), SetXmlData (19D944), GetXmlData (19D96C) */
	void cleanXml() override;
	void setXmlData(const XmlNode &node) override;
	void getXmlData(Common::String &text) override;

	Common::String _time;
};

// CSettings (19EB48), CGame +112: flags, settings file, profiles and product ids; no friends
class Settings : public BaseSettings {
public:
	/** CSettings::CSettings (19EB48), the profiles are made here */
	explicit Settings(int players = 1);

	/** CSettings::CleanXml (19F394): the profiles, the help, the reviews; the game is not completed */
	void cleanXml() override;
	/** CSettings::GetXmlData (19E14C) and SetXmlData (19EC8C) */
	void getXmlData(Common::String &text) override;
	void setXmlData(const XmlNode &node) override;
	using BaseSettings::save;
	using BaseSettings::load;
	/** CSettings::Save (19F138): the scene, the game and the managers save, if the saving is on */
	void save() override;
	/** CSettings::GetCurSavePath (19E4EC): Player or temp */
	Common::String getCurSavePath(bool temp) override;
	/** CSettings::GetPlayerSavePath (19E590): the folder of the profile when it has a time */
	Common::String getPlayerSavePath(int index) override;
	/** CSettings::PreSave (19F130) and PreLoad (19F206): the saves of the base */
	void preSave() { BaseSettings::save(); }
	void preLoad() { BaseSettings::load(); }

	// CSettings::GetReviewState (19DEA4)
	bool getReviewState() const {
		return _reviewState;
	}

	// CSettings::GetIsFull (19DEAA)
	bool getIsFull() const {
		return _isFull;
	}

	// CSettings::GetIsCompleted (19DEB0)
	bool getIsCompleted() const {
		return _isCompleted;
	}

	// CSettings::IsDebugPurchase (19DEB6)
	bool isDebugPurchase() const {
		return _debugPurchase;
	}

	// CSettings::SetReviewState (19DEBC)
	void setReviewState(bool state) {
		_reviewState = state;
	}

	// CSettings::SetIsCompleted (19DEF8)
	void setIsCompleted(bool completed) {
		_isCompleted = completed;
	}

	// CSettings::SetDebugPurchase (19DEFE)
	void setDebugPurchase(bool debug) {
		_debugPurchase = debug;
	}

	// CSettings::SetIsFull (19DF04)
	void setIsFull(bool full) {
		setDebugPurchase(false);
		_isFull = full;
	}

	// CSettings +36
	bool getSendNotif() const {
		return _sendNotif;
	}

	// CSettings::SetSendNotif (19DF16), PP_cancelAllNotifications is not ported
	void setSendNotif(bool send) {
		_sendNotif = send;
	}

	/** CSettings::GetUnlockId (19DFDC): the product of the full version */
	Common::String getUnlockId() const;
	/** CSettings::GetAdditionalUnlockId (19E00C): the products 1 ... 3 */
	Common::String getAdditionalUnlockId(int num) const;
	/** CSettings::GetAdditionalPurchaseNum (19E070): -1 for another product */
	int getAdditionalPurchaseNum(const Common::String &productId) const;
	/** CSettings::GetTimeForSave (19DF28): the time of the profile, empty without one */
	Common::String getTimeForSave(int index) const;
	/** CSettings::IsReviewedOnScene (19DEC2) and SetReviewedOnScene (19F034) */
	bool isReviewedOnScene(uint sceneId) const;
	void setReviewedOnScene(uint sceneId);
	/** CSettings::IsChapterUnlocked (19E0C4), GetFirstLockedChapter (19E0E0): -1 for none */
	bool isChapterUnlocked(int chapter) const;
	int getFirstLockedChapter() const;
	/** CSettings::IsGCCanceled (19E10C) */
	bool isGCCanceled() const {
		return _gcCanceled;
	}

private:
	bool _sendNotif; // +36
	bool _reviewState; // +37
	bool _isFull; // +38
	bool _isCompleted; // +39
	bool _debugPurchase; // +40
	/** +56: the scenes that asked for a review, ascending */
	Common::Array<uint> _reviewedScenes;
	bool _gcCanceled; // +80
	/** CSettings::m_split and m_unlock_chapters: statics of the original */
	bool _split;
	bool _unlockChapters[10];
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif
