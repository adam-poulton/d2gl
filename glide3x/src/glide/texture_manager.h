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

#include "graphic/texture.h"

namespace d2gl {

// What every address of a texture is a multiple of. The game is told so by grGet.
#define GLIDE_TEX_ALIGN 256

struct SubTextureInfo {
	uint8_t shift;
	uint16_t tex_num;
	glm::vec<2, uint16_t> offset;
};

struct TextureManagerData {
	std::vector<SubTextureInfo> sub_textures;
	std::vector<const SubTextureInfo*> available;
};

typedef std::vector<std::pair<uint16_t, uint16_t>> SubTextureCounts;

// An address in the game's texture memory, and the sub texture that holds a copy of what is there.
struct TextureAddress {
	uint32_t hash = 0;
	const SubTextureInfo* sub_texture = nullptr;
	uint32_t last_used_frame = 0;
	uint16_t size = 0;
	bool downloaded = false;
};

struct RetiredSubTexture {
	uint32_t address;
	uint32_t hash;
	uint16_t size;
	const SubTextureInfo* sub_texture;
};

class TextureManager {
	std::unique_ptr<uint8_t[]> m_memory;
	std::vector<TextureAddress> m_addresses;
	std::map<uint16_t, TextureManagerData> m_data;

	// A frame's textures are all uploaded before any of it is drawn, so a sub texture the frame has
	// used already keeps its content until the next one, even when the game replaces the texture.
	std::vector<RetiredSubTexture> m_retired;
	uint32_t m_retired_frame = 0;

public:
	TextureManager(uint32_t memory_size, const SubTextureCounts& size_counts);
	~TextureManager() = default;

	inline size_t getUsage(uint16_t size) { return m_data[size].sub_textures.size() - m_data[size].available.size(); }

	void download(uint32_t address, const void* data, uint32_t data_size, uint32_t frame_count);

	// Called for nearly every image the game draws, almost always for a texture that is in place.
	inline const SubTextureInfo* getSubTextureInfo(uint32_t address, uint16_t size, uint16_t width, uint16_t height, uint32_t frame_count)
	{
		auto& texture = m_addresses[address / GLIDE_TEX_ALIGN];
		if (!texture.sub_texture || texture.size != size)
			return placeTexture(address, size, width, height, frame_count);

		texture.last_used_frame = frame_count;
		return texture.sub_texture;
	}

	void clearCache();

private:
	const SubTextureInfo* placeTexture(uint32_t address, uint16_t size, uint16_t width, uint16_t height, uint32_t frame_count);
	void release(uint32_t address, uint32_t frame_count);
	void reclaimRetired(uint32_t frame_count);
};

}
