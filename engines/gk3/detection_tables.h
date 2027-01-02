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

#ifndef GK3_DETECTION_TABLES_H
#define GK3_DETECTION_TABLES_H

namespace GK3 {

const PlainGameDescriptor gk3Games[] = {
	{"gk3", "Gabriel Knight 3: Blood of the Sacred, Blood of the Damned"},
	{nullptr, nullptr}};

const ADGameDescription gameDescriptions[] = {
	// English, GOG.com release
	{
		"gk3",
		nullptr,
		AD_ENTRY1s("core.brn", "355f5c6f7bad05e9281c64139e097fe6", 20371088),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO1(GUIO_NOMIDI)},

	// Polish: English data plus pl.brn next to the executable
	{
		"gk3",
		nullptr,
		AD_ENTRY2s("core.brn", "355f5c6f7bad05e9281c64139e097fe6", 20371088,
				   "pl.brn", nullptr, AD_NO_SIZE),
		Common::PL_POL,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO1(GUIO_NOMIDI)},

	// Italian, CD release
	{
		"gk3",
		nullptr,
		AD_ENTRY1s("core.brn", "33e111bfa5793a231d6248a99a33997d", 10512448),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO1(GUIO_NOMIDI)},

	AD_TABLE_END_MARKER};

} // End of namespace GK3

#endif
