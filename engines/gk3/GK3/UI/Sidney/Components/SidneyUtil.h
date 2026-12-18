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

// The Sidney computer system is a fairly complex UI, so this class just has a few helper functions/factories
// for creating UI elements more quickly/easily.
//
#ifndef GK3_GK3_UI_SIDNEY_COMPONENTS_SIDNEYUTIL_H
#define GK3_GK3_UI_SIDNEY_COMPONENTS_SIDNEYUTIL_H

#include "gk3/Engine/Util/Function.h"
#include "common/str.h"

#include "gk3/Engine/Rendering/Color32.h"
#include "gk3/Engine/Localizer.h"

namespace GK3 {

class Actor;
class SidneyButton;
class UIButton;
class UIImage;
class UILabel;
struct UINineSliceParams;

struct FilePreviewWindow {
	Actor *root = nullptr;
	UILabel *header = nullptr;
	UIImage *image = nullptr;
};

class SidneyUtil {
public:
	static Color32 TransBgColor();
	static Color32 VeryTransBgColor();

	static Actor *CreateBackground(Actor *parent);
	static SidneyButton *CreateMainMenuButton(Actor *parent, const Function<void()> &pressCallback);
	static UIButton *CreateCloseWindowButton(Actor *parent, const Function<void()> &pressCallback);

	static SidneyButton *CreateBigButton(Actor *parent);
	static SidneyButton *CreateSmallButton(Actor *parent);

	static FilePreviewWindow CreateFilePreviewWindow(Actor *parent);

	// Discards cached assets and localized text (call when assets are unloaded or the engine restarts).
	static void ResetState();

	static const UINineSliceParams &GetGrayBoxParams(const Color32 &centerColor);
	static const UINineSliceParams &GetGoldBoxParams(const Color32 &centerColor);

	static const Localizer &GetMainScreenLocalizer();
	static const Localizer &GetSearchLocalizer();
	static const Localizer &GetEmailLocalizer();
	static const Localizer &GetAnalyzeLocalizer();
	static const Localizer &GetTranslateLocalizer();
	static const Localizer &GetAddDataLocalizer();
	static const Localizer &GetMakeIdLocalizer();
	static const Localizer &GetSuspectsLocalizer();

	static int GetCurrentLSRStep();
	static void UpdateLSRState();

	static void CheckForceExitSidney307A();
};

} // namespace GK3

#endif
