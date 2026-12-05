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

namespace NGI {

// CSettings (19EB48), CGame +112: flag bytes only, no settings file and no purchases
class Settings {
public:
	Settings() : _saving(true), _sendNotif(true), _reviewState(false), _isFull(true), _isCompleted(false), _debugPurchase(false) {}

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

	// CBaseSettings +28: saving is on (CBaseSettings::SetSaving saves first when it goes off)
	bool getSaving() const {
		return _saving;
	}

	void setSavingFlag(bool saving) {
		_saving = saving;
	}

	// CSettings +36
	bool getSendNotif() const {
		return _sendNotif;
	}

	// CSettings::SetSendNotif (19DF16), PP_cancelAllNotifications is not ported
	void setSendNotif(bool send) {
		_sendNotif = send;
	}

private:
	bool _saving; // +28
	bool _sendNotif; // +36
	bool _reviewState; // +37
	bool _isFull; // +38
	bool _isCompleted; // +39
	bool _debugPurchase; // +40
};

} // End of namespace NGI

#endif
