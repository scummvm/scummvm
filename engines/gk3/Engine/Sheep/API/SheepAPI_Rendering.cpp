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

#include "gk3/Engine/Sheep/API/SheepAPI_Rendering.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/GK3/VideoHelper.h"

namespace GK3 {

shpvoid PlayFullScreenMovie(const Common::String &movieName) {
	// Don't start a video during action skip. The game doesn't handle this well.
	// TODO: Double check how original game handles this.
	if (!gActionManager->IsSkippingCurrentAction()) {
		VideoHelper::PlayVideoWithCaptions(movieName, AddWait());
	}
	return 0;
}
RegFunc1(PlayFullScreenMovie, void, string, WAITABLE, REL_FUNC);

shpvoid PlayFullScreenMovieX(const Common::String &movieName, int autoclose) {
	if (!gActionManager->IsSkippingCurrentAction()) {
		VideoHelper::PlayVideoWithCaptions(movieName, true, autoclose != 0 ? true : false, AddWait());
	}
	return 0;
}
RegFunc2(PlayFullScreenMovieX, void, string, int, WAITABLE, REL_FUNC);

shpvoid PlayMovie(const Common::String &movieName) {
	if (!gActionManager->IsSkippingCurrentAction()) {
		VideoHelper::PlayVideoWithCaptions(movieName, false, true, AddWait());
	}
	return 0;
}
RegFunc1(PlayMovie, void, string, WAITABLE, REL_FUNC);

void LinkSheepAPI_Rendering() {
	PlayFullScreenMovie_Register();
	PlayFullScreenMovieX_Register();
	PlayMovie_Register();
}

} // namespace GK3
