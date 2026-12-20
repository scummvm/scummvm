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

#ifndef NGI_VLADIMIR_MODULE_H
#define NGI_VLADIMIR_MODULE_H

#include "ngi/aw/lostpilots/module.h"

namespace NGI {

namespace Vladimir {

// Prince Vladimir: the arcade framework of Lostpilots with its own project
class Module : public Lostpilots::Module {
public:
	explicit Module(NGIEngine *vm) : Lostpilots::Module(vm) {}

	bool loadGameData(int scene) override;
	// Sound_play (41EF30) has no limit, this is a host mixer limit (32 channels)
	int maxSoundVoices() override { return 26; }
};

GameModule *createModule(NGIEngine *vm);

} // End of namespace Vladimir

} // End of namespace NGI

#endif
