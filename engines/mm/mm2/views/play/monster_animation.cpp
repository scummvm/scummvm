/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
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

#include "mm/mm2/data/resident.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/play/monster_animation.h"
#include "common/algorithm.h"
#include "common/rendermode.h"
#include "graphics/managed_surface.h"
#include "mm/mm2/data/play_state.h"
#include "mm/mm2/gfx/animation.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/mm2.h"

namespace MM {
namespace MM2 {

void MonsterAnimationServices::release() {
	_frames = Gfx::MonsterAnimationResource();
}

bool MonsterAnimationServices::prepare(byte image, ScriptServices &scripts) {
	Common::Array<byte> &resident = g_engine->playResidentState();
	if (!image)
		return false;
	if (resident[Data::kPlayViewDark])
		scripts.clearScreenRegion(8);
	resident[Data::kMapResourcesReleased] = 0;
	Common::Array<byte> data;
	if (!g_engine->resources().readImage("monsters", data))
		return false;
	Common::Array<byte> background;
	if (!g_engine->getScreen()->captureRegion(Common::Rect(64, 32, 160, 128), background, g_engine->renderMode() == Common::kRenderCGA))
		return false;
	const Gfx::ImageFormat format = g_engine->renderMode() == Common::kRenderCGA ?
		Gfx::kImageFormatCGA4 : Gfx::kImageFormatEGA16;
	return _frames.prepare(data.data(), data.size(), image, format, background.data(), background.size()) &&
		Gfx::applyMonsterAnimation(_frames, resident.data(), resident.size());
}

Gfx::AnimationResult MonsterAnimationServices::advance(Gfx::AnimationPlayback &playback, uint16 &key) {
	Common::Array<byte> &resident = g_engine->playResidentState();
	return playback.advance(resident.data(), resident.size(), key,
		[this](uint16 frame, uint16 x, uint16 y) { return drawAnimationFrame(frame, x, y); });
}

bool MonsterAnimationServices::drawAnimationFrame(uint16 frame, uint16 x, uint16 y) {
	const Common::Array<byte> *pixels = _frames.frame(frame);
	if (!pixels || x > 224 || y > 104)
		return false;
	g_engine->getScreen()->copyRectToSurface(pixels->data(), 96, x, y, 96, 96);
	g_engine->updateScreen();
	return true;
}

} // namespace MM2
} // namespace MM
