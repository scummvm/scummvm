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

#ifndef NGI_FULLPIPE_FRIEND_H
#define NGI_FULLPIPE_FRIEND_H

#include "common/array.h"
#include "common/str.h"

namespace NGI {

class XmlNode;

namespace Fullpipe {


// CFriend (0x18 bytes): a Facebook friend; the avatar texture (+20) is never made
class Friend {
public:
	/** CFriend::CFriend (19DA00) */
	Friend();
	/** CFriend::CFriend (19DA74) */
	Friend(const Common::String &name, const Common::String &id, const Common::String &url);

	/** CFriend::GetXmlData (19DB08) and SetXmlData (19DC28) */
	void getXmlData(Common::String &text) const;
	void setXmlData(const XmlNode &node);
	/** CFriend::Render (19DC94): the avatar, the picture PIC_FRIENDS_NO without one */
	void render(float x, float y, float z) const;
	/** CFriend::CreateTexture (19DD10): the avatar downloaded from the url of the friend */
	void createTexture(uint texture, uint width, uint height);

	/** CFriend::GetUrl (19DD54), GetId (19DD62), GetName (19DD70) */
	const Common::String &getUrl() const {
		return _url;
	}
	const Common::String &getId() const {
		return _id;
	}
	const Common::String &getName() const {
		return _name;
	}
	/** CFriend::GetUnlockedChapter (19DD7C), SetUnlockedChapter (19DD80): only the first one counts */
	int getUnlockedChapter() const {
		return _unlockedChapter;
	}
	void setUnlockedChapter(int chapter) {
		if (_unlockedChapter == -1)
			_unlockedChapter = chapter;
	}
	/** CFriend::IsShowing (19DD8C), SetShowing (19DD90) */
	bool isShowing() const {
		return _showing;
	}
	void setShowing(bool showing) {
		_showing = showing;
	}

private:
	Common::String _name; // +0
	Common::String _id; // +4
	Common::String _url; // +8
	int _unlockedChapter = -1; // +12
	bool _showing = false; // +16
};

/** CSettings::m_friends (2ED2B0): the friends of the profile; nothing fills it (D122) */
Common::Array<Friend *> &settingsFriends();

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_FRIEND_H
