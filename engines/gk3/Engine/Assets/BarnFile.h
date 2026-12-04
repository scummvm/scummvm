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

// In GK3, a "Barn" is a blob of binary data containing assets.
//
// Fun fact: it is called a "Barn" because some assets are named after animals (Sheep, Yak).
// That metaphor didn't extend super far, but you get the idea.
//
// A BarnFile is a Common::Archive, so it can be mounted in SearchMan and its assets opened by name like any other file.
// Asset names are case-insensitive. Compressed assets are decompressed when their stream is created.
//
// A Barn can also contain "pointers" to assets stored in other Barns. Pointers aren't exposed: those assets
// are found in the Barn that actually contains them, which must be mounted too.
//
#ifndef GK3_ENGINE_ASSETS_BARNFILE_H
#define GK3_ENGINE_ASSETS_BARNFILE_H

#include "common/archive.h"
#include "common/file.h"
#include "common/hashmap.h"
#include "common/path.h"

namespace GK3 {

class BarnFile : public Common::Archive {
public:
	// The path is a SearchMan name (e.g. "core.brn"). Check isValid() to see if it could be read.
	explicit BarnFile(const Common::Path &path);

	// False if the file is missing or isn't a well-formed Barn. An invalid Barn contains no assets.
	bool isValid() const { return _file.isOpen(); }

	// Common::Archive API.
	bool hasFile(const Common::Path &path) const override;
	int listMembers(Common::ArchiveMemberList &list) const override;
	const Common::ArchiveMemberPtr getMember(const Common::Path &path) const override;
	Common::SeekableReadStream *createReadStreamForMember(const Common::Path &path) const override;

private:
	enum class CompressionType {
		None = 0,
		Zlib = 1,
		Lzo = 2
	};

	struct BarnAsset {
		// The name of the asset, as stored in the Barn file.
		Common::String name;

		// Offset of this asset within the Barn file data blob.
		uint32 offset = 0;

		// The size of this asset's data in the Barn file data blob.
		uint32 size = 0;

		// Compression type for this asset.
		// If set, the asset needs to be decompressed to be usable.
		CompressionType compressionType = CompressionType::None;
	};

	// Offset within the file to where the data is located.
	uint32 _dataOffset = 0;

	// The barn file, opened through SearchMan. It is shared by all streams created for this Barn's assets.
	mutable Common::File _file;

	// Map of asset path to an asset handle. Asset names are case-insensitive.
	// Only assets contained in this Barn are present.
	typedef Common::HashMap<Common::Path, BarnAsset, Common::Path::IgnoreCase_Hash, Common::Path::IgnoreCase_EqualTo> AssetMap;
	AssetMap _assetMap;
};

} // namespace GK3

#endif
