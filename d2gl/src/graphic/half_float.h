/*
	D2GL: Diablo 2 LoD Glide/DDraw to OpenGL Wrapper.
	Copyright (C) 2023  Bayaraa

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#pragma once

#include <bit>

namespace d2gl {

// The same half as glm::detail::toFloat16 for every float, without its call and branches for the
// values a screen position takes. A half holds no fractions from 1024 up, so x.5 is a tie there: it
// has to round away from zero, and the CPU's own conversion (F16C) can only round it to even.
constexpr int16_t toHalf(float value)
{
	const uint32_t bits = std::bit_cast<uint32_t>(value);
	const uint32_t sign = (bits >> 16) & 0x8000;
	const uint32_t magnitude = bits & 0x7FFFFFFF;

	// 2^-14 up to 65536, the range of a normalized half: rebias the exponent from 127 to 15, add
	// half of the last place kept and drop the 13 bits a half has no room for.
	if (magnitude - 0x38800000 < 0x47800000 - 0x38800000)
		return (int16_t)(sign | ((magnitude - 0x38000000 + 0x1000) >> 13));

	// Under 2^-25, zero above all.
	if (magnitude < 0x33000000)
		return (int16_t)sign;

	return glm::detail::toFloat16(value);
}

static_assert(toHalf(0.0f) == 0x0000);
static_assert(toHalf(-1.0f) == (int16_t)0xBC00);
static_assert(toHalf(1024.5f) == 0x6401);
static_assert(toHalf(-1024.5f) == (int16_t)0xE401);
static_assert(toHalf(1343.0f) == 0x653F);

}
