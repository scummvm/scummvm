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

// A popup UI that shows a progress bar and a short message.
//
#ifndef GK3_GK3_UI_PROGRESSBAR_H
#define GK3_GK3_UI_PROGRESSBAR_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include "gk3/GK3/Layers/LayerManager.h"

namespace GK3 {

class UICanvas;
class UIImage;

class ProgressBar : public Actor
{
public:
    enum class Type
    {
        Generic,
        Save,
        Load
    };

    ProgressBar();

    void Show(Type type);
    void Hide();

    void SetProgress(float fraction);
    void ShowFakeProgress(float duration);

protected:
    void OnUpdate(float deltaTime) override;

private:
    // Width & height of the progress bar.
    static constexpr float kProgressBarWidth = 513.0f;
    static constexpr float kProgressBarHeight = 50.0f;

    // Layer for this UI.
    Layer mLayer;

    // Background of the progress bar.
    // Needed because context text is baked into background based on type of progress bar.
    UIImage* mBackground = nullptr;

    // A masked canvas that contains the progress bar image.
    // We need to cache this because resizing the canvas gets the progress bar effect.
    UICanvas* mProgressBarCanvas = nullptr;

    // The image inside the progress bar.
    // Needed to adjust y-pos so we get different progress bar images each time.
    UIImage* mProgressBarImage = nullptr;

    // Ideally, when you show a progress bar, you want to *actually* be able to track the progress of something.
    // But if it's just for appearances sake, or nostalgia, or the thing being tracked can't be easily tracked, you can fake the progress.
    float mFakeProgressDuration = 0.0f;
    float mFakeProgressTimer = 0.0f;
};

} // namespace GK3

#endif
