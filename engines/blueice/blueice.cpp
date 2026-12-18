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

#include "common/error.h"

#include "engines/advancedDetector.h"
#include "engines/util.h"

#include "blueice/blueice.h"

namespace BlueIce {

BlueIceEngine::BlueIceEngine(OSystem *syst, const ADGameDescription *gameDesc) :
		Engine(syst), _gameDescription(gameDesc) {
}

BlueIceEngine::~BlueIceEngine() {
}

Common::Language BlueIceEngine::getLanguage() const {
	return _gameDescription->language;
}

Common::Platform BlueIceEngine::getPlatform() const {
	return _gameDescription->platform;
}

bool BlueIceEngine::hasFeature(EngineFeature f) const {
	return f == kSupportsReturnToLauncher;
}

Common::Error BlueIceEngine::run() {
	// Detection-only skeleton: nothing is implemented yet.
	GUIErrorMessage("Blue Ice is detected, but the engine is not implemented yet.");
	return Common::kNoError;
}

} // End of namespace BlueIce
