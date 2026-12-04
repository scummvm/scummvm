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
#ifndef GK3_ENGINE_ASSETS_BARNFILE_H
#define GK3_ENGINE_ASSETS_BARNFILE_H

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

#include "BinaryReader.h"
#include "IAssetArchive.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

enum class CompressionType
{
    None = 0,
    Zlib = 1,
    Lzo = 2
};

struct BarnAsset
{
    // Name of barn file containing this asset.
    // This is ONLY non-null if the asset is contained in some other Barn (e.g. it's a "pointer" to another Barn file).
    std::string* barnFileName = nullptr;

    // The name of the asset.
    std::string name;

    // Offset of this asset within the Barn file data blob.
    uint32_t offset = 0;

    // The size of this asset's data in the Barn file data blob.
    uint32_t size = 0;

    // Compression type for this asset.
    // If set, the asset needs to be decompressed to be usable.
    CompressionType compressionType = CompressionType::None;

    // True if this BarnAsset is just a pointer to another barn file.
    bool IsPointer() const { return barnFileName != nullptr; }
};

class BarnFile : public IAssetArchive
{
public:
    explicit BarnFile(const std::string& filePath);

    const std::string& GetName() const override { return mName; }
    uint8_t* CreateAssetBuffer(const std::string& assetName, uint32_t& outBufferSize) const override;
    void ForEachAsset(const std::function<void(const std::string&)>& callback) const override;

private:
    // Identifiers required to verify file type.
    const uint32_t kGameIdentifier = 0x21334B47; // GK3!
    const uint32_t kBarnIdentifier = 0x6E726142; // Barn

    // Identifiers required to identify data section.
    const uint32_t kDDirIdentifier = 0x44446972; // DDir
    const uint32_t kDataIdentifier = 0x44617461; // Data

    // The name of the barn file.
    std::string mName;

    // Offset within the file to where the data is located.
    uint32_t mDataOffset = 0;

    // Binary reader for extracting data.
    // Extraction may occur on multiple threads at once, so a mutex is required to guard access.
    mutable BinaryReader mReader;
    mutable std::mutex mReaderMutex;

    // If *this* Barn contains pointers to *other* Barns, this contains the names of those other Barns.
    // Individual assets that are pointers will point to these elements.
    std::vector<std::string> mReferencedBarns;

    // Map of asset name to an asset handle. Assets must be extracted before being used.
    // Asset names are case-insensitive.
    std::string_map_ci<BarnAsset> mAssetMap;
};

} // namespace GK3

#endif
