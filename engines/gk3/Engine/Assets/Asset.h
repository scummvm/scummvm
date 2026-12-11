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

// Base class for any game asset.
// An asset is any piece of game content - textures, meshes, audio, scripts, etc.
//
// Usually loaded from the disk, but could be created at runtime as well.
//
#ifndef GK3_ENGINE_ASSETS_ASSET_H
#define GK3_ENGINE_ASSETS_ASSET_H

#include "common/scummsys.h"
#include "common/ptr.h"
#include "common/str.h"

#include "gk3/Engine/RTTI/TypeInfo.h"

// Assets can have an assigned scope, which helps to inform memory management.
namespace GK3 {

enum class AssetScope {
	Global, // An asset with Global scope is only unloaded from memory if explicitly requested.
	Scene,  // An asset with Scene scope is unloaded when the scene changes.

	Manual // An asset with manual scope is not tracked by the system, so the creator of the asset is responsible for its lifetime.
};

// Holds raw asset data to be passed to an Asset::Load function.
struct AssetData {
	// A scoped pointer allows the Load function to take ownership of the byte data, if desired.
	// A few assets want to keep the byte buffer in memory, while others just parse it and then want to delete it.
	// The buffer is allocated with new[], so it must be deleted with delete[].
	Common::ScopedPtr<uint8_t, Common::ArrayDeleter<uint8_t>> bytes;
	uint32_t length = 0;
};

class Asset {
	TYPEINFO_BASE(Asset);

public:
	virtual ~Asset() = default;

	void SetName(const Common::String &name) { mName = name; }
	const Common::String &GetName() const { return mName; }
	Common::String GetNameNoExtension() const;

	void SetScope(AssetScope scope) { mScope = scope; }
	AssetScope GetScope() const { return mScope; }

protected:
	// Asset's name, typically including an extension.
	Common::String mName;

	// Asset's scope.
	AssetScope mScope = AssetScope::Global;

	// You should not be able to create an instance of this class - only subclasses are allowed.
	explicit Asset(const Common::String &name, AssetScope scope);
};

} // namespace GK3

#endif
