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

#include "common/array.h"
#include "common/compression/deflate.h"
#include "common/compression/lzo.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/substream.h"

#include "gk3/Engine/Reports/ReportManager.h"

#define LOG_BARN(...) gReportManager->Logf("BarnFileMgr", __VA_ARGS__)

namespace GK3 {

namespace {
// Identifiers required to verify file type.
const uint32 kGameIdentifier = 0x21334B47; // GK3!
const uint32 kBarnIdentifier = 0x6E726142; // Barn

// Identifiers required to identify data section.
const uint32 kDDirIdentifier = 0x44446972; // DDir
const uint32 kDataIdentifier = 0x44617461; // Data

// Reads a fixed-size string field. The string ends at the first null terminator, if any.
void ReadFixedString(Common::File &file, uint32 size, Common::String &str) {
	Common::Array<char> buffer;
	buffer.resize(size);
	uint32 read = file.read(buffer.data(), size);
	uint32 length = 0;
	while (length < read && buffer[length] != '\0') {
		++length;
	}
	str.clear();
	if (length > 0) {
		str = Common::String(buffer.data(), length);
	}
}

// Reads a string whose length is encoded as an 8-bit value.
void ReadString8(Common::File &file, Common::String &str) {
	uint8 size = file.readByte();
	ReadFixedString(file, size, str);
}

void Skip(Common::File &file, int32 count) {
	file.seek(count, SEEK_CUR);
}
} // namespace

BarnFile::BarnFile(const Common::Path &path) {
	const Common::String filePath = path.toString('/');
	// Make sure we can actually read this file.
	if (!_file.open(path)) {
		LOG_BARN("Can't read Barn file at %s!", filePath.c_str());
		return;
	}

	// Every offset and count read below is checked against the file size, so a corrupt file is rejected rather than trusted.
	const uint64 fileSize = static_cast<uint64>(_file.size());

	// Treat a malformed file as having no assets.
	auto fail = [this, &filePath](const char *reason) {
		LOG_BARN("Barn file %s is invalid: %s", filePath.c_str(), reason);
		_assetMap.clear();
		_file.close();
	};

	// 8 bytes: two specific 4-byte ints must appear at the beginning of the file.
	// In text form, this is a string "GK3!Barn".
	uint32 gameIdentifier = _file.readUint32LE();
	uint32 barnIdentifier = _file.readUint32LE();
	if (gameIdentifier != kGameIdentifier || barnIdentifier != kBarnIdentifier) {
		fail("bad type identifier");
		return;
	}

	// 4-bytes: unknown constant value (65536)
	// 4-bytes: unknown constant value (65536)
	// 4-bytes: appears to be file size, or size of assets in BRN bundle.
	Skip(_file, 12);

	// This value indicates the offset past the file header data to what I'd
	// call the "table of contents" or "toc".
	uint32 tocOffset = _file.readUint32LE();
	if (_file.err() || _file.eos() || static_cast<uint64>(tocOffset) + 4 > fileSize) {
		fail("bad table of contents offset");
		return;
	}

	// This additional header data can be read in if desired, but it
	// isn't really relevant to the file functionality.
	/*
	{
		// 4-bytes: EXE/Content build # (119 in both cases)
		_file.readUint32LE();
		_file.readUint32LE();

		// 4-bytes: unknown value
		_file.readUint32LE();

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
	_file.seek(tocOffset);

	// First value in TOC is number of TOC entries.
	uint32 tocEntryCount = _file.readUint32LE();

	// A toc entry is 28 bytes: type, 16 unknown bytes, header offset, data offset.
	const uint32 kTocEntrySize = 28;
	if (_file.err() || _file.eos() || tocEntryCount > (fileSize - tocOffset - 4) / kTocEntrySize) {
		fail("bad table of contents entry count");
		return;
	}

	// Each toc entry will specify a header offset and a data offset.
	Common::Array<uint32> headerOffsets;
	headerOffsets.reserve(tocEntryCount);

	Common::Array<uint32> dataOffsets;
	dataOffsets.reserve(tocEntryCount);

	// For each toc entry, read in relevant data.
	for (uint32 i = 0; i < tocEntryCount; ++i) {
		// The type is either "DDir" or "Data".
		// DDir specifies a directory of assets.
		// Data specifies file offset to start reading actual data.
		uint32 type = _file.readUint32LE();

		// Some unknown values.
		Skip(_file, 16);

		// Read header and data offsets.
		uint32 headerOffset = _file.readUint32LE();
		uint32 dataOffset = _file.readUint32LE();
		if (_file.err() || _file.eos()) {
			fail("truncated table of contents");
			return;
		}

		// For DDir, we'll save the offsets so we can iterate over them below.
		// For Data, we'll just save the data offset value.
		if (type == kDDirIdentifier) {
			if (headerOffset >= fileSize || dataOffset >= fileSize) {
				fail("directory offset outside of file");
				return;
			}
			headerOffsets.push_back(headerOffset);
			dataOffsets.push_back(dataOffset);
		} else if (type == kDataIdentifier) {
			if (headerOffset > fileSize) {
				fail("data offset outside of file");
				return;
			}
			_dataOffset = headerOffset;
		}
	}

	// Now we need to iterate over each header/data offset pair in turn.
	// The header specifies data that is common to all assets in the data section.
	for (size_t i = 0; i < headerOffsets.size(); ++i) {
		_file.seek(headerOffsets[i]);

		// The name of the Barn file for these assets. NOTE that it appears
		// a Barn file can contain "pointers" to assets in other Barn files.
		// If this name is empty, it means the asset is contained within THIS Barn file.
		// However, if the name isn't empty, it means the asset is in another Barn file.
		Common::String barnName;
		ReadFixedString(_file, 32, barnName);
		const bool isPointer = !barnName.empty();

		// 4 bytes - unknown value
		// 40 bytes - a human-readable description for this Barn file
		// 4 bytes - unknown value
		Skip(_file, 48);

		uint32 numAssets = _file.readUint32LE();
		if (_file.err() || _file.eos()) {
			fail("truncated directory header");
			return;
		}

		// An asset entry is at least 16 bytes: size, offset, 5 unknown, compression type, name length, null terminator.
		const uint32 kMinAssetEntrySize = 16;
		if (numAssets > (fileSize - dataOffsets[i]) / kMinAssetEntrySize) {
			fail("asset count exceeds file size");
			return;
		}

		_file.seek(dataOffsets[i]);
		for (uint32 j = 0; j < numAssets; ++j) {
			BarnAsset asset;

			// Asset size, in bytes.
			// But we need to read compression type before we know whether this is compressed or uncompressed size.
			asset.size = _file.readUint32LE();

			// Read in the asset offset. This is the offset from the start of the data section.
			asset.offset = _file.readUint32LE();

			// Unknown values.
			Skip(_file, 5);

			// Read in compression type.
			asset.compressionType = static_cast<CompressionType>(_file.readByte());

			// Compression type 3 should just be treated as type none.
			// Not sure if type 3 is actually different in some way?
			if (static_cast<int>(asset.compressionType) == 3) {
				asset.compressionType = CompressionType::None;
			}

			// Read in asset name.
			ReadString8(_file, asset.name);
			Skip(_file, 1); // null terminator is also present - skip it
			if (_file.err() || _file.eos()) {
				fail("truncated asset directory");
				return;
			}

			// Map asset name to asset for fast lookup later.
			// Pointers aren't contained in this Barn, so they are left out: the asset is found in the Barn that has it.
			if (!isPointer) {
				_assetMap[Common::Path(asset.name, '/')] = asset;
			}
		}
	}
}

bool BarnFile::hasFile(const Common::Path &path) const {
	return _assetMap.contains(path);
}

int BarnFile::listMembers(Common::ArchiveMemberList &list) const {
	for (const AssetMap::Node &entry : _assetMap) {
		list.push_back(Common::ArchiveMemberPtr(new Common::GenericArchiveMember(Common::Path(entry._value.name, '/'), *this)));
	}
	return _assetMap.size();
}

const Common::ArchiveMemberPtr BarnFile::getMember(const Common::Path &path) const {
	if (!hasFile(path)) {
		return Common::ArchiveMemberPtr();
	}
	return Common::ArchiveMemberPtr(new Common::GenericArchiveMember(path, *this));
}

Common::SeekableReadStream *BarnFile::createReadStreamForMember(const Common::Path &path) const {
	// Get the asset handle associated with this asset name.
	AssetMap::const_iterator it = _assetMap.find(path);
	if (it == _assetMap.end()) {
		return nullptr;
	}
	const BarnAsset &asset = it->_value;
	const Common::String &assetName = asset.name;

	const uint64 fileSize = static_cast<uint64>(_file.size());
	const uint64 assetStart = static_cast<uint64>(_dataOffset) + asset.offset;

	// If this is an uncompressed asset, the stream can simply be a window on the Barn file - easy.
	if (asset.compressionType == CompressionType::None) {
		if (assetStart + asset.size > fileSize) {
			LOG_BARN("Asset %s extends past the end of the Barn file.", assetName.c_str());
			return nullptr;
		}
		return new Common::SafeSeekableSubReadStream(&_file, static_cast<uint32>(assetStart), static_cast<uint32>(assetStart + asset.size), DisposeAfterUse::NO);
	}

	// Otherwise, data is compressed - we need to read in compressed data, and then use an appropriate decompressor.
	// The compressed data is preceded by 8 bytes: the decompressed size and an unknown value.
	const uint32 kCompressedHeaderSize = 8;
	if (assetStart + kCompressedHeaderSize > fileSize) {
		LOG_BARN("Asset %s extends past the end of the Barn file.", assetName.c_str());
		return nullptr;
	}

	if (!_file.seek(static_cast<int64>(assetStart))) {
		return nullptr;
	}
	const uint32 decompressedSize = _file.readUint32LE();
	_file.seek(4, SEEK_CUR);

	// GK3 assets are small (the largest are a few MB of audio/images). The size comes from the file, so cap it
	// to avoid huge allocations from a corrupt header.
	const uint32 kMaxDecompressedSize = 64 * 1024 * 1024;
	if (decompressedSize > kMaxDecompressedSize) {
		LOG_BARN("Asset %s has an implausible decompressed size of %u bytes.", assetName.c_str(), decompressedSize);
		return nullptr;
	}

	// For some reason, the last asset in a Barn file sometimes has an asset size larger than the amount of bytes left in the file.
	// The asset still seems to decompress and function correctly, so only read what is actually there.
	// This also stops a corrupt directory entry from requesting a huge compressed buffer.
	const uint32 compressedSize = static_cast<uint32>(MIN<uint64>(asset.size, fileSize - assetStart - kCompressedHeaderSize));
	if (compressedSize != asset.size) {
		LOG_BARN("Asset %s is larger than the remaining Barn file bytes (%u, expected %u).", assetName.c_str(), compressedSize, asset.size);
	}

	Common::Array<byte> compressedBuffer(compressedSize);
	if (_file.read(compressedBuffer.data(), compressedSize) != compressedSize) {
		LOG_BARN("Failed to read %u bytes for asset %s.", compressedSize, assetName.c_str());
		return nullptr;
	}

	// Create buffer for uncompressed data. It is handed over to the returned stream.
	byte *buffer = static_cast<byte *>(malloc(decompressedSize == 0 ? 1 : decompressedSize));
	if (buffer == nullptr) {
		return nullptr;
	}

	// How we decompress the data depends on the compression type...
	if (asset.compressionType == CompressionType::Zlib) {
		unsigned long inflatedSize = decompressedSize;
		if (!Common::inflateZlib(buffer, &inflatedSize, compressedBuffer.data(), compressedSize)) {
			LOG_BARN("Inflate didn't inflate entire stream, or an error occurred for asset %s.", assetName.c_str());
			free(buffer);
			return nullptr;
		}
		if (inflatedSize != decompressedSize) {
			LOG_BARN("Asset %s inflated to %lu bytes, expected %u.", assetName.c_str(), inflatedSize, decompressedSize);
			free(buffer);
			return nullptr;
		}
	} else if (asset.compressionType == CompressionType::Lzo) {
		// GK3 data appears to be compressed with lzo1x.
		// For some reason *most* GK3 data does not consume the whole input. This still works OK.
		// It may indicate that the compressed size is larger than the compressed data.
		uint32 lzoOutSize = 0;
		if (!Common::decompressLZO1X(compressedBuffer.data(), compressedSize, buffer, decompressedSize, &lzoOutSize) || lzoOutSize != decompressedSize) {
			LOG_BARN("Error during LZO decompress of asset %s (produced %u of %u bytes).", assetName.c_str(), lzoOutSize, decompressedSize);
			free(buffer);
			return nullptr;
		}
	} else {
		LOG_BARN("Asset %s has an invalid compression type %i", assetName.c_str(), static_cast<int>(asset.compressionType));
		free(buffer);
		return nullptr;
	}

	return new Common::MemoryReadStream(buffer, decompressedSize, DisposeAfterUse::YES);
}

} // namespace GK3
