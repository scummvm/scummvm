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

#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/mathconst.h"

namespace NGI {

namespace AniGames {

double MathConstants::curveEfficiency(int cells) const {
	const float area = (float)((double)cells * (double)_cellArea100);

	if ((double)area == 0.0)
		return 0.0;

	if ((double)area <= (double)_patrolFull)
		return 1.0;

	if ((double)area >= (double)_patrolNone)
		return 0.0;

	const double curve = ((double)_patrolFull - (double)area) / ((double)_patrolNone - (double)_patrolFull) + 1.0;

	return curve > 1.0 ? 1.0 : curve;
}

MathConstants::MathConstants() {
	_cellArea = (float)(2.8125 * 2.8125);
	_cellArea100 = (float)((double)_cellArea * 100.0);
	_densityScale = (float)(1000.0 / _cellArea100);
}

// Math_loadCod (440520)
void MathConstants::load(const IniFile &ini) {
	static const char *const kSpecies[3] = { "mus", "roe", "der" };
	static const char *const kEducation[5] = { "k_edu_lec", "k_edu_sch", "k_edu_smi", "k_edu_sep", "k_edu_scr" };
	static const char *const kEmployment[3] = { "k_emp_agr", "k_emp_frs", "k_emp_eco" };
	static const char *const kFireFood[3] = { "k_fn1", "k_fn2", "k_fn3" };
	static const char *const kFireLeo[3] = { "k_fl1", "k_fl2", "k_fl3" };
	static const char *const kEpizootic[3][3] = {
		{ "k_mus_ep1", "k_mus_ep2", "k_mus_sho" },
		{ "k_roe_ep1", "k_roe_ep2", "k_roe_sho" },
		{ "k_der_ep1", "k_der_ep2", "k_der_sho" }
	};

	for (int i = 0; i < 3; i++) {
		Prey &prey = _prey[i];
		const char *name = kSpecies[i];

		prey._densityMin = ini.getFloat(name, "k_dni");
		prey._densityMax = ini.getFloat(name, "k_dnm");
		prey._females = ini.getFloat(name, "k_fem");
		prey._young = ini.getFloat(name, "k_chl");
		prey._predation = ini.getFloat(name, "k_prd");
		prey._food = ini.getFloat(name, "k_fod");

		// the table has no soy and salt cells for the musk deer
		if (i != kMusk) {
			prey._soy = ini.getFloat(name, "k_soy");
			prey._salt = ini.getFloat(name, "k_sol");
		}

		prey._survival = ini.getFloat(name, "k_dth");

		for (int j = 0; j < 3; j++)
			prey._epizootic[j] = ini.getFloat("epz", kEpizootic[i][j]);
	}

	_leoFemales = ini.getFloat("leo", "k_fem");
	_leoYoung = ini.getFloat("leo", "k_chl");
	_leoRequired = ini.getFloat("leo", "k_req");
	_leoGainDown = ini.getFloat("leo", "k_gnd");
	_leoGainUp = ini.getFloat("leo", "k_gnu");
	_leoSurvival = ini.getFloat("leo", "k_dth");

	_poachBase = ini.getFloat("poa", "k_poa");
	_hunting = ini.getFloat("poa", "k_hun");
	_reserve = ini.getFloat("poa", "k_rsv");

	for (int i = 0; i < 5; i++)
		_education[i] = ini.getFloat("poa", kEducation[i]);

	for (int i = 0; i < 3; i++)
		_employment[i] = ini.getFloat("poa", kEmployment[i]);

	_patrolFull = ini.getFloat("poa", "k_eff_are");
	_patrolNone = ini.getFloat("poa", "k_max_are");

	_winterSoy = ini.getFloat("win", "k_wns");
	_winterFood = ini.getFloat("win", "k_wnf");

	for (int i = 0; i < 3; i++) {
		_fireFood[i] = ini.getFloat("fir", kFireFood[i]);
		_fireLeo[i] = ini.getFloat("fir", kFireLeo[i]);
	}

	_defence = ini.getFloat("def", "k_def");

	derive();
}

// Math_deriveConstants (440750)
void MathConstants::derive() {
	setDefenceFactor(0);
	setLeopardFactor(0);

	_leoGrowth = (float)(((double)_leoFemales * _leoYoung + 1.0) * _leoSurvival);

	for (int i = 0; i < 3; i++)
		_prey[i]._growth = (float)(((double)_prey[i]._females * _prey[i]._young + 1.0) * _prey[i]._survival);

	_poachTotal = _hunting + _poachBase;
	_protectTotal = (float)((double)_reserve + 0.2);
}

// Math_setFactor (440330)
void MathConstants::setDefenceFactor(int mode) {
	_defenceFactor = mode == 1 ? _defence : 1.0f;
}

// Math_setLeopardFactor (440350)
void MathConstants::setLeopardFactor(int mode) {
	if (mode == 1)
		_leoFactor = _leoGainDown;
	else if (mode == 2)
		_leoFactor = _leoGainUp;
	else
		_leoFactor = 1.0f;
}

} // End of namespace AniGames

} // End of namespace NGI
