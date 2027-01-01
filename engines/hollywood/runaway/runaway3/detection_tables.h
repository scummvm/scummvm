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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY3_DETECTION_TABLES_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY3_DETECTION_TABLES_H

	{
		"runaway3",
		"Demo",
		AD_ENTRY3s("RESOURCE.000", "deefd0a22898d978a490032696f7c589", 59298524,
			"RESOURCE.B90", "8bdf75444c65a5f37372b624f2bec90f", 65674243,
			"RESOURCE.B99", "f00d5cb8e779f1afdd0a615de01c2821", 2116202),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_DEMO | ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},

	// The three archives in the original Spanish entry are shared by both
	// releases. The localized caption bank gives the US release a closer match.
	{
		"runaway3",
		"GOG",
		AD_ENTRY4s("RESOURCE.000", "5d117efce903941b5339d51f1340dd71", 137352160,
			"RESOURCE.005", "f9bcc6ae74c0b680545a71828255c11c", 479692,
			"RESOURCE.D02", "dee514b346f47cc9dbf7052189c14287", 55708821,
			"RESOURCE.F03", "723a880ce4a422fb4dc73f4903f1a1b7", 28475687),
		Common::EN_USA,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},

	{
		"runaway3",
		"GOG",
		AD_ENTRY3s("RESOURCE.000", "5d117efce903941b5339d51f1340dd71", 137352160,
			"RESOURCE.D02", "dee514b346f47cc9dbf7052189c14287", 55708821,
			"RESOURCE.F03", "723a880ce4a422fb4dc73f4903f1a1b7", 28475687),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},

#endif
