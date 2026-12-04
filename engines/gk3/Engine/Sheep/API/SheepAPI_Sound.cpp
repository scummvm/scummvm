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

#include "gk3/Engine/Sheep/API/SheepAPI_Sound.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Audio/Audio.h"
#include "gk3/Engine/Audio/AudioManager.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/GK3/Audio/SoundtrackPlayer.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

using namespace std;

shpvoid EnableSound(const std::string& soundType)
{
    if(soundType.empty() || StringUtil::EqualsIgnoreCase(soundType, "global"))
    {
        gAudioManager.SetMuted(false);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "sfx"))
    {
        gAudioManager.SetMuted(AudioType::SFX, false);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "dialogue"))
    {
        gAudioManager.SetMuted(AudioType::VO, false);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "ambient"))
    {
        gAudioManager.SetMuted(AudioType::Ambient, false);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "music"))
    {
        gAudioManager.SetMuted(AudioType::Music, false);
    }
    else
    {
        gReportManager.Log("Error", StringUtil::Format("Error: unrecognized game sound type: %s.", soundType.c_str()));
        ExecError();
    }
    return 0;
}
RegFunc1(EnableSound, void, string, IMMEDIATE, DEV_FUNC);

shpvoid DisableSound(const std::string& soundType)
{
    if(soundType.empty() || StringUtil::EqualsIgnoreCase(soundType, "global"))
    {
        gAudioManager.SetMuted(true);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "sfx"))
    {
        gAudioManager.SetMuted(AudioType::SFX, true);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "dialogue"))
    {
        gAudioManager.SetMuted(AudioType::VO, true);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "ambient"))
    {
        gAudioManager.SetMuted(AudioType::Ambient, true);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "music"))
    {
        gAudioManager.SetMuted(AudioType::Music, true);
    }
    else
    {
        gReportManager.Log("Error", StringUtil::Format("Error: unrecognized game sound type: %s.", soundType.c_str()));
        ExecError();
    }
    return 0;
}
RegFunc1(DisableSound, void, string, IMMEDIATE, DEV_FUNC);

int GetVolume(const std::string& soundType)
{
    if(soundType.empty() || StringUtil::EqualsIgnoreCase(soundType, "global"))
    {
        return static_cast<int>(gAudioManager.GetMasterVolume() * 100);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "sfx"))
    {
        return static_cast<int>(gAudioManager.GetVolume(AudioType::SFX) * 100);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "dialogue"))
    {
        return static_cast<int>(gAudioManager.GetVolume(AudioType::VO) * 100);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "ambient"))
    {
        return static_cast<int>(gAudioManager.GetVolume(AudioType::Ambient) * 100);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "music"))
    {
        return static_cast<int>(gAudioManager.GetVolume(AudioType::Music) * 100);
    }
    else
    {
        gReportManager.Log("Error", StringUtil::Format("Error: unrecognized game sound type: %s.", soundType.c_str()));
        ExecError();
        return 0;
    }
}
RegFunc1(GetVolume, int, string, IMMEDIATE, DEV_FUNC);

shpvoid SetVolume(const std::string& soundType, int volume)
{
    // Clamp volume 0-100.
    volume = Math::Clamp(volume, 0, 100);

    // Internally, volumes are 0.0f - 1.0f. So, convert it.
    float volumeNormalized = static_cast<float>(volume) / 100.0f;

    // Aaaand set it.
    if(soundType.empty() || StringUtil::EqualsIgnoreCase(soundType, "global"))
    {
        gAudioManager.SetMasterVolume(volumeNormalized);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "sfx"))
    {
        gAudioManager.SetVolume(AudioType::SFX, volumeNormalized);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "dialogue"))
    {
        gAudioManager.SetVolume(AudioType::VO, volumeNormalized);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "ambient"))
    {
        gAudioManager.SetVolume(AudioType::Ambient, volumeNormalized);
    }
    else if(StringUtil::EqualsIgnoreCase(soundType, "music"))
    {
        gAudioManager.SetVolume(AudioType::Music, volumeNormalized);
    }
    else
    {
        gReportManager.Log("Error", StringUtil::Format("Error: unrecognized game sound type: %s.", soundType.c_str()));
        ExecError();
    }
    return 0;
}
RegFunc2(SetVolume, void, string, int, IMMEDIATE, DEV_FUNC);

shpvoid PlaySound(const std::string& soundName)
{
    Audio* audio = gAssetManager.LoadAsset<Audio>(soundName, AssetScope::Scene);
    if(audio != nullptr)
    {
        gAudioManager.PlaySFX(audio, AddWait());
    }
    return 0;
}
RegFunc1(PlaySound, void, string, WAITABLE, REL_FUNC);

shpvoid StopSound(const std::string& soundName)
{
    // For a sound to play, it must be loaded already anyway.
    // And if it's null, the Stop function handles that.
    gAudioManager.Stop(gAssetManager.LoadAsset<Audio>(soundName, AssetScope::Scene));
    return 0;
}
RegFunc1(StopSound, void, string, IMMEDIATE, REL_FUNC);

shpvoid StopAllSounds()
{
    gAudioManager.StopAll();
    return 0;
}
RegFunc0(StopAllSounds, void, IMMEDIATE, REL_FUNC);

shpvoid PlaySoundTrack(const std::string& soundtrackName)
{
    Soundtrack* soundtrack = gAssetManager.LoadAsset<Soundtrack>(soundtrackName, AssetScope::Scene);
    if(soundtrack != nullptr)
    {
        gSceneManager.GetScene()->GetSoundtrackPlayer()->Play(soundtrack);
    }
    return 0;
}
RegFunc1(PlaySoundTrack, void, string, WAITABLE, REL_FUNC);

shpvoid StopSoundTrack(const std::string& soundtrackName)
{
    // Soundtrack must already be loaded to be playing. So, just load and pass in pointer.
    // If it is null, Stop handles that for us.
    gSceneManager.GetScene()->GetSoundtrackPlayer()->Stop(gAssetManager.LoadAsset<Soundtrack>(soundtrackName, AssetScope::Scene));
    return 0;
}
RegFunc1(StopSoundTrack, void, string, IMMEDIATE, REL_FUNC);

shpvoid StopAllSoundTracks()
{
    gSceneManager.GetScene()->GetSoundtrackPlayer()->StopAll();
    return 0;
}
RegFunc0(StopAllSoundTracks, void, IMMEDIATE, REL_FUNC);

} // namespace GK3
