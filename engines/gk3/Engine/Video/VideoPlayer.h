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

// A dedicated "video player" UI for watching videos that aren't integrated into other UI.
//
#ifndef GK3_ENGINE_VIDEO_VIDEOPLAYER_H
#define GK3_ENGINE_VIDEO_VIDEOPLAYER_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include <functional>
#include <string>

#include "gk3/GK3/Layers/LayerManager.h"
#include "Vector2.h"

namespace GK3 {

class UIImage;
class UIVideoImage;
struct VideoState;

class VideoPlayer : public Actor
{
public:
    VideoPlayer();

    void Show();
    void Hide();

    void Play(const std::string& videoName, bool fullscreen, bool autoclose, const std::function<void()>& callback);
    void Stop();

    bool IsPlaying() const;

    void AllowSkip(bool allow) { mAllowSkip = allow; }

protected:
    void OnUpdate(float deltaTime) override;

private:
    Layer mLayer;

    // A background image that takes up the full screen behind a video.
    // When playing a "fullscreen" video, this is totally black.
    // For non-fullscreen videos, it is slightly alpha'd so you can see below it.
    UIImage* mVideoBackgroundImage = nullptr;

    // If desired video playback size doesn't match the actual video, a solid black letterbox is applied.
    UIImage* mVideoLetterbox = nullptr;

    // Image that displays the actual video.
    UIVideoImage* mVideoImage = nullptr;

    // Position to show the video on-screen. Zero is center of screen.
    Vector2 mVideoPosition;

    // Size of video on-screen. Fullscreen by default.
    enum class SizeMode
    {
        Native,         // Video plays at its native size.
        Fullscreen,     // Video plays in fullscreen (but with a maximum of 2x upscale).
        Custom          // Video plays at a completely custom size.
    };
    SizeMode mVideoSizeMode = SizeMode::Native;

    // The custom video size when "Custom" video size mode is used.
    Vector2 mCustomVideoSize;

    // If true, video is letterboxed if aspect ratio of video doesn't match
    // aspect ratio of the on-screen area where the video is being displayed.
    bool mLetterbox = true;

    // If true, video will automatically close (i.e. hide itself) when end of playback is reached.
    bool mAutoclose = true;

    // Callback that is fired when video playback stops (either due to EOF or skip).
    std::function<void()> mStopCallback = nullptr;

    // If true, pressing ESC will skip the movie.
    bool mAllowSkip = true;

    void RefreshUI();
};

} // namespace GK3

#endif
