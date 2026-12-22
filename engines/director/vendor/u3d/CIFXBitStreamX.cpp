//***************************************************************************
//
//  Copyright (c) 1999 - 2006 Intel Corporation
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

// Modified for ScummVM: only the reading half is left, made safe for damaged data

#include "common/endian.h"

#include "director/vendor/u3d/CIFXBitStreamX.h"
#include "director/vendor/u3d/IFXACContext.h"
#include "director/vendor/u3d/IFXHistogramDynamic.h"

namespace Director {

static const uint32 kHalfMask = 0x80008000;
static const uint32 kNotHalfMask = 0x7FFF7FFF;
static const uint32 kQuarterMask = 0x40004000;
static const uint32 kNotThreeQuarterMask = 0x3FFF3FFF;

// Reverse the order of the lowest bits
static uint32 swapBits(uint32 value, int count) {
	uint32 result = 0;
	for (int i = 0; i < count; i++)
		result |= ((value >> i) & 1) << (count - 1 - i);
	return result;
}

CIFXBitStreamX::CIFXBitStreamX(const byte *data, uint32 size)
	: m_puData(data), m_uDataSize(size), m_uDataBit(0), m_bError(false),
	  m_uACHigh(0x0000ffff), m_uACLow(0), m_uACUnderflow(0), m_uElephant(0x00001FFF) {
}

CIFXBitStreamX::~CIFXBitStreamX() {
}

uint8 CIFXBitStreamX::ReadU8X() {
	return ReadSymbolContext8();
}

uint16 CIFXBitStreamX::ReadU16X() {
	uint16 low = ReadU8X();
	return low | (ReadU8X() << 8);
}

uint32 CIFXBitStreamX::ReadU32X() {
	uint32 low = ReadU16X();
	return low | ((uint32)ReadU16X() << 16);
}

float CIFXBitStreamX::ReadF32X() {
	byte buf[4];
	WRITE_LE_UINT32(buf, ReadU32X());
	return READ_LE_FLOAT32(buf);
}

Common::String CIFXBitStreamX::ReadIFXStringX() {
	uint16 length = ReadU16X();
	Common::String result;
	for (uint i = 0; i < length && !err(); i++)
		result += (char)ReadU8X();
	return result;
}

bool CIFXBitStreamX::IsCompressed(uint32 context) const {
	return context && context < uACMaxRange;
}

uint32 CIFXBitStreamX::ReadCompressedU32X(uint32 context) {
	if (!IsCompressed(context))
		return ReadU32X();

	uint32 symbol = ReadSymbol(context);
	if (symbol)
		return symbol - 1;

	// Not seen before in this context
	uint32 value = ReadU32X();
	if (context <= uACStaticFull)
		GetContext(context)->AddSymbol(value + 1);
	return value;
}

uint8 CIFXBitStreamX::ReadCompressedU8X(uint32 context) {
	if (!IsCompressed(context))
		return ReadU8X();

	uint32 symbol = ReadSymbol(context);
	if (symbol)
		return symbol - 1;

	uint8 value = ReadU8X();
	if (context <= uACStaticFull)
		GetContext(context)->AddSymbol((uint32)value + 1);
	return value;
}

// The next 32 bits
uint32 CIFXBitStreamX::GetWord(uint32 bit) const {
	uint64 value = 0;
	for (uint32 i = 0, pos = bit >> 3; i < 5 && pos + i < m_uDataSize; i++)
		value |= (uint64)m_puData[pos + i] << (i * 8);
	return value >> (bit & 7);
}

// The code word: its top bit is followed by the pending underflow bits
uint32 CIFXBitStreamX::ReadCode() const {
	return (GetWord(m_uDataBit) & 1) << 15 | swapBits(GetWord(m_uDataBit + 1 + m_uACUnderflow), 15);
}

IFXHistogramDynamic *CIFXBitStreamX::GetContext(uint32 context) {
	if (context >= m_ppACHistogram.size())
		m_ppACHistogram.resize(context + 1);

	if (!m_ppACHistogram[context])
		m_ppACHistogram[context] = Common::SharedPtr<IFXHistogramDynamic>(new IFXHistogramDynamic(m_uElephant));

	return m_ppACHistogram[context].get();
}

uint32 CIFXBitStreamX::ReadSymbol(uint32 context) {
	if (context > uACStaticFull)
		return ReadSymbolContextStatic(context);
	return ReadSymbolContextDynamic(context);
}

uint32 CIFXBitStreamX::ReadSymbolContext8() {
	// Raw bytes are stored as is while no compressed value was read
	if (m_uACHigh == 0x0000FFFF && m_uACLow == 0 && m_uACUnderflow == 0) {
		uint32 value = GetWord(m_uDataBit) & 0xFF;
		m_uDataBit += 8;
		return value;
	}

	return swapBits(ReadSymbolContextStatic(uACStaticFull + 256) - 1, 8);
}

uint32 CIFXBitStreamX::ReadSymbolContextStatic(uint32 context) {
	uint32 total = context - uACStaticFull;
	uint32 range = m_uACHigh + 1 - m_uACLow;
	if (err() || range == 0 || range > 0x10000) {
		m_bError = true;
		return 1;
	}

	uint32 cumFreq = (total * (1 + ReadCode() - m_uACLow) - 1) / range;
	if (cumFreq >= total) {
		m_bError = true;
		return 1;
	}

	UpdateState(range, cumFreq, 1, total);
	return cumFreq + 1;
}

uint32 CIFXBitStreamX::ReadSymbolContextDynamic(uint32 context) {
	IFXHistogramDynamic *histogram = GetContext(context);
	uint32 total = histogram->GetTotalSymbolFreq();
	uint32 range = m_uACHigh + 1 - m_uACLow;
	if (err() || range == 0 || range > 0x10000) {
		m_bError = true;
		return 1;
	}

	// The +1 and -1 counteract finite word length problems resulting from
	// the division by range
	uint32 cumFreq = (total * (1 + ReadCode() - m_uACLow) - 1) / range;
	if (cumFreq >= total) {
		m_bError = true;
		return 1;
	}

	uint32 symbol = histogram->GetSymbolFromFreq(cumFreq);
	UpdateState(range, histogram->GetCumSymbolFreq(symbol), histogram->GetSymbolFreq(symbol), total);
	histogram->AddSymbol(symbol);
	return symbol;
}

void CIFXBitStreamX::UpdateState(uint32 range, uint32 cumFreq, uint32 freq, uint32 totalFreq) {
	uint32 high = m_uACLow - 1 + range * (cumFreq + freq) / totalFreq;
	uint32 low = m_uACLow + range * cumFreq / totalFreq;

	// Low and high are updated together, low is in the upper half
	uint32 state = low << 16 | (high & 0xFFFF);

	// Drop the leading bits they have in common
	uint32 bitCount = 0;
	uint32 topBits = kHalfMask & state;
	while (topBits == 0 || topBits == kHalfMask) {
		state = ((kNotHalfMask & state) << 1) | 1;
		topBits = kHalfMask & state;
		bitCount++;
	}

	if (bitCount > 0) {
		bitCount += m_uACUnderflow;
		m_uACUnderflow = 0;
	}

	// Drop the second bits as long as they are an underflow
	while ((kQuarterMask & state) == 0x40000000) {
		state = ((kNotThreeQuarterMask & state) << 1) | 1;
		m_uACUnderflow++;
	}

	state |= topBits;
	m_uACLow = state >> 16;
	m_uACHigh = state & 0x0000FFFF;
	m_uDataBit += bitCount;
}

} // End of namespace Director
