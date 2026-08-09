#include <stdbool.h>
#include <stdint.h>
#include "cats/util.h"
#include "cats/sound.h"
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio/miniaudio.h"

struct sound {
	ma_sound sound;
	bool paused;
	float volume;
};

static ma_result _error;
static ma_engine _audio_engine;

CATS_API bool
sound_engine_init() {
	_error = ma_engine_init(NULL, &_audio_engine);
	if (_error != MA_SUCCESS) {
		LOG_ERROR("Failed to initialize audio engine. Error code: %d", _error);
		return false;
	}
	sound_engine_volume_set(1.0f);
	return true;
}

CATS_API void
sound_engine_shutdown() {
	ma_engine_uninit(&_audio_engine);
}

CATS_API void
sound_engine_volume_set(float volume) {
	_error = ma_engine_set_volume(&_audio_engine, volume);
	if (_error != MA_SUCCESS)
		LOG_ERROR("Failed to set sound engine volume. Error code: %d", _error);
}

CATS_API float
sound_engine_volume_get() {
	return ma_engine_get_volume(&_audio_engine);
}

// Sounds
CATS_API sound_t *
sound_load(const char *path) {
	sound_t *sound = malloc(sizeof(sound_t));
	if (!sound) {
		LOG_ERROR("Failed to allocate memory for sound. Size: %lu", sizeof(sound_t));
		return NULL;
	}

	_error = ma_sound_init_from_file(&_audio_engine, path, 0, NULL, NULL, &sound->sound);
	if (_error != MA_SUCCESS) {
		LOG_ERROR("Failed to load sound from file. Path: %s, Error code: %d", path, _error);
		free(sound);
		return NULL;
	}

	sound->paused = false;
	sound->volume = 1.0f;
	ma_sound_set_volume(&sound->sound, sound->volume);
	return sound;
}

CATS_API void
sound_delete(sound_t *sound) {
	if (sound) {
		ma_sound_uninit(&sound->sound);
		free(sound);
	}
}

// Playback
CATS_API void
sound_play(sound_t *sound, bool loop) {
	if (sound) {
		ma_sound_set_looping(&sound->sound, loop);
		ma_sound_seek_to_pcm_frame(&sound->sound, 0);
		ma_sound_start(&sound->sound);
		sound->paused = false;
	}
}

CATS_API void
sound_pause(sound_t *sound) {
	if (sound) {
		ma_sound_stop(&sound->sound);
		sound->paused = true;
	}
}

CATS_API void
sound_resume(sound_t *sound) {
	if (sound || !sound->paused) {
		ma_sound_start(&sound->sound);
		sound->paused = false;
	}
}

CATS_API void
sound_stop(sound_t *sound) {
	if (sound) {
		ma_sound_stop(&sound->sound);
		ma_sound_seek_to_pcm_frame(&sound->sound, 0);
		sound->paused = false;
	}
}

// Volume
CATS_API void
sound_set_volume(sound_t *sound, float volume) {
	if (sound) {
		sound->volume = volume;
		ma_sound_set_volume(&sound->sound, volume);
	}
}

CATS_API float
sound_get_volume(const sound_t *sound) {
	if (!sound)
		return 0.0f;
	return sound->volume;
}

// Seeking
CATS_API void
sound_seek(sound_t *sound, float seconds) {
	if (!sound)
		return;
	uint64_t frame = (uint64_t)(seconds * ma_engine_get_sample_rate(&_audio_engine));
	ma_sound_seek_to_pcm_frame(&sound->sound, frame);
}

CATS_API float
sound_tell(const sound_t *sound) {
	float cursor = 0.0f;
	if (sound) {
		 _error = ma_sound_get_cursor_in_seconds(&sound->sound, &cursor);
		if (_error != MA_SUCCESS) {
			LOG_ERROR("Failed top get sound cursor. Error code: %d", _error);
			cursor = -1.0f;
		}
	}
	return cursor;
}

CATS_API float
sound_duration(const sound_t *sound) {
	float length = 0.0f;
	if (sound) {
		_error = ma_sound_get_length_in_seconds(&sound->sound, &length);
		if (_error != MA_SUCCESS) {
			LOG_ERROR("Failed top get sound length. Error code: %d", _error);
			length = -1.0f;
		}
	}
	return length;
}

// State
CATS_API bool
sound_is_playing(const sound_t *sound) {
	if (!sound) {
		LOG_WARN("Sound is NULL.");
		return false;
	}
	return ma_sound_is_playing(&sound->sound);
}

CATS_API bool
sound_is_paused(const sound_t *sound) {
	if (!sound) {
		LOG_WARN("Sound is NULL.");
		return false;
	}
	return sound->paused;
}