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

#ifndef NGI_ANIGAMES_MODEL_MATHCONST_H
#define NGI_ANIGAMES_MODEL_MATHCONST_H

namespace NGI {

namespace AniGames {

class IniFile;

// The values of math.cod (Math_loadCod 440520, the table off_470B18) and the ones derived from them
struct MathConstants {
	enum Species {
		kMusk = 0,
		kRoe = 1,
		kDeer = 2
	};

	// a prey species: density limits, females, young, predation, food, winter survival
	struct Prey {
		float _densityMin = 0;
		float _densityMax = 0;
		float _females = 0;
		float _young = 0;
		float _predation = 0;
		float _food = 0;
		float _soy = 1;
		float _salt = 1;
		float _survival = 0;
		// (females * young + 1) * survival
		float _growth = 0;
		// the survival of the epizootic: first stage, second stage, shot
		float _epizootic[3] = { 0, 0, 0 };
	};

	// mus (482FA0..), roe, der
	Prey _prey[3];

	// leo
	float _leoFemales = 0;
	float _leoYoung = 0;
	float _leoRequired = 0;
	float _leoGainDown = 0;
	float _leoGainUp = 0;
	float _leoSurvival = 0;
	// flt_482F68
	float _leoGrowth = 0;
	// flt_482F6C: 1 or the gain of a leopard rescue (Math_setLeopardFactor 440350)
	float _leoFactor = 1;

	// poa
	float _poachBase = 0;
	float _hunting = 0;
	float _reserve = 0;
	float _education[5] = { 0, 0, 0, 0, 0 };
	float _employment[3] = { 0, 0, 0 };
	float _patrolFull = 0;
	float _patrolNone = 0;
	// flt_483020 and flt_483024
	float _poachTotal = 0;
	float _protectTotal = 0;

	// win, fir, def
	float _winterSoy = 0;
	float _winterFood = 0;
	float _fireFood[3] = { 0, 0, 0 };
	float _fireLeo[3] = { 0, 0, 0 };
	float _defence = 0;
	// flt_483054: 1 or the defence factor (Math_setFactor 440330)
	float _defenceFactor = 1;

	// flt_482F60, flt_482F5C, flt_482F58 (the static initialisers 440820, 440840, 440860)
	float _cellArea;
	float _cellArea100;
	float _densityScale;

	MathConstants();

	// Curve_efficiency (43AD80): the share of the patrol that the cells of the area give
	double curveEfficiency(int cells) const;

	// Math_loadCod (440520)
	void load(const IniFile &ini);
	// Math_deriveConstants (440750)
	void derive();
	// Math_setFactor (440330), Math_setLeopardFactor (440350)
	void setDefenceFactor(int mode);
	void setLeopardFactor(int mode);
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
