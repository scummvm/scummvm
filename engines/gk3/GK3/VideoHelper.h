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

// Plays videos but also adds support for captions using GK3-specific systems.
//
#ifndef GK3_GK3_VIDEOHELPER_H
#define GK3_GK3_VIDEOHELPER_H

#include <functional>

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/Animation/Animation.h"
#include "gk3/GK3/Animation/Animator.h"
#include "gk3/Engine/Platform/FileSystem.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/GK3/Scene/Scene.h"

namespace GK3 {

namespace VideoHelper
{
    inline void PlayVideoWithCaptions(const std::string& videoName, bool fullscreen, bool autoclose, const std::function<void()>& callback)
    {
        // The video name might be passed in with an extension - for example "DAY3-3.bik".
        // However, this can be a problem for localizations like Russian that use AVI files instead of BIK files!
        // We should NOT specify a file extension here, and let the video player code figure out which extension to use later.
        std::string videoNameNoExtension = Path::GetFileNameNoExtension(videoName);

        // Play video.
        gGK3UI.GetVideoPlayer()->Play(videoNameNoExtension, fullscreen, autoclose, [videoName, callback](){

            // If the video ends naturally, any associated captions will also end naturally.
            // But in case of skipping the video, be sure to stop captions prematurely as well.
            Animation* captionsAnim = gAssetManager.LoadAsset<Animation>(Path::GetFileNameNoExtension(videoName), AssetScope::Scene, "yak");
            if(captionsAnim != nullptr)
            {
                Scene::GetGlobalAnimator()->Stop(captionsAnim);
            }

            // Similarly, if video ends naturally, captions will disappear on their own.
            // But when skipping the video, we want to ensure captions hide right away.
            gGK3UI.HideAllCaptions();

            // Execute callback.
            if(callback != nullptr)
            {
                callback();
            }
        });

        // If video is playing, attempt to play associated captions.
        if(gGK3UI.GetVideoPlayer()->IsPlaying())
        {
            Animation* captionsAnim = gAssetManager.LoadAsset<Animation>(Path::GetFileNameNoExtension(videoName), AssetScope::Scene, "yak");
            if(captionsAnim != nullptr)
            {
                AnimParams yakAnimParams;
                yakAnimParams.animation = captionsAnim;
                yakAnimParams.isYak = true;
                Scene::GetGlobalAnimator()->Start(yakAnimParams);
            }
        }
    }

    inline void PlayVideoWithCaptions(const std::string& videoName, const std::function<void()>& callback)
    {
        PlayVideoWithCaptions(videoName, true, true, callback);
    }
}

} // namespace GK3

#endif
