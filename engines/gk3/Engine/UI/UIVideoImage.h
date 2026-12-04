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

// A UI image that displays a video.
//
#ifndef GK3_ENGINE_UI_UIVIDEOIMAGE_H
#define GK3_ENGINE_UI_UIVIDEOIMAGE_H

#include "gk3/Engine/UI/UIImage.h"

#include <functional>
#include <string>

namespace GK3 {

class Texture;
struct VideoState;

class UIVideoImage : public UIImage
{
public:
    UIVideoImage(Actor* owner);
    ~UIVideoImage();

    bool Play(const std::string& videoName, const std::function<void()>& callback = nullptr);
    bool Play(const std::string& videoName, const Color32& transparentColor, const std::function<void()>& callback = nullptr);
    void Stop();

    bool IsPlaying() const;

protected:
    void OnUpdate(float deltaTime) override;

private:
    // The video being played.
    VideoState* mVideo = nullptr;

    // The texture the video is rendering to and which is being displayed by this image.
    Texture* mVideoTexture = nullptr;

    // A callback to fire when video playback ends (either naturally or prematurely).
    std::function<void()> mCallback = nullptr;

    void EndVideoPlayback();
};

} // namespace GK3

#endif
