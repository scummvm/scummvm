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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "cblood/cblood.h"
#include "cblood/screen_controller.h"
#include "common/config-manager.h"
#include "common/file.h"
#include "engines/util.h"
#include "graphics/pixelformat.h"

namespace CBlood {

CBloodEngine::CBloodEngine(OSystem *syst, const ADGameDescription *desc)
	: Engine(syst),
	  _sound(*_mixer, _resources),
	  _renderer(*syst),
	  _screens(new ScreenController(*this, *syst, *_eventMan, _state, _resources, _renderer, _sound)) {}

CBloodEngine::~CBloodEngine() {}

bool CBloodEngine::hasFeature(EngineFeature f) const {
	return f == kSupportsReturnToLauncher || f == kSupportsSavingDuringRuntime ||
			f == kSupportsLoadingDuringRuntime;
}

bool CBloodEngine::canSaveGameStateCurrently(Common::U32String *) {
	return _screens->canSave();
}

Common::Error CBloodEngine::saveGameStream(Common::WriteStream *stream, bool) {
	if (!canSaveGameStateCurrently() || !_screens->writeSave(*stream))
		return Common::kWritingFailed;

	return Common::kNoError;
}

bool CBloodEngine::canLoadGameStateCurrently(Common::U32String *) {
	return _screens->canLoad();
}

Common::Error CBloodEngine::loadGameStream(Common::SeekableReadStream *stream) {
	if (!canLoadGameStateCurrently() || !_screens->readSave(*stream))
		return Common::kReadingFailed;

	return Common::kNoError;
}

Common::Error CBloodEngine::run() {
	Common::String missingFiles;
	for (const char *name : {"ARCHE", "BLOOD_M", "BLOOD.DIK", "BLOOD_K", "BLOOD_P", "IKON.DTA"}) {
		if (!Common::File::exists(name)) {
			if (!missingFiles.empty())
				missingFiles += ", ";
			missingFiles += name;
		}
	}

	if (!missingFiles.empty())
		return Common::Error(Common::kNoGameDataFoundError, missingFiles);

	ConfMan.registerDefault("simulate_protection_failure", false);
	_state.setProtectionFailure(ConfMan.getBool("simulate_protection_failure"));
	ConfMan.registerDefault("show_border", false);
	_renderer.showBorder = ConfMan.getBool("show_border");
	_renderer.correctAspect = ConfMan.getBool("aspect_ratio");
	Common::List<Graphics::PixelFormat> formats;

	if (_renderer.stretchBorder() && ConfMan.getBool("filtering")) {
		formats.push_back(Graphics::PixelFormat(2, 5, 6, 5, 0, 11, 5, 0, 0));
		formats.push_back(Graphics::PixelFormat(2, 5, 5, 5, 0, 10, 5, 0, 0));
	}

	if (formats.empty())
		formats.push_back(Graphics::PixelFormat::createFormatCLUT8());

	initGraphics(_renderer.showBorder ? Renderer::kOutputWidth : 320, _renderer.outputHeight(), formats);

	if (!_screens->runStartup())
		return shouldQuit() ? Common::kNoError : Common::kReadingFailed;

	while (!shouldQuit()) {
		if (!_screens->finishLoad())
			return Common::kReadingFailed;

		_screens->handleInput();
		_screens->waitFrame();
	}

	return Common::kNoError;
}

} // namespace CBlood
