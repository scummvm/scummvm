//***************************************************************************
//
//  Copyright (c) 2000 - 2006 Intel Corporation
//
//  Licensed under the Apache License, Version 2.0 (the "License");
//  you may not use this file except in compliance with the License.
//  You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
//  Unless required by applicable law or agreed to in writing, software
//  distributed under the License is distributed on an "AS IS" BASIS,
//  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//  See the License for the specific language governing permissions and
//  limitations under the License.
//
//***************************************************************************

// Modified for ScummVM: reduced to the portable version of the code

#ifndef DIRECTOR_VENDOR_U3D_IFXHISTOGRAMDYNAMIC_H
#define DIRECTOR_VENDOR_U3D_IFXHISTOGRAMDYNAMIC_H

#include "common/array.h"

namespace Director {

// Approximate counts of the symbols seen so far. Symbol 0 is the escape, used
// for symbols which are not in the histogram.
class IFXHistogramDynamic {
public:
	// The counts are halved when their sum reaches the elephant
	IFXHistogramDynamic(uint32 elephant);

	void AddSymbol(uint32 symbol);

	uint32 GetSymbolFreq(uint32 symbol) const;
	// The sum of the counts of all smaller symbols
	uint32 GetCumSymbolFreq(uint32 symbol) const;
	uint32 GetTotalSymbolFreq() const { return m_pu16CumulativeCount4[0]; }
	// The symbol that corresponds to the given cumulative frequency
	uint32 GetSymbolFromFreq(uint32 cumulativeFrequency) const;

private:
	uint32 m_uElephant;
	Common::Array<uint16> m_pu16SymbolCount;
	Common::Array<uint16> m_pu16CumulativeCount4;	// Sum of the counts from symbol index * 4 on
};

} // End of namespace Director

#endif
