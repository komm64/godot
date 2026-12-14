/**************************************************************************/
/*  test_movie_writer_audio.cpp                                           */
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

#include "tests/test_macros.h"

TEST_FORCE_LINK(test_movie_writer_audio)

#include "servers/movie_writer/movie_writer_audio.h"

namespace TestMovieWriterAudio {

TEST_CASE("[MovieWriter] Keep matching PCM exact and honor the encoder's rate") {
	int32_t game[735 * 2];
	for (int i = 0; i < 735; i++) {
		game[2 * i] = i * 800;
		game[2 * i + 1] = -i * 800;
	}
	int32_t output[800 * 2] = {};
	MovieWriterAudio::convert_block(game, 735, 2, output, 735, 2);
	CHECK(memcmp(game, output, sizeof(game)) == 0);

	// Default rates at 60 FPS: 44100 -> 48000.
	MovieWriterAudio::convert_block(game, 735, 2, output, 800, 2);
	CHECK(output[2] == 735);
	CHECK(output[3] == -735);
	CHECK(output[798 * 2] == 798 * 735);
	CHECK(output[799 * 2] == game[734 * 2]);
	CHECK(output[799 * 2 + 1] == game[734 * 2 + 1]);
}

TEST_CASE("[MovieWriter] Whole interleaved frames, extra channels and empty game blocks") {
	const int32_t game[] = { 100, -100, 200, -200, 300, -300 };
	int32_t output[2 * 6] = {};
	MovieWriterAudio::convert_block(game, 3, 2, output, 2, 6);
	CHECK(output[0] == 100);
	CHECK(output[1] == -100);
	CHECK(output[6] == 250);
	CHECK(output[7] == -250);
	for (int i = 2; i < 6; i++) {
		CHECK(output[i] == 0);
		CHECK(output[6 + i] == 0);
	}

	MovieWriterAudio::convert_block(nullptr, 0, 2, output, 2, 6);
	for (int32_t sample : output) {
		CHECK(sample == 0);
	}
}

TEST_CASE("[MovieWriter] Alternating mix lengths keep sample pairs together") {
	int32_t input[368 * 2];
	for (int i = 0; i < 368; i++) {
		input[2 * i] = INT32_MIN;
		input[2 * i + 1] = INT32_MAX;
	}
	int32_t output[400 * 2] = {};
	for (int frame = 0; frame < 120; frame++) {
		const uint32_t frames = ((frame + 1) * 44100 / 120) - (frame * 44100 / 120);
		MovieWriterAudio::convert_block(input, frames, 2, output, 400, 2);
		bool exact = true;
		for (int i = 0; i < 400; i++) {
			exact = exact && output[2 * i] == INT32_MIN && output[2 * i + 1] == INT32_MAX;
		}
		CHECK(exact);
	}
}

} // namespace TestMovieWriterAudio
