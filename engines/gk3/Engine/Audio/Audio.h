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

// Audio data - feed to audio system to hear it!
//
#ifndef GK3_ENGINE_AUDIO_AUDIO_H
#define GK3_ENGINE_AUDIO_AUDIO_H

#include "gk3/Engine/Assets/Asset.h"

#include "common/ptr.h"
#include "common/str.h"

namespace GK3 {

class Audio : public Asset {
	TYPEINFO_SUB(Audio, Asset);

public:
	Audio(const Common::String &name, AssetScope scope) : Asset(name, scope) {}
	~Audio() override;

	void Load(AssetData &data);

	// The WAV data is shared, so playing streams can keep it alive after this asset is unloaded.
	const Common::SharedPtr<uint8_t> &GetDataBuffer() const { return mDataBuffer; }
	uint32_t GetDataBufferLength() const { return mDataBufferLength; }

	float GetDuration() const { return mDuration; }

private:
	// Audio data buffer - the contents of WAV file in memory.
	Common::SharedPtr<uint8_t> mDataBuffer;
	uint32_t mDataBufferLength = 0;

	// The length of the audio file, calculated from taking (data size / samples per second).
	float mDuration = 0.0f;
};

} // namespace GK3

#endif
