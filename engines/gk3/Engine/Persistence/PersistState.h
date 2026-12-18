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

// A class used for saving/loading data to/from a save file on disk.
// The "Xfer" functions are used to transfer the data: when saving, they write the value to an in-memory buffer;
// when loading, they replace the value with the one read from the save data.
//
// This is a Common::Serializer, so everything it offers (syncAs..., isSaving, isLoading, getVersion...) can be used too.
// The byte layout is always little-endian, to stay compatible with the original game's save files.
//
#ifndef GK3_ENGINE_PERSISTENCE_PERSISTSTATE_H
#define GK3_ENGINE_PERSISTENCE_PERSISTSTATE_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/memstream.h"
#include "common/serializer.h"
#include "common/str.h"
#include "common/type_traits.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Util/StringUtil.h" // for string maps
#include "math/line3d.h"
#include "math/matrix4.h"
#include "math/quat.h"
#include "math/vector2d.h"
#include "math/vector3d.h"

namespace GK3 {

class Circle;
class Rect;
struct UIGrid;
struct UIHexagram;
struct UIRectangle;

// These are C++ template "traits" that enable some fairly complex template metaprogramming shenanigans/black magic.
// Basically, for a type T, this will evaluate to "true" if the type has an OnPersist(PersistState&) function and "false" if not.
template<bool Value>
struct PersistBoolConstant {
	static const bool value = Value;
};

template<bool Condition, typename T = void>
struct PersistEnableIf {};
template<typename T>
struct PersistEnableIf<true, T> {
	typedef T type;
};

template<typename T, typename ArgType, typename = void>
struct HasOnPersistFunction : PersistBoolConstant<false> {};
template<typename T, typename ArgType>
struct HasOnPersistFunction<T, ArgType, Common::void_t<decltype(Common::declval<T>().OnPersist(Common::declval<ArgType>()))>> : PersistBoolConstant<true> {};

class PersistState : public Common::Serializer {
public:
	// Saving: persisted data is written to an in-memory buffer, available via GetData/GetSize when done.
	PersistState();

	// Loading: persisted data is read from the provided bytes, which this object takes ownership of.
	explicit PersistState(Common::Array<uint8_t> &&data);

	~PersistState() override;

	PersistState(const PersistState &other) = delete;
	PersistState &operator=(const PersistState &other) = delete;

	// Bytes
	void Xfer(uint8_t *bytes, size_t bytesSize);

	// Strings
	void Xfer(char *value, size_t valueSize);
	void Xfer(Common::String &value);

	// Bool
	void Xfer(bool &value);

	// Integers
	void Xfer(int16_t &value);
	void Xfer(uint16_t &value);

	void Xfer(int32_t &value);
	void Xfer(uint32_t &value);

	void Xfer(int64 &value);
	void Xfer(uint64 &value);

	// Floats
	void Xfer(float &value);

	// Math Types
	void Xfer(Math::Vector2d &value);
	void Xfer(Math::Vector3d &value);
	void Xfer(Math::Quaternion &value);
	void Xfer(Math::Matrix4 &value);

	// Primitives
	void Xfer(Math::Line3d &value);
	void Xfer(Circle &value);
	void Xfer(Rect &value);

	// UI Primitives
	void Xfer(UIRectangle &value);
	void Xfer(UIGrid &value);
	void Xfer(UIHexagram &value);

	// Collections
	template<typename T>
	void Xfer(Common::Array<T> &vector, bool loadInPlace = false);
	template<typename T>
	void Xfer(Common::HashMap<Common::String, T> &map);
	template<typename T>
	void Xfer(string_map_ci<T> &map);
	template<typename T, typename U>
	void Xfer(Common::Pair<T, U> &pair);
	void Xfer(string_set_ci &set);

	// A set of strings is stored as a HashMap<String, bool>: the string is in the set if its key is present.
	// Saved as a count followed by each element (same format as string_set_ci).
	void Xfer(Common::HashMap<Common::String, bool> &set);

	// Conversion (Xfer T as U)
	template<typename T, typename U>
	void Xfer(T &value) {
		U uValue = static_cast<U>(value);
		Xfer(uValue);
		value = static_cast<T>(uValue);
	}

	// Generic Fallback
	// The complex "enable_if" bit ensures that this function is only used for types T that have an OnPersist(PersistState&) member function.
	template<typename T>
	typename PersistEnableIf<HasOnPersistFunction<T, PersistState &>::value>::type Xfer(T &obj) {
		obj.OnPersist(*this);
	}

