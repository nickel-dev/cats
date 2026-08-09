#ifndef INCLUDE_SOUND_H
#define INCLUDE_SOUND_H

#include <stdbool.h>
#include "util.h"

typedef struct sound sound_t; // Internal sound struct

CATS_API bool sound_engine_init(); // Initializes the sound engine.
CATS_API void sound_engine_shutdown(); // Shuts down the sound engine.
CATS_API void sound_engine_volume_set(float volume); // Sets the sound engines volume.
CATS_API float sound_engine_volume_get(); // Returns the sound engines volume.

CATS_API sound_t *sound_load(const char *path); // Loads a sound from disk.
CATS_API void sound_delete(sound_t *sound); // Deletes a sound.

CATS_API void sound_play(sound_t *sound, bool loop); // Plays a sound from the beginning.
CATS_API void sound_pause(sound_t *sound); // Pauses a sound.
CATS_API void sound_resume(sound_t *sound); // Resumes a paused sound.
CATS_API void sound_stop(sound_t *sound); // Stops a sound and rewinds it to the beginning. Stopping a sound doesn't set it to paused.

CATS_API void sound_set_volume(sound_t *sound, float volume); // Sets a sounds volume.
CATS_API float sound_get_volume(const sound_t *sound); // Returns a sounds volume.

CATS_API void sound_seek(sound_t *sound, float seconds); // Sets the sound cursor to a specific time.
CATS_API float sound_tell(const sound_t *sound); // Returns the sounds current cursor time.
CATS_API float sound_duration(const sound_t *sound); // Returns the duration of a sound. Errors if the return vaue is below 0.

CATS_API bool sound_is_playing(const sound_t *sound); // Returns the playing status of a sound.
CATS_API bool sound_is_paused(const sound_t *sound); // Returns the paused status of a sound.

#endif // INCLUDE_SOUND_H