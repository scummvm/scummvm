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

#include "common/memstream.h"
#include "audio/audiostream.h"
#include "audio/decoders/wave.h"

#include "gk3/Engine/Audio/Audio.h"

#include "gk3/Engine/Audio/AudioManager.h"
#include "gk3/Engine/Reports/ReportManager.h"

namespace GK3 {

TYPEINFO_INIT(Audio, Asset, GENERATE_TYPE_ID) {
}

Audio::~Audio() {
	// Let the audio manager know playing sounds must no longer reference this asset.
	gAudioManager->ReleaseAudioData(this);
}

void Audio::Load(AssetData &data) {
	// Take ownership of the data buffer.
	mDataBuffer = Common::SharedPtr<uint8_t>(data.bytes.release(), Common::ArrayDeleter<uint8_t>());
	mDataBufferLength = data.length;

	// The audio manager can read this data as-is (it's just WAV data).
	// But decoding the header is helpful to retrieve some info, like duration, for later use.
	::Audio::SeekableAudioStream *wavStream = ::Audio::makeWAVStream(new Common::MemoryReadStream(mDataBuffer, mDataBufferLength), DisposeAfterUse::YES);
	if (wavStream == nullptr) {
		LOG_ERROR("WAV file %s could not be parsed!", GetName().c_str());
		return;
	}
	mDuration = wavStream->getLength().msecs() / 1000.0f;
	delete wavStream;
}

} // namespace GK3
