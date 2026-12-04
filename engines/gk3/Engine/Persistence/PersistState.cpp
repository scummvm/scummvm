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

#include "math/vector3d.h"
#include "math/vector2d.h"
#include "gk3/Engine/Persistence/PersistState.h"

#include "gk3/Engine/IO/StreamUtil.h"
#include "math/matrix4.h"
#include "math/quat.h"
#include "gk3/Engine/Primitives/Circle.h"
#include "math/line3d.h"
#include "gk3/Engine/Primitives/Rect.h"
#include "gk3/Engine/UI/Shapes/UIGrids.h"
#include "gk3/Engine/UI/Shapes/UIHexagrams.h"
#include "gk3/Engine/UI/Shapes/UIRectangles.h"

namespace GK3 {

PersistState::PersistState() : Common::Serializer(nullptr, new Common::MemoryWriteStreamDynamic(DisposeAfterUse::YES)) {
}

// The read stream is created while the base class is initialized, before mLoadData takes the bytes.
// Moving an array keeps its buffer, so the stream stays valid.
PersistState::PersistState(Common::Array<uint8_t> &&data) : Common::Serializer(new Common::MemoryReadStream(data.data(), static_cast<uint32>(data.size())), nullptr),
															mLoadData(Common::move(data)) {
}

PersistState::~PersistState() {
	delete _loadStream;
	delete _saveStream;
}

void PersistState::Xfer(uint8_t *bytes, size_t bytesSize) {
	syncBytes(bytes, static_cast<uint32>(bytesSize));
}

void PersistState::Xfer(char *value, size_t valueSize) {
	syncBytes(reinterpret_cast<byte *>(value), static_cast<uint32>(valueSize));
}

void PersistState::Xfer(Common::String &value) {
	// Strings are saved with their size as a 32-bit value.
	if (isLoading()) {
		value = ReadString32(*_loadStream);
	} else {
		WriteString32(*_saveStream, value);
	}
}

void PersistState::Xfer(bool &value) {
	syncAsByte(value);
}

void PersistState::Xfer(int16_t &value) {
	syncAsSint16LE(value);
}

void PersistState::Xfer(uint16_t &value) {
	syncAsUint16LE(value);
}

void PersistState::Xfer(int32_t &value) {
	syncAsSint32LE(value);
}

void PersistState::Xfer(uint32_t &value) {
	syncAsUint32LE(value);
}

void PersistState::Xfer(int64 &value) {
	syncMultipleLE(value);
}

void PersistState::Xfer(uint64 &value) {
	syncMultipleLE(value);
}

void PersistState::Xfer(float &value) {
	syncAsFloatLE(value);
}

void PersistState::Xfer(Math::Vector2d &value) {
	float x = value.getX();
	float y = value.getY();
	syncMultipleLE(x, y);
	value.setX(x);
	value.setY(y);
}

void PersistState::Xfer(Math::Vector3d &value) {
	syncMultipleLE(value.x(), value.y(), value.z());
}

void PersistState::Xfer(Math::Quaternion &value) {
	syncMultipleLE(value.x(), value.y(), value.z(), value.w());
}

void PersistState::Xfer(Math::Matrix4 &value) {
	// Saved column-major.
	for (int col = 0; col < 4; ++col) {
		for (int row = 0; row < 4; ++row) {
			syncAsFloatLE(value(row, col));
		}
	}
}

void PersistState::Xfer(Math::Line3d &value) {
	Math::Vector3d start = value.begin();
	Math::Vector3d end = value.end();
	Xfer(start);
	Xfer(end);
	value = Math::Line3d(start, end);
}

void PersistState::Xfer(Circle &value) {
	Xfer(value.center);
	Xfer(value.radius);
}

void PersistState::Xfer(Rect &value) {
	syncMultipleLE(value.x, value.y, value.width, value.height);
}

void PersistState::Xfer(UIRectangle &value) {
	Xfer(value.center);
	Xfer(value.size);
	Xfer(value.angle);
}

void PersistState::Xfer(UIGrid &value) {
	Xfer(value.center);
	Xfer(value.size);
	Xfer(value.angle);
	Xfer(value.divisions);
	Xfer(value.drawBorder);
}

void PersistState::Xfer(UIHexagram &value) {
	Xfer(value.center);
	Xfer(value.radius);
	Xfer(value.angle);
}

void PersistState::Xfer(string_set_ci &set) {
	XferStringSet(set);
}

void PersistState::Xfer(Common::HashMap<Common::String, bool> &set) {
	XferStringSet(set);
}

template<typename SetType>
void PersistState::XferStringSet(SetType &set) {
	uint64 size = set.size();
	Xfer(size);

	if (isLoading()) {
		set.clear();
		if (!CheckCount(size)) {
			return;
		}
		for (uint64 i = 0; i < size; ++i) {
			Common::String value;
			Xfer(value);
			set[value] = true;
		}
	} else {
		for (auto &entry : set) {
			Common::String key = entry._key;
			Xfer(key);
		}
	}
}

} // namespace GK3
