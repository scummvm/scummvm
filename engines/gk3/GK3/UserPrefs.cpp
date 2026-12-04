/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

#include "gk3/GK3/UserPrefs.h"

#include "common/memstream.h"

#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

UserPrefs::UserPrefs() {
	// Some section names contain characters that INI files normally don't allow (e.g. "Engine\Hardware").
	mIni.allowNonEnglishCharacters();
}

void UserPrefs::Load(const Common::String &text) {
	mIni.clear();

	Common::MemoryReadStream stream(reinterpret_cast<const byte *>(text.c_str()), text.size());
	if (!mIni.loadFromStream(stream)) {
		mIni.clear();
	}
}

Common::String UserPrefs::Serialize() {
	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	mIni.saveToStream(stream);
	return Common::String(reinterpret_cast<const char *>(stream.getData()), stream.size());
}

int UserPrefs::GetInt(const Common::String &section, const Common::String &key, int defaultValue) const {
	Common::String value;
	return mIni.getKey(key, section, value) ? StringUtil::ToInt(value) : defaultValue;
}

float UserPrefs::GetFloat(const Common::String &section, const Common::String &key, float defaultValue) const {
	Common::String value;
	return mIni.getKey(key, section, value) ? StringUtil::ToFloat(value) : defaultValue;
}

bool UserPrefs::GetBool(const Common::String &section, const Common::String &key, bool defaultValue) const {
	Common::String value;
	return mIni.getKey(key, section, value) ? StringUtil::ToBool(value) : defaultValue;
}

void UserPrefs::Set(const Common::String &section, const Common::String &key, int value) {
	mIni.setKey(key, section, Common::String::format("%d", value));
}

void UserPrefs::Set(const Common::String &section, const Common::String &key, float value) {
	mIni.setKey(key, section, Common::String::format("%f", value));
}

void UserPrefs::Set(const Common::String &section, const Common::String &key, bool value) {
	mIni.setKey(key, section, value ? "true" : "false");
}

} // namespace GK3
