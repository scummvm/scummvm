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

#include "director/vendor/u3d/IFXHistogramDynamic.h"

namespace Director {

static const uint32 kMaximumSymbolInHistogram = 0x0000FFFF;

IFXHistogramDynamic::IFXHistogramDynamic(uint32 elephant) : m_uElephant(elephant) {
	m_pu16SymbolCount.resize(100);
	m_pu16CumulativeCount4.resize(25);
	m_pu16SymbolCount[0] = 1;
	m_pu16CumulativeCount4[0] = 1;
}

uint32 IFXHistogramDynamic::GetSymbolFreq(uint32 symbol) const {
	return symbol < m_pu16SymbolCount.size() ? m_pu16SymbolCount[symbol] : 0;
}

uint32 IFXHistogramDynamic::GetCumSymbolFreq(uint32 symbol) const {
	if (symbol >= m_pu16SymbolCount.size())
		return GetTotalSymbolFreq();

	uint32 result = GetTotalSymbolFreq() - m_pu16CumulativeCount4[symbol >> 2];
	for (uint32 i = symbol & ~3; i < symbol; i++)
		result += m_pu16SymbolCount[i];
	return result;
}

uint32 IFXHistogramDynamic::GetSymbolFromFreq(uint32 cumulativeFrequency) const {
	// Find the last group of four which starts at or below the frequency
	uint32 low = 0;
	uint32 high = m_pu16CumulativeCount4.size();
	while (high - low > 1) {
		uint32 mid = (low + high) / 2;
		if (cumulativeFrequency >= GetTotalSymbolFreq() - m_pu16CumulativeCount4[mid])
			low = mid;
		else
			high = mid;
	}

	uint32 symbol = low << 2;
	while (symbol + 1 < m_pu16SymbolCount.size() && cumulativeFrequency >= GetCumSymbolFreq(symbol + 1))
		symbol++;
	return symbol;
}

void IFXHistogramDynamic::AddSymbol(uint32 symbol) {
	if (symbol > kMaximumSymbolInHistogram)
		return;

	if (m_pu16CumulativeCount4[0] >= m_uElephant) {
		uint32 sum = 0;
		for (uint32 i = m_pu16SymbolCount.size(); i-- > 0;) {
			m_pu16SymbolCount[i] >>= 1;
			sum += m_pu16SymbolCount[i];
			if ((i & 3) == 0)
				m_pu16CumulativeCount4[i >> 2] = sum;
		}

		// But don't lose the escape
		m_pu16SymbolCount[0]++;
		m_pu16CumulativeCount4[0]++;
	}

	if (symbol >= m_pu16SymbolCount.size()) {
		// Whole groups of four, with some room to grow
		uint32 groups = (symbol >> 2) + 26;
		m_pu16SymbolCount.resize(groups * 4);
		m_pu16CumulativeCount4.resize(groups);
	}

	m_pu16SymbolCount[symbol]++;
	for (uint32 i = 0; i <= symbol >> 2; i++)
		m_pu16CumulativeCount4[i]++;
}

} // End of namespace Director
