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

#include "gk3/Engine/Util/FlagSet.h"

#include "gk3/Engine/Reports/ReportManager.h"

namespace GK3 {

bool FlagSet::Get(const Common::String &flag) const {
	// If the flag exists, it implies a "true" value.
	// Absence of flag implies "false" value.
	auto it = mFlags.find(flag);
	return it != mFlags.end();
}

void FlagSet::Set(const Common::String &flag) {
	// Doesn't matter whether we are setting an already set flag.
	mFlags[flag] = true;
}

void FlagSet::Clear(const Common::String &flag) {
	// Erase the flag from the container to "clear" it.
	auto it = mFlags.find(flag);
	if (it != mFlags.end()) {
		mFlags.erase(it);
	}
}

void FlagSet::Toggle(const Common::String &flag) {
	if (Get(flag)) {
		Clear(flag);
	} else {
		Set(flag);
	}
}

void FlagSet::Dump(const Common::String &label) const {
	// Add header.
	Common::String dump;
	if (!label.empty()) {
		dump += "Dumping " + label + " flags...\n";
	} else {
		dump += "Dumping flags...\n";
	}

	// Extra space if we actually have flags.
	if (!mFlags.empty()) {
		dump += "\n";
	}

	// Add each flag to the dump.
	// TODO: Our output differs from the original game in two ways.
	// TODO: 1) We don't prepopulate (aka hard-code) every possible flag up-front.
	// TODO: 2) Flags aren't output if their values are false (since they won't be present in the set).
	for (auto &entry : mFlags) {
		dump += Common::String::format("flag \"%s\" is true\n", entry._key.c_str());
	}
	gReportManager->Log("Dump", dump);
}

} // namespace GK3
