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

/*
 * LZO1X decoder for the format by Markus F.X.J. Oberhumer (https://www.oberhumer.com/opensource/lzo/).
 * Derived from the Blade Runner engine's decoder, with bounds checking on every input and output access.
 */

#include "common/compression/lzo.h"

namespace Common {

static inline bool decodeCount(const byte **pp, const byte *ipEnd, uint32 *count) {
	const byte *ip = *pp;
	uint32 v = 0;

	for (;; ++ip) {
		if (ip >= ipEnd)
			return false;
		if (*ip)
			break;
		v += 255;
		// Anything this large cannot fit in an output buffer anyway; also avoids overflow below.
		if (v > 0x7FFFFFFFu)
			return false;
	}

	v += *ip++;
	*pp = ip;
	*count = v;
	return true;
}

static inline bool copyLiteral(byte **dst, const byte **src, const byte *ipEnd, const byte *opEnd, uint32 count) {
	if ((uint32)(ipEnd - *src) < count || (uint32)(opEnd - *dst) < count)
		return false;

	byte *d = *dst;
	const byte *s = *src;

	*dst += count;
	*src += count;

	for (; count; --count)
		*d++ = *s++;

	return true;
}

// Copies count bytes starting dist bytes behind the write position. The ranges may overlap.
static inline bool copyMatch(byte **dst, const byte *out, const byte *opEnd, uint32 dist, uint32 count) {
	if (dist > (uint32)(*dst - out) || (uint32)(opEnd - *dst) < count)
		return false;

	byte *d = *dst;
	const byte *s = d - dist;

	*dst += count;

	for (; count; --count)
		*d++ = *s++;

	return true;
}

bool decompressLZO1X(const byte *in, uint32 inLen, byte *out, uint32 outCap, uint32 *outLen) {
	uint32 t;
	uint32 n;
	uint32 dist;
	byte *op;
	const byte *ip;
	const byte *const ipEnd = in + inLen;
	const byte *const opEnd = out + outCap;

	*outLen = 0;

	op = out;
	ip = in;

	if (ip >= ipEnd)
		goto error;

	if (*ip > 17) {
		t = *ip++ - 17;
		if (t < 4)
			goto match_next;
		if (!copyLiteral(&op, &ip, ipEnd, opEnd, t))
			goto error;
		goto first_literal_run;
	}

	for (;;) {
		if (ip >= ipEnd)
			goto error;
		t = *ip++;
		if (t >= 16)
			goto match;

		if (t == 0) {
			if (!decodeCount(&ip, ipEnd, &n))
				goto error;
			t = 15 + n;
		}
		if (!copyLiteral(&op, &ip, ipEnd, opEnd, t + 3))
			goto error;

	first_literal_run:
		if (ipEnd - ip < 2)
			goto error;
		t = *ip++;
		if (t >= 16)
			goto match;
		dist = 0x0801 + (t >> 2) + ((uint32)*ip++ << 2);
		if (!copyMatch(&op, out, opEnd, dist, 3))
			goto error;
		goto match_done;

		for (;;) {
		match:
			if (t >= 64) {
				if (ip >= ipEnd)
					goto error;
				dist = 1 + ((t >> 2) & 7) + ((uint32)*ip++ << 3);
				t = (t >> 5) - 1;
				goto copy_match_run;
			} else if (t >= 32) {
				t &= 31;
				if (t == 0) {
					if (!decodeCount(&ip, ipEnd, &n))
						goto error;
					t = 31 + n;
				}
				if (ipEnd - ip < 2)
					goto error;
				dist = 1 + (ip[0] >> 2) + ((uint32)ip[1] << 6);
				ip += 2;
			} else if (t >= 16) {
				dist = (uint32)(t & 8) << 11;
				t &= 7;
				if (t == 0) {
					if (!decodeCount(&ip, ipEnd, &n))
						goto error;
					t = 7 + n;
				}
				if (ipEnd - ip < 2)
					goto error;
				dist += (ip[0] >> 2) + ((uint32)ip[1] << 6);
				ip += 2;
				if (dist == 0)
					goto eof_found;
				dist += 0x4000;
			} else {
				if (ip >= ipEnd)
					goto error;
				dist = 1 + (t >> 2) + ((uint32)*ip++ << 2);
				if (!copyMatch(&op, out, opEnd, dist, 2))
					goto error;
				goto match_done;
			}

		copy_match_run:
			if (!copyMatch(&op, out, opEnd, dist, t + 2))
				goto error;

		match_done:
			t = ip[-2] & 3;
			if (t == 0)
				break;

		match_next:
			if (!copyLiteral(&op, &ip, ipEnd, opEnd, t))
				goto error;
			if (ip >= ipEnd)
				goto error;
			t = *ip++;
		}
	}

eof_found:
	*outLen = op - out;
	return true;

error:
	*outLen = op - out;
	return false;
}

} // End of namespace Common