	// This version is used if no OnPersist function is detected. Primarily meant for Assets right now!
	template<typename T>
	void Xfer(T *&asset);

	// The streams being loaded from/saved to. Useful for data that doesn't fit the Xfer functions (e.g. skipping data, or patching a size field).
	// The read stream is only valid when loading, and the write stream is only valid when saving.
	Common::SeekableReadStream *GetReadStream() const { return _loadStream; }
	Common::SeekableWriteStream *GetWriteStream() const { return GetSaveBuffer(); }

	// When loading, checks that a container element count read from the data can be satisfied by the bytes left in the stream
	// (every element takes at least one byte). If not, the state is marked as failed and false is returned.
	bool CheckCount(uint64 count) {
		if (_loadStream->eos() || count > static_cast<uint64>(_loadStream->size() - _loadStream->pos())) {
			mFailed = true;
		}
		return !mFailed;
	}

	// Marks the state as failed, e.g. because the data is inconsistent.
	void SetFailed() { mFailed = true; }

	// True if the data could not be saved/loaded correctly: corrupt data, or reading past the end of it.
	bool HasFailed() const { return mFailed || err() || (_loadStream != nullptr && _loadStream->eos()); }

	// When saving, the bytes written so far.
	const uint8_t *GetData() const { return GetSaveBuffer()->getData(); }
	uint32_t GetSize() const { return static_cast<uint32_t>(GetSaveBuffer()->size()); }

private:
	// When loading, the bytes being read from.
	Common::Array<uint8_t> mLoadData;
	bool mFailed = false;

	Common::MemoryWriteStreamDynamic *GetSaveBuffer() const { return static_cast<Common::MemoryWriteStreamDynamic *>(_saveStream); }

	template<typename SetType>
	void XferStringSet(SetType &set);
};

template<typename T>
inline void PersistState::Xfer(Common::Array<T> &vector, bool loadInPlace) {
	uint64 size = vector.size();
	Xfer(size);

	if (isLoading()) {
		if (!loadInPlace) {
			vector.clear();
		}
		if (!CheckCount(size)) {
			return;
		}

		for (uint64 i = 0; i < size; ++i) {
			if (i < vector.size()) {
				Xfer(vector[static_cast<size_t>(i)]);
			} else {
				// The braces ensure "uniform initialization" - the value T is always initialized.
				// Most important for pointers, so that an empty pointer is set to nullptr instead of garbage.
				T value{};
				Xfer(value);
				vector.push_back(value);
			}
		}
	} else {
		for (auto &entry : vector) {
			Xfer(entry);
		}
	}
}

template<typename T>
inline void PersistState::Xfer(Common::HashMap<Common::String, T> &map) {
	uint64 size = map.size();
	Xfer(size);

	if (isLoading()) {
		map.clear();
		if (!CheckCount(size)) {
			return;
		}
		for (uint64 i = 0; i < size; ++i) {
			Common::String key;
			Xfer(key);
			T value;
			Xfer(value);
			map[key] = value;
		}
	} else {
		for (auto &entry : map) {
			Common::String key = entry._key;
			Xfer(key);
			Xfer(entry._value);
		}
	}
}

template<typename T>
inline void PersistState::Xfer(string_map_ci<T> &map) {
	uint64 size = map.size();
	Xfer(size);

	if (isLoading()) {
		map.clear();
		if (!CheckCount(size)) {
			return;
		}
		for (uint64 i = 0; i < size; ++i) {
			Common::String key;
			Xfer(key);
			T value;
			Xfer(value);
			map[key] = value;
		}
	} else {
		for (auto &entry : map) {
			Common::String key = entry._key;
			Xfer(key);
			Xfer(entry._value);
		}
	}
}

template<typename T, typename U>
inline void PersistState::Xfer(Common::Pair<T, U> &pair) {
	Xfer(pair.first);
	Xfer(pair.second);
}

template<typename T>
inline void PersistState::Xfer(T *&asset) {
	Common::String assetName = asset != nullptr ? asset->GetName() : "";
	AssetScope assetScope = asset != nullptr ? asset->GetScope() : AssetScope::Global;

	// Either read in or write out the asset name and scope.
	Xfer(assetName);
	Xfer<AssetScope, int>(assetScope);

	// If loading, resolve the loaded name/scope to an actual asset, if at all possible.
	if (isLoading()) {
		if (!assetName.empty()) {
			asset = gAssetManager->LoadAsset<T>(assetName, assetScope);
		} else {
			asset = nullptr;
		}
	}
}

} // namespace GK3

#endif
