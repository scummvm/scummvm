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

#include "ngi/xmlwriter.h"

namespace NGI {

// the attribute helpers of the original all start the same way
static void appendAttr(Common::String &text, const Common::String &name, const Common::String &value) {
	if (!text.empty())
		text += " ";
	text += name + "=\"" + value + "\"";
}

// XmlCreateHeader (FE94C)
void xmlCreateHeader(Common::String &text) {
	text = "<?xml version=\"1.0\" encoding=\"windows-1251\"?>";
}

// XmlOpenNodeWithAttr (FF438)
void xmlOpenNodeWithAttr(Common::String &text, const Common::String &name) {
	if (!text.empty())
		text += "\n";
	text += "<" + name;
}

// XmlOpenNode (FF480)
void xmlOpenNode(Common::String &text, const Common::String &name) {
	if (!text.empty())
		text += "\n";
	text += "<" + name + ">";
}

// XmlCloseNode (FF4E8)
void xmlCloseNode(Common::String &text, const Common::String &name) {
	if (!text.empty())
		text += "\n";
	text += "</" + name + ">";
}

// XmlCloseNodeWithAttr (FE95C)
void xmlCloseNodeWithAttr(Common::String &text) {
	if (!text.empty())
		text += " ";
	text += "/>";
}

// XmlStartChildren (FE988)
void xmlStartChildren(Common::String &text) {
	if (!text.empty())
		text += " ";
	text += ">";
}

// XmlSerializeU32 (FEA4C)
void xmlSerializeU32(Common::String &text, const Common::String &name, int value) {
	appendAttr(text, name, Common::String::format("%d", value));
}

// XmlSerializeInt (FEB08)
void xmlSerializeInt(Common::String &text, const Common::String &name, int value) {
	appendAttr(text, name, Common::String::format("%d", value));
}

// XmlSerializeInt64 (FEBC4)
void xmlSerializeInt64(Common::String &text, const Common::String &name, int64 value) {
	appendAttr(text, name, Common::String::format("%lld", static_cast<long long>(value)));
}

// XmlSerializeFloat (FECBC)
void xmlSerializeFloat(Common::String &text, const Common::String &name, float value) {
	appendAttr(text, name, Common::String::format("%.3f", value));
}

// XmlSerializeVector2 (FED78)
void xmlSerializeVector2(Common::String &text, const Common::String &name, const Vector2 &value) {
	appendAttr(text, name, Common::String::format("%.3f %.3f", value.x, value.y));
}

// XmlSerializeVector3 (FEE44)
void xmlSerializeVector3(Common::String &text, const Common::String &name, const Vector3 &value) {
	appendAttr(text, name, Common::String::format("%.3f %.3f %.3f", value.x, value.y, value.z));
}

// XmlSerializeVector4 (FEF1C)
void xmlSerializeVector4(Common::String &text, const Common::String &name, const Vector4 &value) {
	appendAttr(text, name, Common::String::format("%.3f %.3f %.3f %.3f", value.x, value.y, value.z, value.w));
}

// XmlSerializeArrVector2 (FEFF8): no caller; only the last pair stays
void xmlSerializeArrVector2(Common::String &text, const Common::String &name, const Common::Array<Vector2> &value) {
	Common::String buffer;

	for (uint i = 0; i < value.size(); i++) {
		if (i == value.size() - 1)
			buffer = Common::String::format("%.3f %.3f", value[i].x, value[i].y);
		else
			buffer = Common::String::format("%.3f %.3f,", value[i].x, value[i].y);
	}
	appendAttr(text, name, buffer);
}

// XmlSerializeString (FF118)
void xmlSerializeString(Common::String &text, const Common::String &name, const Common::String &value) {
	appendAttr(text, name, value);
}

} // End of namespace NGI
