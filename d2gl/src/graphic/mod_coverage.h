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

namespace d2gl {

// The game pixels that hold module content nothing opaque has been drawn over yet this frame, a
// bit to a pixel. A panel is only worth registering as an occluder where it lands on one of them.
class ModCoverage {
	glm::ivec2 m_size = { 0, 0 };
	size_t m_stride = 0; // 64-bit words to a row
	std::vector<uint64_t> m_bits;

public:
	// Empties it, sized to the game's canvas.
	void reset(glm::ivec2 size);

	// Sets every pixel a rectangle touches.
	void mark(glm::vec2 pos, glm::vec2 size);

	// Clears every pixel wholly inside a rectangle.
	void clear(glm::vec2 pos, glm::vec2 size);

	// Whether a rectangle touches a pixel that is set.
	bool overlaps(glm::vec2 pos, glm::vec2 size) const;

private:
	// Left, top, right and bottom in pixels, the last two exclusive, kept to the canvas.
	glm::ivec4 touched(glm::vec2 pos, glm::vec2 size) const;
	glm::ivec4 enclosed(glm::vec2 pos, glm::vec2 size) const;
};

}
