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
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/friend.h"

namespace NGI {

// CFriend::CFriend (19DA00)
Friend::Friend() {
}

// CFriend::CFriend (19DA74)
Friend::Friend(const Common::String &name, const Common::String &id, const Common::String &url) : _name(name), _id(id), _url(url) {
}

// CFriend::GetXmlData (19DB08)
void Friend::getXmlData(Common::String &text) const {
	xmlOpenNodeWithAttr(text, "FB_FRIEND");
	xmlSerializeString(text, "name", _name);
	xmlSerializeString(text, "id", _id);
	xmlSerializeString(text, "url", _url);
	xmlSerializeInt(text, "chapter", _unlockedChapter);
	xmlCloseNodeWithAttr(text);
}

// CFriend::SetXmlData (19DC28)
void Friend::setXmlData(const XmlNode &node) {
	_name = node.attrStr("name", "");
	_id = node.attrStr("id", "");
	_url = node.attrStr("url", "");
	_unlockedChapter = node.attrInt("chapter", 0);
}

// CFriend::Render (19DC94): the avatar texture is never made, so the placeholder is drawn
void Friend::render(float x, float y, float z) const {
	warning("STUB/untested: CFriend::Render: the avatar texture is not ported");

	Scene *scene = g_ngi->findScene(SC_FB_FRIENDS);
	PictureObject *picture = scene ? scene->findPictureObjectById(PIC_FRIENDS_NO, 0) : nullptr;
	if (picture)
		picture->renderAtPos(static_cast<int>(x), static_cast<int>(y));
}

// CFriend::CreateTexture (19DD10): the original makes the texture (+20) of a downloaded avatar here
void Friend::createTexture(uint texture, uint width, uint height) {
	if (texture != 0)
		warning("STUB/untested: CFriend::CreateTexture: the avatar texture is not ported");
}

// CSettings::m_friends (2ED2B0)
Common::Array<Friend *> &settingsFriends() {
	static Common::Array<Friend *> friends;
	return friends;
}

} // End of namespace NGI
