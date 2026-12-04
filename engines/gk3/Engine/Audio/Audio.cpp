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

#include "gk3/Engine/Audio/Audio.h"

#include <iostream>

#include "gk3/Engine/Audio/AudioManager.h"
#include "BinaryReader.h"
#include "gk3/Engine/Reports/ReportManager.h"

namespace GK3 {

TYPEINFO_INIT(Audio, Asset, GENERATE_TYPE_ID)
{

}

Audio::~Audio()
{
    delete[] mDataBuffer;

    // FMOD allocates memory internally when playing an Audio file. Let it know it can get free of that memory.
    gAudioManager.ReleaseAudioData(this);
}

void Audio::Load(AssetData& data)
{
    // Take ownership of the data buffer.
    mDataBuffer = data.bytes.release();
    mDataBufferLength = data.length;

    // The audio manager can read this data as-is (it's just WAV data).
    // But parsing it can be helpful to retrieve some info, like duration, for later use.
    BinaryReader reader(mDataBuffer, mDataBufferLength);

    // First 4 bytes: chunk ID "RIFF".
    std::string identifier = reader.ReadString(4);
    if(identifier != "RIFF")
    {
        LOG_ERROR("WAV file does not have RIFF identifier!");
        return;
    }

    // Next is the chunk size, minus 8 bytes (for what we've already read).
    reader.ReadUInt();

    // Next 4 bytes: format ID "WAVE".
    identifier = reader.ReadString(4);
    if(identifier != "WAVE")
    {
        LOG_ERROR("WAV file does not have WAVE identifier!");
        return;
    }

    // Next, we have one or more chunks containing WAVE data.
    // The subchunk identifier should be "fmt ".
    identifier = reader.ReadString(4);
    if(identifier != "fmt ")
    {
        LOG_ERROR("WAV file chunk didn't start with 'fmt ' identifier!");
        return;
    }

    // 4 bytes: length of the subchunk data.
    uint32_t chunkSize = reader.ReadUInt();

    // From here: "fact" chunk is formatChunkSize bytes ahead.
    // Or, for PCM, "data" chunk is formatChunkSize bytes ahead.
    // The next bit of data (format) indicates PCM vs other.

    // 2 bytes: the format used by the data.
    uint16_t format = reader.ReadUShort();
    //mIsMusic = (format == kMp3Format);

    // 2 bytes: the number of channels (1 = mono, 2 = stereo, etc).
    reader.ReadUShort();

    // 4 bytes: the sample rate (e.g. 44100).
    reader.ReadUInt();

    // 4 bytes: data rate ((sampleRate * bitsPerSample * channels) / 8).
    uint32_t byteRate = reader.ReadUInt();

    // 2 bytes: data block size in bytes (bitsPerSample * channels)
    // 2 bytes: bits per sample
    reader.Skip(4);

    // The minimum fmt chunk size is 16. If there's 18, it means an extension size is present.
    // If the chunk size is 40, it means an extensions size AND extension data are present!
    if(chunkSize > 16)
    {
        // 2 bytes: size of extension, which is appended to end of format chunk.
        //TODO: Read extension data.
        unsigned short extensionSize = reader.ReadUShort();
        reader.Skip(extensionSize);
    }

    // If format is NOT PCM (0x0001), there is a "fact" chunk.
    if(format != kFormatPCM)
    {
        identifier = reader.ReadString(4);
        if(identifier != "fact")
        {
            LOG_ERROR("Non-PCM WAV file is missing fact chunk!");
            return;
        }

        //TODO: Read fact chunk data.
        unsigned int factChunkSize = reader.ReadUInt();
        reader.Skip(factChunkSize);
    }

    // We should now be at the "data" chunk.
    identifier = reader.ReadString(4);
    if(identifier != "data")
    {
        LOG_ERROR("WAV file is missing data chunk!");
        return;
    }

    uint32_t dataChunkSize = reader.ReadUInt();
    //std::cout << "Data chunk size is " << dataChunkSize << std::endl;

    mDuration = static_cast<float>(dataChunkSize) / static_cast<float>(byteRate);
}

} // namespace GK3
