/**************************************************************************/
/*  movie_writer_audio.h                                                  */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

#include <cstdint>
#include <cstring>

namespace MovieWriterAudio {

// One image spans one completed game mix, even when the mixer alternates
// block lengths for fractional rates. Convert only for the recording; never
// ask the mixer for a second block. Frame counts exclude the channel factor.
inline void convert_block(const int32_t *p_src, uint32_t p_src_frames, uint32_t p_src_channels,
		int32_t *r_dst, uint32_t p_dst_frames, uint32_t p_dst_channels) {
	if (!p_dst_frames) {
		return;
	}
	const size_t bytes = size_t(p_dst_frames) * p_dst_channels * sizeof(int32_t);
	if (!p_src_frames) {
		memset(r_dst, 0, bytes);
		return;
	}
	if (p_src_frames == p_dst_frames && p_src_channels == p_dst_channels) {
		memcpy(r_dst, p_src, bytes);
		return;
	}

	// Linear interpolation, holding the endpoint rather than looking into
	// the next game frame. Dummy is stereo: leave extra output channels silent.
	for (uint32_t i = 0; i < p_dst_frames; i++) {
		const uint64_t position = uint64_t(i) * p_src_frames;
		const uint32_t left = uint32_t(position / p_dst_frames);
		const uint32_t right = left + 1 < p_src_frames ? left + 1 : left;
		const int64_t fraction = position % p_dst_frames;
		for (uint32_t c = 0; c < p_dst_channels; c++) {
			if (c >= p_src_channels) {
				*r_dst++ = 0;
				continue;
			}
			const int64_t a = p_src[left * p_src_channels + c];
			const int64_t b = p_src[right * p_src_channels + c];
			*r_dst++ = int32_t((a * (p_dst_frames - fraction) + b * fraction) / p_dst_frames);
		}
	}
}

} // namespace MovieWriterAudio
