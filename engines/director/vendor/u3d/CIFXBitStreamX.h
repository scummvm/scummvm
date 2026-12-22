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

#ifndef DIRECTOR_VENDOR_U3D_CIFXBITSTREAMX_H
#define DIRECTOR_VENDOR_U3D_CIFXBITSTREAMX_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"

namespace Director {

class IFXHistogramDynamic;

// Reads basic types, both raw and arithmetically coded, from a data block.
// The data must outlive the stream. Reading past its end returns zeros.
class CIFXBitStreamX {
public:
	CIFXBitStreamX(const byte *data, uint32 size);
	~CIFXBitStreamX();

	uint8 ReadU8X();
	uint16 ReadU16X();
	uint32 ReadU32X();
	float ReadF32X();
	Common::String ReadIFXStringX();

	// Context 1 to uACStaticFull is adaptive, uACStaticFull + n is a uniform
	// distribution of n values, anything else is raw
	uint32 ReadCompressedU32X(uint32 context);
	uint8 ReadCompressedU8X(uint32 context);

	// Limit of the symbol counts, for the contexts not used yet
	void SetElephantX(uint32 elephant) { m_uElephant = elephant; }

	// True if the data was damaged or too short
	bool err() const { return m_bError || m_uDataBit > m_uDataSize * 8; }

private:
	uint32 GetWord(uint32 bit) const;
	uint32 ReadCode() const;
	IFXHistogramDynamic *GetContext(uint32 context);
	bool IsCompressed(uint32 context) const;

	uint32 ReadSymbol(uint32 context);
	uint32 ReadSymbolContext8();
	uint32 ReadSymbolContextStatic(uint32 context);
	uint32 ReadSymbolContextDynamic(uint32 context);
	void UpdateState(uint32 range, uint32 cumFreq, uint32 freq, uint32 totalFreq);

	const byte *m_puData;
	uint32 m_uDataSize;
	uint32 m_uDataBit;	// Current position
	bool m_bError;

	uint32 m_uACHigh;
	uint32 m_uACLow;
	uint32 m_uACUnderflow;
	Common::Array<Common::SharedPtr<IFXHistogramDynamic> > m_ppACHistogram;
	uint32 m_uElephant;
};

} // End of namespace Director

#endif
