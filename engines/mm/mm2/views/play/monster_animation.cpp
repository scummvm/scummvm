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

#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/play/monster_animation.h"
#include "common/algorithm.h"
#include "common/file.h"
#include "common/rendermode.h"
#include "graphics/managed_surface.h"
#include "mm/mm2/data/play_state.h"
#include "mm/mm2/gfx/animation.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/mm2.h"

namespace MM {
namespace MM2 {

bool MM2Engine::drawTrapFrame(uint16 frame, uint16 x, uint16 y) {
	MonsterAnimationServices &monsterAnimationServices = *_monsterAnimationServices;
	return monsterAnimationServices.drawAnimationFrame(frame, x, y);
}

bool MM2Engine::animateMonsterInput(uint16 &key) {
	MonsterAnimationServices &monsterAnimationServices = *_monsterAnimationServices;
	key = 0;
	return Gfx::processPlayAnimationStep(_playState.resident.data(),
		_playState.resident.size(), key, monsterAnimationServices);
}

void MM2Engine::freeMonsterFrames() {
	Gfx::MonsterAnimationResource &scriptMonster = _playScriptMonster;
	scriptMonster = Gfx::MonsterAnimationResource();
}

bool MM2Engine::prepareMonsterAnimation(byte image) {
	Gfx::MonsterAnimationResource &scriptMonster = _playScriptMonster;
	ScriptServices &scriptServices = *_scriptServices;
	if (!image)
		return false;
	if (_playState.resident[0x39e])
		scriptServices.clearScreenRegion(8);
	_playState.resident[0x398] = 0;
	Common::File archive;
	if (!archive.open(getImageResourceName("monsters")) || archive.size() <= 0)
		return false;
	Common::Array<byte> data;
	data.resize(archive.size());
	if (archive.read(data.data(), data.size()) != data.size())
		return false;
	Common::Array<byte> background;
	background.resize(96 * 96);
	const bool captureScreen = _renderMode == Common::kRenderCGA || !_activeDisplayPage;
	Graphics::Surface *source = captureScreen ? g_engine->getScreen()->surfacePtr() : _playDisplayPage.surfacePtr();
	if (!source || source->format.bytesPerPixel != 1 || source->w < 160 || source->h < 128) {
		if (captureScreen && source)
			g_engine->getScreen()->markAllDirty();
		return false;
	}
	for (uint y = 0; y < 96; ++y)
		Common::copy((const byte *)source->getBasePtr(64, y + 32),
			(const byte *)source->getBasePtr(64, y + 32) + 96, background.data() + y * 96);
	if (captureScreen)
		g_engine->getScreen()->markAllDirty();
	const Gfx::ImageFormat format = _renderMode == Common::kRenderCGA ?
		Gfx::kImageFormatCGA4 : Gfx::kImageFormatEGA16;
	if (!scriptMonster.prepare(data.data(), data.size(), image, format, background.data(), background.size()) ||
			!Gfx::applyMonsterAnimation(scriptMonster, _playState.resident.data(), _playState.resident.size()))
		return false;
	return true;
}

MonsterAnimationServices::MonsterAnimationServices(MM2Engine &owner, Gfx::MonsterAnimationResource &resource) :
	engine(owner), monster(resource) {}

bool MonsterAnimationServices::drawAnimationFrame(uint16 frame, uint16 x, uint16 y) {
	const Common::Array<byte> *pixels = monster.frame(frame);
	if (!pixels || x > 224 || y > 104)
		return false;
	g_engine->getScreen()->copyRectToSurface(pixels->data(), 96, x, y, 96, 96);
	g_engine->updateScreen();
	return true;
}

bool MonsterAnimationServices::waitAnimationTick(uint16 &key) {
	key = engine.waitPlayKeyboard(1);
	return !engine.shouldQuit();
}

} // namespace MM2
} // namespace MM
