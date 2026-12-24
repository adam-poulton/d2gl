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
#include "texture_manager.h"
#include "helpers.h"

namespace d2gl {

TextureManager::TextureManager(uint32_t memory_size, const SubTextureCounts& size_counts)
	: m_memory(new uint8_t[memory_size]), m_addresses(memory_size / GLIDE_TEX_ALIGN)
{
	uint16_t tex_start = 0;

	for (auto& size_count : size_counts) {
		auto size = size_count.first;
		auto count = size_count.second;
		uint16_t div = 512 / size;

		uint8_t shift = 0;
		switch (size) {
			case 8: shift = 5; break;
			case 16: shift = 4; break;
			case 32: shift = 3; break;
			case 64: shift = 2; break;
			case 128: shift = 1; break;
		}

		auto& data = m_data[size];
		data.sub_textures.reserve(count * div * div);

		for (uint16_t i = 0; i < count; i++) {
			for (uint16_t y = 0; y < div; y++) {
				for (uint16_t x = 0; x < div; x++)
					data.sub_textures.push_back({ shift, (uint16_t)(tex_start + i), { x * size, y * size } });
			}
		}

		data.available.reserve(data.sub_textures.size());
		for (const auto& sub_texture : data.sub_textures)
			data.available.push_back(&sub_texture);

		tex_start += count;
	}
}

void TextureManager::download(uint32_t address, const void* data, uint32_t data_size, uint32_t frame_count)
{
	memcpy(m_memory.get() + address, data, data_size);
	const uint32_t hash = helpers::hash(data, data_size);

	auto& texture = m_addresses[address / GLIDE_TEX_ALIGN];
	if (texture.downloaded && texture.hash == hash)
		return;

	release(address, frame_count);
	texture.hash = hash;
	texture.downloaded = true;
}

const SubTextureInfo* TextureManager::placeTexture(uint32_t address, uint16_t size, uint16_t width, uint16_t height, uint32_t frame_count)
{
	auto& texture = m_addresses[address / GLIDE_TEX_ALIGN];
	if (!texture.downloaded)
		return nullptr;

	release(address, frame_count);
	reclaimRetired(frame_count);

	// The game can bring back a texture it replaced earlier in the frame.
	const auto retired = std::find_if(m_retired.begin(), m_retired.end(), [&](const RetiredSubTexture& r) {
		return r.address == address && r.hash == texture.hash && r.size == size;
	});

	if (retired != m_retired.end()) {
		texture.sub_texture = retired->sub_texture;
		m_retired.erase(retired);
	} else {
		auto& available = m_data[size].available;
		if (available.empty())
			return nullptr;

		texture.sub_texture = available.back();
		available.pop_back();

		App.context->getCommandBuffer()->textureUpdate(m_memory.get() + address, texture.sub_texture->tex_num, { width, height }, texture.sub_texture->offset);
	}

	texture.size = size;
	texture.last_used_frame = frame_count;
	return texture.sub_texture;
}

// Parts an address from its sub texture, which is free at once unless this frame has used it.
void TextureManager::release(uint32_t address, uint32_t frame_count)
{
	auto& texture = m_addresses[address / GLIDE_TEX_ALIGN];
	if (!texture.sub_texture)
		return;

	reclaimRetired(frame_count);

	if (texture.last_used_frame == frame_count)
		m_retired.push_back({ address, texture.hash, texture.size, texture.sub_texture });
	else
		m_data[texture.size].available.push_back(texture.sub_texture);

	texture.sub_texture = nullptr;
}

// Frees what earlier frames retired.
void TextureManager::reclaimRetired(uint32_t frame_count)
{
	if (m_retired_frame == frame_count)
		return;

	for (const auto& retired : m_retired)
		m_data[retired.size].available.push_back(retired.sub_texture);

	m_retired.clear();
	m_retired_frame = frame_count;
}

void TextureManager::clearCache()
{
	for (auto& texture : m_addresses)
		texture.sub_texture = nullptr;

	m_retired.clear();

	for (auto& [size, data] : m_data) {
		data.available.clear();
		for (const auto& sub_texture : data.sub_textures)
			data.available.push_back(&sub_texture);
	}
}

}
