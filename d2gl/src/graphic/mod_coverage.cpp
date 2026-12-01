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

#include "pch.h"
#include "mod_coverage.h"

namespace d2gl {

namespace {

// Calls visit(word, mask) for each word a pixel rectangle has bits in, with those bits as the
// mask, until one returns true. Returns whether one did.
template <typename Word, typename Visit>
bool visitWords(Word* bits, size_t stride, const glm::ivec4& px, Visit visit)
{
	if (px.x >= px.z || px.y >= px.w)
		return false;

	const int first = px.x >> 6;
	const int last = (px.z - 1) >> 6;
	const uint64_t first_mask = ~0ull << (px.x & 63);
	const uint64_t last_mask = ~0ull >> (63 - ((px.z - 1) & 63));

	for (int y = px.y; y < px.w; y++) {
		Word* row = bits + (size_t)y * stride;
		for (int word = first; word <= last; word++) {
			uint64_t mask = ~0ull;
			if (word == first)
				mask &= first_mask;
			if (word == last)
				mask &= last_mask;
			if (visit(row[word], mask))
				return true;
		}
	}

	return false;
}

}

void ModCoverage::reset(glm::ivec2 size)
{
	m_size = glm::max(size, glm::ivec2(0));
	m_stride = ((size_t)m_size.x + 63) / 64;
	m_bits.assign(m_stride * (size_t)m_size.y, 0);
}

void ModCoverage::mark(glm::vec2 pos, glm::vec2 size)
{
	visitWords(m_bits.data(), m_stride, touched(pos, size), [](uint64_t& word, uint64_t mask) {
		word |= mask;
		return false;
	});
}

void ModCoverage::clear(glm::vec2 pos, glm::vec2 size)
{
	visitWords(m_bits.data(), m_stride, enclosed(pos, size), [](uint64_t& word, uint64_t mask) {
		word &= ~mask;
		return false;
	});
}

bool ModCoverage::overlaps(glm::vec2 pos, glm::vec2 size) const
{
	return visitWords(m_bits.data(), m_stride, touched(pos, size), [](const uint64_t& word, uint64_t mask) {
		return (word & mask) != 0;
	});
}

glm::ivec4 ModCoverage::touched(glm::vec2 pos, glm::vec2 size) const
{
	const glm::vec2 limit = m_size;
	const glm::vec2 start = glm::clamp(glm::floor(pos), glm::vec2(0.0f), limit);
	const glm::vec2 end = glm::clamp(glm::ceil(pos + size), glm::vec2(0.0f), limit);

	return { (int)start.x, (int)start.y, (int)end.x, (int)end.y };
}

glm::ivec4 ModCoverage::enclosed(glm::vec2 pos, glm::vec2 size) const
{
	const glm::vec2 limit = m_size;
	const glm::vec2 start = glm::clamp(glm::ceil(pos), glm::vec2(0.0f), limit);
	const glm::vec2 end = glm::clamp(glm::floor(pos + size), glm::vec2(0.0f), limit);

	return { (int)start.x, (int)start.y, (int)end.x, (int)end.y };
}

}
