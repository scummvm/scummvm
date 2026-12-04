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

// Data stored at the beginning of a save file.
// Mostly bookkeeping, save file summary, and thumbnail.
//
#ifndef GK3_ENGINE_PERSISTENCE_PERSISTHEADER_H
#define GK3_ENGINE_PERSISTENCE_PERSISTHEADER_H

#include "common/memstream.h"
#include "common/ptr.h"
#include "common/str.h"

#include "gk3/Engine/Persistence/PersistState.h"
#include "gk3/Engine/Rendering/PNGCodec.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/Util/TextEncoding/TextEncode.h"

namespace GK3 {

struct SaveHeader {
	// Constants for identifying the save file.
	char productId[4] = {'G', 'K', '3', '!'};
	char saveId[4] = {'S', 'A', 'V', 'E'};

	// Save file version.
	int32_t saveVersion = 4;

	// Size of this header (after this point); always 232.
	int32_t saveHeaderSize = 232;

	// A product version number; unused - always 65536
	int32_t productVersion = 65536;

	// An executable build number.
	int32_t exeBuildNumber = 1;

	// Config exe was built in. Known values are "Release" and "Production".
	Common::String exeMode = "Production";

	// Screen width and height when save was made (why is this relevant?).
	int32_t screenWidth = 0;
	int32_t screenHeight = 0;

	// A number that starts at 1 and increments each time a save is made for the current game playthrough.
	int32_t sessionSerialId = 1;

	// The date/time the save was made.
	// It *appears* this was originally a Windows SYSTEMTIME struct.
	// There's an extra 8 bytes in the binary that I have no idea about...
	uint8_t unknown1[8];
	uint16_t year;
	uint16_t month;
	uint16_t dayOfWeek;
	uint16_t day;
	uint16_t hour;
	uint16_t minute;
	uint16_t second;
	uint16_t milliseconds;

	// Name of the machine the save was made on, 32 chars max.
	char machineName[32] = "UNKNOWN-MACHINE";

	// Name of the user logged in when the save as made, 32 chars max.
	char userName[32] = "UNKNOWN-USER";

	// Copyright message.
	char copyright[100] = "Copyright © 1999 Sierra Studios. All rights reserved.";

	void OnPersist(PersistState &ps) {
		ps.Xfer(productId, 4);
		ps.Xfer(saveId, 4);
		ps.Xfer(saveVersion);
		ps.Xfer(saveHeaderSize);

		ps.Xfer(productVersion);
		ps.Xfer(exeBuildNumber);
		ps.Xfer(exeMode);

		ps.Xfer(screenWidth);
		ps.Xfer(screenHeight);

		ps.Xfer(sessionSerialId);

		ps.Xfer(year);
		ps.Xfer(month);
		ps.Xfer(dayOfWeek);
		ps.Xfer(day);
		ps.Xfer(hour);
		ps.Xfer(minute);
		ps.Xfer(second);
		ps.Xfer(milliseconds);

		ps.Xfer(machineName, 32);
		ps.Xfer(userName, 32);
		ps.Xfer(copyright, 100);
	}
};

struct PersistHeader {
	int32_t saveVersion = 1;

	// User-specified save description.
	Common::String userDescription;

	// Location and timeblock for the save.
	Common::String location;
	Common::String timeblock;

	// Current and max score.
	int32_t score = 0;
	int32_t maxScore = 0;

	// Current CD number.
	int32_t cdNumber = 1;

	// The thumbnail. Owned by this struct.
	Common::ScopedPtr<Texture> thumbnailTexture = nullptr;

	void OnPersist(PersistState &ps) {
		ps.Xfer(saveVersion);
		ps.Xfer(userDescription);
		ps.Xfer(location);
		ps.Xfer(timeblock);
		ps.Xfer(score);
		ps.Xfer(maxScore);
		ps.Xfer(cdNumber);

		// Guard against any invalid characters in the user description.
		if (ps.isLoading()) {
			userDescription = Utf8::ReplaceInvalid(userDescription);
		}

		if (ps.isSaving()) {
			// The thumbnail is stored as a PNG, prefixed by its size in bytes (zero if there's no thumbnail).
			Common::MemoryWriteStreamDynamic pngWriter(DisposeAfterUse::YES);
			uint32_t thumbnailSize = 0;
			if (thumbnailTexture != nullptr) {
				PNG::ImageData imageData;
				imageData.width = thumbnailTexture->GetWidth();
				imageData.height = thumbnailTexture->GetHeight();
				imageData.bytesPerPixel = thumbnailTexture->GetBytesPerPixel();
				imageData.pixelData = thumbnailTexture->GetPixelData();

				if (PNG::Encode(imageData, pngWriter) == PNG::CodecResult::Success) {
					thumbnailSize = static_cast<uint32_t>(pngWriter.size());
				}
			}

			ps.Xfer(thumbnailSize);
			if (thumbnailSize > 0) {
				ps.Xfer(pngWriter.getData(), thumbnailSize);
			}
		} else if (ps.isLoading()) {
			uint32_t thumbnailSize = 0;
			ps.Xfer(thumbnailSize);

			if (thumbnailSize > 0) {
				// The PNG decoder may not stop exactly at the end of the PNG data, so always seek to where the thumbnail ends.
				Common::SeekableReadStream *stream = ps.GetReadStream();
				int64 thumbnailEnd = stream->pos() + thumbnailSize;
				thumbnailTexture = Common::ScopedPtr<Texture>(new Texture(*stream));
				stream->seek(thumbnailEnd);
			}
		}
	}
};

} // namespace GK3

#endif
