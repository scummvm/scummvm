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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY2_DETECTION_TABLES_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY2_DETECTION_TABLES_H

	// GOG releases. RESOURCE.000 stores mutable settings and chapter progress.
	{
		"runaway2",
		"GOG",
		AD_ENTRY3s("RESOURCE.003", "4e1773632f78fe72e23f941153abbc79", 4233874,
			"RESOURCE.A05", "af06ab7059f8d6434fadaeea311ead56", 6302010,
			"RESOURCE.A10", "812f48d6015b71544a195c889599c9ce", 30082693),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	{
		"runaway2",
		"GOG",
		AD_ENTRY3s("RESOURCE.003", "4e1773632f78fe72e23f941153abbc79", 4233874,
			"RESOURCE.A05", "af06ab7059f8d6434fadaeea311ead56", 6302010,
			"RESOURCE.A10", "3460cf02a32f5b82a96bb8df62f18aae", 30231789),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// Spanish DVD release by FX Interactive.
	{
		"runaway2",
		"DVD",
		AD_ENTRY3s("RESOURCE.003", "6382097ff0792b4010aed005cfbc8699", 4509274,
			"RESOURCE.A05", "af06ab7059f8d6434fadaeea311ead56", 6302010,
			"RESOURCE.A10", "04ea3630283d0a4f41b4810250262fb6", 30244717),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// Hungarian DVD. The original hotspot labels are in the protected executable.
	{
		"runaway2",
		"DVD",
		AD_ENTRY3s("RESOURCE.003", "4e1773632f78fe72e23f941153abbc79", 4233874,
			"RESOURCE.A05", "af06ab7059f8d6434fadaeea311ead56", 6302010,
			"RESOURCE.A10", "eb08f5619bb212e5014bedcc58fd1f6a", 30276553),
		Common::HU_HUN,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},

	{
		"runaway2",
		"Demo",
		AD_ENTRY3s("RESOURCE.000", "eb575ebccd69eef6648d9a9e6fb22e19", 101448941,
			"RESOURCE.003", "c70df1ae1cdab1e47e434cd24d603426", 1207714,
			"RESOURCE.W06", "5aa3a3d837257968a8134f1760dd0a5c", 22196815),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DEMO | ADGF_UNSTABLE,
		GUIO1(GUIO_NOMIDI)
	},
	{
		"runaway2",
		"Demo",
		AD_ENTRY3s("RESOURCE.000", "6223af1375d775f4a12d7266cadd3023", 102604599,
			"RESOURCE.003", "c70df1ae1cdab1e47e434cd24d603426", 1207714,
			"RESOURCE.W06", "5aa3a3d837257968a8134f1760dd0a5c", 22196815),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DEMO | ADGF_UNSTABLE,
		GUIO1(GUIO_NOMIDI)
	},
	{
		"runaway2",
		"Demo",
		AD_ENTRY3s("RESOURCE.000", "321045e4d555b620027d5c0adcdd7f62", 98490169,
			"RESOURCE.003", "c70df1ae1cdab1e47e434cd24d603426", 1207714,
			"RESOURCE.W06", "5aa3a3d837257968a8134f1760dd0a5c", 22196815),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_DEMO | ADGF_UNSTABLE,
		GUIO1(GUIO_NOMIDI)
	},

#endif
