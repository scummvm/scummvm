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

#include "gk3/Engine/Assets/BarnFile.h"

#include <fstream>
#include <iostream>
#include <vector>

#include "minilzo.h"
#include "zlib.h"

#include "gk3/Engine/Reports/ReportManager.h"

#define LOG_BARN(x, ...) gReportManager.Logf("BarnFileMgr", x, ##__VA_ARGS__)

namespace GK3 {

BarnFile::BarnFile(const std::string& filePath) :
    mName(filePath),
    mReader(filePath.c_str())
{
    // Make sure we can actually read this file.
    if(!mReader.CanRead())
    {
        LOG_BARN("Can't read Barn file at %s!", filePath.c_str());
        return;
    }

    // 8 bytes: two specific 4-byte ints must appear at the beginning of the file.
    // In text form, this is a string "GK3!Barn".
    uint32_t gameIdentifier = mReader.ReadUInt();
    uint32_t barnIdentifier = mReader.ReadUInt();
    if(gameIdentifier != kGameIdentifier && barnIdentifier != kBarnIdentifier)
    {
        LOG_BARN("Invalid Barn file type identifier!");
        return;
    }

    // 4-bytes: unknown constant value (65536)
    // 4-bytes: unknown constant value (65536)
    // 4-bytes: appears to be file size, or size of assets in BRN bundle.
    mReader.Skip(12);

    // This value indicates the offset past the file header data to what I'd
    // call the "table of contents" or "toc".
    uint32_t tocOffset = mReader.ReadUInt();

    // This additional header data can be read in if desired, but it
    // isn't really relevant to the file functionality.
    /*
    {
        // 4-bytes: EXE/Content build # (119 in both cases)
        mReader.ReadUInt();
        mReader.ReadUInt();

        // 4-bytes: unknown value
        mReader.ReadUInt();

        // Two dates, 2-bytes per element.
        // The dates are both on the same day, just a few minutes apart.
        // Maybe like a build start/end time for the bundles?
        short year, month, day, hour, minute, second;
        year = mReader.ReadShort();
        month = mReader.ReadShort();
        mReader.ReadShort(); // unknown value
        day = mReader.ReadShort();
        hour = mReader.ReadShort();
        minute = mReader.ReadShort();
        second = mReader.ReadShort();
        cout << year << "/" << month << "/" << day << ", " << hour << ":" << minute << ":" << second << endl;

        // 2-bytes: unknown variable value.
        mReader.ReadShort();

        year = mReader.ReadShort();
        month = mReader.ReadShort();
        mReader.ReadShort(); // unknown value
        day = mReader.ReadShort();
        hour = mReader.ReadShort();
        minute = mReader.ReadShort();
        second = mReader.ReadShort();
        cout << year << "/" << month << "/" << day << ", " << hour << ":" << minute << ":" << second << endl;

        // 2-bytes: unknown variable value.
        mReader.ReadShort();

        // Copyright notice
        char copyright[65];
        mReader.Read(copyright, 64);
        copyright[64] = '\0';
        cout << copyright << endl;
    }
    */

    // Seek to table of contents offset.
    mReader.Seek(tocOffset);

    // First value in TOC is number of TOC entries.
    uint32_t tocEntryCount = mReader.ReadUInt();

    // Each toc entry will specify a header offset and a data offset.
    std::vector<uint32_t> headerOffsets;
    headerOffsets.reserve(tocEntryCount);

    std::vector<uint32_t> dataOffsets;
    dataOffsets.reserve(tocEntryCount);

    // For each toc entry, read in relevant data.
    for(uint32_t i = 0; i < tocEntryCount; ++i)
    {
        // The type is either "DDir" or "Data".
        // DDir specifies a directory of assets.
        // Data specifies file offset to start reading actual data.
        uint32_t type = mReader.ReadUInt();

        // Some unknown values.
        mReader.Skip(16);

        // Read header and data offsets.
        uint32_t headerOffset = mReader.ReadUInt();
        uint32_t dataOffset = mReader.ReadUInt();

        // For DDir, we'll save the offsets so we can iterate over them below.
        // For Data, we'll just save the data offset value.
        if(type == kDDirIdentifier)
        {
            headerOffsets.push_back(headerOffset);
            dataOffsets.push_back(dataOffset);
        }
        else if(type == kDataIdentifier)
        {
            mDataOffset = headerOffset;
        }
    }

    // Now we need to iterate over each header/data offset pair in turn.
    // The header specifies data that is common to all assets in the data section.
    mReferencedBarns.resize(tocEntryCount);
    for(size_t i = 0; i < headerOffsets.size(); ++i)
    {
        mReader.Seek(headerOffsets[i]);

        // The name of the Barn file for these assets. NOTE that it appears
        // a Barn file can contain "pointers" to assets in other Barn files.
        // If this name is empty, it means the asset is contained within THIS Barn file.
        // However, if the name isn't empty, it means the asset is in another Barn file.
        mReader.ReadString(32, mReferencedBarns[i]);
        bool isPointer = !mReferencedBarns[i].empty();

        // 4 bytes - unknown value
        // 40 bytes - a human-readable description for this Barn file
        // 4 bytes - unknown value
        mReader.Skip(48);

        uint32_t numAssets = mReader.ReadUInt();
        mReader.Seek(dataOffsets[i]);
        for(uint32_t j = 0; j < numAssets; ++j)
        {
            BarnAsset asset;

            // The asset should save which Barn file it is in.
            // This will help later when trying to load assets.
            if(isPointer)
            {
                asset.barnFileName = &mReferencedBarns[i];
            }

            // Asset size, in bytes.
            // But we need to read compression type before we know whether this is compressed or uncompressed size.
            asset.size = mReader.ReadUInt();

            // Read in the asset offset. This is the offset from the start of the data section.
            asset.offset = mReader.ReadUInt();

            // Unknown values.
            mReader.Skip(5);

            // Read in compression type.
            asset.compressionType = static_cast<CompressionType>(mReader.ReadByte());

            // Compression type 3 should just be treated as type none.
            // Not sure if type 3 is actually different in some way?
            if(static_cast<int>(asset.compressionType) == 3)
            {
                asset.compressionType = CompressionType::None;
            }

            // Read in asset name.
            mReader.ReadString8(asset.name);
            mReader.Skip(1); // null terminator is also present - skip it
            //std::cout << asset.name << ", " << (int)asset.compressionType << ", " << asset.compressedSize << ", " << asset.uncompressedSize << std::endl;

            // Map asset name to asset for fast lookup later.
            mAssetMap[asset.name] = asset;
        }
    }
}

uint8_t* BarnFile::CreateAssetBuffer(const std::string& assetName, uint32_t& outBufferSize) const
{
    // Use a sane default value for this.
    outBufferSize = 0;

    // Get the asset handle associated with this asset name.
    auto it = mAssetMap.find(assetName);
    if(it == mAssetMap.end())
    {
        return nullptr;
    }
    const BarnAsset& asset = it->second;

    // Make sure this asset actually exists within this barn file, and it isn't a pointer to another barn file.
    if(asset.IsPointer())
    {
        return nullptr;
    }

    // If this is an uncompressed asset, we can simply read the bytes and be done with it - easy.
    if(asset.compressionType == CompressionType::None)
    {
        // Allocate buffer to hold asset data.
        uint8_t* buffer = new uint8_t[asset.size];
        outBufferSize = asset.size;

        // Seek to the data and read into the buffer. Since it's already uncompressed, we're done!
        mReaderMutex.lock();
        mReader.Seek(mDataOffset + asset.offset);
        mReader.Read(buffer, asset.size);
        mReaderMutex.unlock();
        return buffer;
    }

    // Otherwise, data is compressed - we need to read in compressed data, and then use an appropriate decompressor.
    // Create buffer to hold compressed data.
    uint8_t* compressedBuffer = new uint8_t[asset.size];

    // Read compressed data into a buffer.
    // Also grab the decompressed asset size while we're there.
    mReaderMutex.lock();
    mReader.Seek(mDataOffset + asset.offset);
    outBufferSize = mReader.ReadUInt();
    mReader.Skip(4);
    uint32_t readCount = mReader.Read(compressedBuffer, asset.size);
    mReaderMutex.unlock();

    // For some reason, the last asset in a Barn file sometimes has an asset size larger than the amount of bytes left in the file.
    // The asset still seems to decompress and function correctly. For now, let's output a warning but still allow decompression to succeed.
    if(readCount != asset.size)
    {
        LOG_BARN("Didn't read expected number of Barn file bytes when creating asset buffer for %s (read %u, expected %u).", assetName.c_str(), readCount, asset.size);
        //delete[] compressedBuffer;
        //return nullptr;
    }

    // Create buffer for uncompressed data.
    uint8_t* buffer = new uint8_t[outBufferSize];

    // How we decompress the data depends on the compression type...
    if(asset.compressionType == CompressionType::Zlib)
    {
        // Create params object.
        z_stream strm {};
        strm.next_in = compressedBuffer;
        strm.avail_in = asset.size;
        strm.next_out = buffer;
        strm.avail_out = outBufferSize;
        strm.zalloc = Z_NULL;
        strm.zfree = Z_NULL;
        strm.opaque = Z_NULL;

        // Make sure zlib is initialized for "inflation".
        int result = inflateInit(&strm);
        if(result != Z_OK)
        {
            LOG_BARN("Error when calling inflateInit: %i", result);
            delete[] compressedBuffer;
            delete[] buffer;
            return nullptr;
        }

        // Inflate the data!
        result = inflate(&strm, Z_FINISH);
        if(result != Z_STREAM_END)
        {
            LOG_BARN("Inflate didn't inflate entire stream, or an error occurred: %i", result);
            delete[] compressedBuffer;
            delete[] buffer;
            return nullptr;
        }

        // Uninit zlib.
        result = inflateEnd(&strm);
        if(result != Z_OK)
        {
            LOG_BARN("Error while ending inflate: %i", result);
            delete[] compressedBuffer;
            delete[] buffer;
            return nullptr;
        }
    }
    else if(asset.compressionType == CompressionType::Lzo)
    {
        // Make sure LZO library is initialized.
        static bool initLzo = false;
        if(!initLzo)
        {
            int initResult = lzo_init();
            if(initResult == LZO_E_OK)
            {
                initLzo = true;
            }
            else
            {
                LOG_BARN("Failed to init LZO!");
                delete[] compressedBuffer;
                delete[] buffer;
                return nullptr;
            }
        }

        // Decompress using LZO library. GK3 data appears to be compressed with lzo1x.
        //std::cout << asset->name << ": decompressing " << asset->compressedSize << " bytes to a buffer of size " << bufferSize << std::endl;
        lzo_bytep compressedPtr = static_cast<lzo_bytep>(compressedBuffer);
        lzo_bytep bufferPtr = static_cast<lzo_bytep>(buffer);
        lzo_uint bufferSize = 0;
        int result = lzo1x_decompress(compressedPtr, asset.size, bufferPtr, &bufferSize, nullptr);

        // For some reason *most* GK3 data decompresses with result of LZO_E_INPUT_NOT_CONSUMED.
        // This still works OK. It may indicate that "compressedSize" passed is larger than the compressed data.
        // I'll let it slide for now...but it might indicate an earlier read error, or I'm missing something somewhere.
        if(result != LZO_E_OK && result != LZO_E_INPUT_NOT_CONSUMED)
        {
            LOG_BARN("Error during LZO decompress: %i", result);
            delete[] compressedBuffer;
            delete[] buffer;
            return nullptr;
        }

        // Set buffer size for caller to use.
        outBufferSize = static_cast<uint32_t>(bufferSize);
    }
    else
    {
        LOG_BARN("Asset %s has an invalid compression type %i", asset.name.c_str(), static_cast<int>(asset.compressionType));
        delete[] compressedBuffer;
        delete[] buffer;
        return nullptr;
    }

    // Delete compressed data buffer.
    delete[] compressedBuffer;

    // Return decompressed buffer.
    return buffer;
}

void BarnFile::ForEachAsset(const std::function<void(const std::string&)>& callback) const
{
    // Iterate all assets and execute the callback on each one.
    for(auto& entry : mAssetMap)
    {
        // Pointers aren't actually in this barn, so ignore them.
        if(!entry.second.IsPointer())
        {
            callback(entry.first);
        }
    }
}

} // namespace GK3
