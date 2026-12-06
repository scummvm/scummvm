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

#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

namespace {

// The passed in string could be anything, probably a single number or a set of numbers. May have leading/trailing cruft, like braces.
// The goal is to get rid of all non-numeric leading/trailing characters, leaving just number data.
// Example input: "sjdd{ -20, 30, 200, 10 }]]]dsad"
// Example output: "-20, 30, 200, 10"
Common::String trimToNumbersOnly(const Common::String &string) {
	// Trim leading non-numeric values.
	// This is usually just '{', but could be anything.
	int firstNumIndex = -1;
	for (int i = 0; i < (int)string.size(); ++i) {
		// Also need to check '-' for symbol preceding negative numbers.
		// Also also need to check for '.' symbol for shorthand like ".42"
		if (Common::isDigit(string[i]) || string[i] == '-' || string[i] == '.') {
			firstNumIndex = i;
			break;
		}
	}

	// No numbers in this string, I guess? Can't do much with this.
	if (firstNumIndex == -1) {
		return Common::String();
	}

	// Trim trailing non-numeric values.
	// Usually just '}', but could be anything.
	Common::String noBraces = string.substr(firstNumIndex);
	while (!noBraces.empty() && !Common::isDigit(noBraces.lastChar())) {
		noBraces.deleteLastChar();
	}
	return noBraces;
}

// The passed in string is expected to represent a single number. But there may be cruft on either end.
// Guard against too many negative or decimals...perhaps due to typos.
void trimToValidNumberString(Common::String &numberString) {
	while (numberString.size() >= 2) {
		if ((numberString[0] == '-' && numberString[1] == '-') ||
			(numberString[0] == '.' && numberString[1] == '.')) {
			numberString.erase(0, 1);
		} else {
			break;
		}
	}
}

// Parses count (at most 4) comma-separated numbers. Returns false, leaving values untouched, if there aren't enough of them.
bool tryParse(const Common::String &string, float *values, int count) {
	// Get rid of all leading and trailing cruft - just numbers.
	Common::String workingString = trimToNumbersOnly(string);
	if (workingString.empty()) {
		return false;
	}

	// Split at the commas. If one is missing, this isn't the right form, so we fail.
	Common::String parts[4];
	size_t start = 0;
	for (int i = 0; i < count - 1; ++i) {
		size_t commaIndex = workingString.find(',', start);
		if (commaIndex == Common::String::npos) {
			return false;
		}
		parts[i] = workingString.substr(start, commaIndex - start);
		start = commaIndex + 1;
	}
	parts[count - 1] = workingString.substr(start, Common::String::npos);

	// Make sure the number strings appear valid, convert them to numbers and return.
	for (int i = 0; i < count; ++i) {
		trimToValidNumberString(parts[i]);
		values[i] = StringUtil::ToFloat(parts[i]);
	}
	return true;
}

} // namespace

Math::Vector2d &MathUtil::Normalize(Math::Vector2d &v) {
	// Get length squared. If zero, it means we can't normalize!
	float lengthSq = v.getSquareMagnitude();
	if (IsZero(lengthSq)) {
		return v;
	}

	// To normalize, we divide each component by the length of the vector.
	// Or in other words, we can multiply by (1 / length).
	v *= 1.0f / sqrtf(lengthSq);
	return v;
}

Math::Vector3d &MathUtil::Normalize(Math::Vector3d &v) {
	float lengthSq = v.getSquareMagnitude();
	if (IsZero(lengthSq)) {
		return v;
	}

	v *= 1.0f / sqrtf(lengthSq);
	return v;
}

Math::Vector2d MathUtil::Normalized(const Math::Vector2d &v) {
	Math::Vector2d copy = v;
	return Normalize(copy);
}

Math::Vector3d MathUtil::Normalized(const Math::Vector3d &v) {
	Math::Vector3d copy = v;
	return Normalize(copy);
}

Math::Vector2d MathUtil::ParseVector2(const Common::String &string) {
	float values[2];
	if (!tryParse(string, values, 2)) {
		return Math::Vector2d();
	}
	return Math::Vector2d(values[0], values[1]);
}

Math::Vector3d MathUtil::ParseVector3(const Common::String &string) {
	float values[3];
	if (!tryParse(string, values, 3)) {
		return Math::Vector3d();
	}
	return Math::Vector3d(values[0], values[1], values[2]);
}

Math::Vector4d MathUtil::ParseVector4(const Common::String &string) {
	float values[4];
	if (!tryParse(string, values, 4)) {
		return Math::Vector4d();
	}
	return Math::Vector4d(values[0], values[1], values[2], values[3]);
}

void MathUtil::IsolateY(Math::Quaternion &quat) {
	// We can isolate just the rotation about the Y axis by zeroing x/z and normalizing.
	float y = quat.y();
	float w = quat.w();
	float lengthSq = (y * y) + (w * w);

	// But watch out! If y/w were close to zero, there is nothing to normalize. Revert to identity in that case.
	if (IsZero(lengthSq)) {
		quat = Math::Quaternion();
		return;
	}

	float factor = 1.0f / sqrtf(lengthSq);
	quat = Math::Quaternion(0.0f, y * factor, 0.0f, w * factor);
}

} // namespace GK3
