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

#ifndef NGI_XMLWRITER_H
#define NGI_XMLWRITER_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/vector2.h"

namespace NGI {

// The XML text writer of the original: free functions that append to a string (FE94C..FF4E8)

/** XmlCreateHeader (FE94C): the text is the XML declaration */
void xmlCreateHeader(Common::String &text);
/** XmlOpenNodeWithAttr (FF438): `<NAME`, attributes follow */
void xmlOpenNodeWithAttr(Common::String &text, const Common::String &name);
/** XmlOpenNode (FF480): `<NAME>` */
void xmlOpenNode(Common::String &text, const Common::String &name);
/** XmlCloseNode (FF4E8): `</NAME>` */
void xmlCloseNode(Common::String &text, const Common::String &name);
/** XmlCloseNodeWithAttr (FE95C): `/>` */
void xmlCloseNodeWithAttr(Common::String &text);
/** XmlStartChildren (FE988): `>` after the attributes */
void xmlStartChildren(Common::String &text);

/** XmlSerializeU32 (FEA4C): printed with "%d" */
void xmlSerializeU32(Common::String &text, const Common::String &name, int value);
/** XmlSerializeInt (FEB08) */
void xmlSerializeInt(Common::String &text, const Common::String &name, int value);
/** XmlSerializeInt64 (FEBC4) */
void xmlSerializeInt64(Common::String &text, const Common::String &name, int64 value);
/** XmlSerializeFloat (FECBC): "%.3f" */
void xmlSerializeFloat(Common::String &text, const Common::String &name, float value);
/** XmlSerializeVector2 (FED78), Vector3 (FEE44), Vector4 (FEF1C): "%.3f %.3f ..." */
void xmlSerializeVector2(Common::String &text, const Common::String &name, const Vector2 &value);
void xmlSerializeVector3(Common::String &text, const Common::String &name, const Vector3 &value);
void xmlSerializeVector4(Common::String &text, const Common::String &name, const Vector4 &value);
/** XmlSerializeArrVector2 (FEFF8): every pair goes into the same buffer, so only the last stays */
void xmlSerializeArrVector2(Common::String &text, const Common::String &name, const Common::Array<Vector2> &value);
/** XmlSerializeString (FF118): the value is not escaped */
void xmlSerializeString(Common::String &text, const Common::String &name, const Common::String &value);

} // End of namespace NGI

#endif // NGI_XMLWRITER_H
