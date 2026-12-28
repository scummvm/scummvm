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

namespace MagicTurn {

const PlainGameDescriptor magicTurnGames[] = {
	{ "magicturn", "Magic Turn" },
	{ nullptr, nullptr }
};

const ADGameDescription gameDescriptions[] = {
	// La casa magica
	{
		"magicturn",
		nullptr,
		AD_ENTRY2s("bee_c.mbc", "8c426cf16d94b2d1a56157478b5563f7", 406459,
				   "bee_t.mbc", "88aa464061dd5400284e736c496addbf", 73399),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_INVERT_Y)
	},

	// Полный улёт
	{
		"magicturn",
		nullptr,
		AD_ENTRY2s("bee_c.mbc", "fc1f84db4c51d75f7950103af8659635", 405698,
				   "bee_t.mbc", "9b5764590989323dd3313e5c15681920", 66770),
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_INVERT_Y)
	},

	AD_TABLE_END_MARKER
};

} // End of namespace MagicTurn
