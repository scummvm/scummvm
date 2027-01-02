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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "gk3/Engine/Math/MathUtil.h"
#include "math/vector4d.h"
#include "math/vector3d.h"
#include "math/vector2d.h"
#include "gk3/Engine/IO/Ini/Ini.h"

#include "common/tokenizer.h"

#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

float IniKeyValue::GetValueAsFloat() const {
	return StringUtil::ToFloat(value);
}

int IniKeyValue::GetValueAsInt() const {
	return StringUtil::ToInt(value);
}

bool IniKeyValue::GetValueAsBool() const {
	return StringUtil::ToBool(value);
}

Math::Vector2d IniKeyValue::GetValueAsVector2() const {
	return MathUtil::ParseVector2(value);
}

Math::Vector3d IniKeyValue::GetValueAsVector3() const {
	return MathUtil::ParseVector3(value);
}

Math::Vector4d IniKeyValue::GetValueAsVector4() const {
	return MathUtil::ParseVector4(value);
}

Color32 IniKeyValue::GetValueAsColor32() const {
	// Assume string form of R/G/B
	size_t firstSlashIndex = value.find('/');
	if (firstSlashIndex == Common::String::npos) {
		return Color32::Black;
	}
	size_t secondSlashIndex = value.find('/', firstSlashIndex + 1);
	if (secondSlashIndex == Common::String::npos) {
		return Color32::Black;
	}

	// Split at slashes.
	Common::String firstNum = value.substr(0, firstSlashIndex);
	Common::String secondNum = value.substr(firstSlashIndex + 1, secondSlashIndex - firstSlashIndex - 1);
	Common::String thirdNum = value.substr(secondSlashIndex + 1, Common::String::npos);

	// Convert to number and return.
	return Color32(StringUtil::ToInt(firstNum), StringUtil::ToInt(secondNum), StringUtil::ToInt(thirdNum));
}

Rect IniKeyValue::GetValueAsRect() const {
	// We assume the string form of {4.23, 5.23, 10.04, 5.23}
	// Values are in order of x1, z1, x2, z2 for two points.
	// First, let's get rid of the braces.
	Common::String noBraces = value;
	if (value.size() >= 2 && value.firstChar() == '{' && value.lastChar() == '}') {
		noBraces = value.substr(1, value.size() - 2);
	}

	// Split into 4 elements, divided by commas.
	// In at least one instance, errant commas can trip this up, so discard empty elements.
	Common::Array<Common::String> elements = Common::StringTokenizer(noBraces, ",").split();
	if (elements.size() < 4) {
		return Rect();
	}

	// Convert to numbers and return.
	Math::Vector2d p1(StringUtil::ToFloat(elements[0]), StringUtil::ToFloat(elements[1]));
	Math::Vector2d p2(StringUtil::ToFloat(elements[2]), StringUtil::ToFloat(elements[3]));
	return Rect(p1, p2);
}

Common::HashMap<Common::String, IniKeyValue> IniSection::GetAsMap() const {
	Common::HashMap<Common::String, IniKeyValue> map;
	for (auto &line : lines) {
		for (auto &entry : line.entries) {
			map[entry.key] = entry;
		}
	}
	return map;
}

} // namespace GK3
