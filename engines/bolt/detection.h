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

#ifndef BOLT_DETECTION_H
#define BOLT_DETECTION_H

#include "engines/advancedDetector.h"

namespace Bolt {

extern const PlainGameDescriptor boltGames[];

extern const ADGameDescription gameDescriptions[];

#define GAMEOPTION_EXTEND_SCREEN GUIO_GAMEOPTIONS1
#define GAMEOPTION_CDI_TV_STANDARD GUIO_GAMEOPTIONS2

} // End of namespace Bolt

class BoltMetaEngineDetection : public AdvancedMetaEngineDetection<ADGameDescription> {
public:
	BoltMetaEngineDetection();
	~BoltMetaEngineDetection() override {}

	const char *getName() const override {
		return "bolt";
	}

	const char *getEngineName() const override {
		return "BOLT";
	}

	const char *getOriginalCopyright() const override {
		return "(C) 1993-1995 Philips Interactive Media";
	}
};

#endif // BOLT_DETECTION_H
