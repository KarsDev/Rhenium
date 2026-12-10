/*
 * Units used everywhere:
 *   volume  percent, 0..400        (100 = normal, 0 = silent)
 *   pan     -100..100              (-100 = left, 0 = center, 100 = right)
 *   pitch   percent, 10..400       (100 = normal, 200 = octave up and twice as fast)
 *   voice   id returned by playSound / playSoundEx (0 = nothing playing)
 *
 * Waveforms for createToneSound:
 *   0 sine, 1 square, 2 saw, 3 triangle, 4 noise
 *
 * DEVICE
 *   initAudio()          Opens the sound device. Optional: playSound calls it.
 *                        Returns false if no audio device is available.
 *
 *   shutdownAudio()      Stops everything and closes the device.
 *                        Loaded sounds stay valid.
 *
 * SOUNDS (the audio data)
 *   loadSound(path)      Loads a .wav file. Returns null on failure.
 *
 *   createToneSound(frequency, durationMs, waveform)
 *                        Generates a beep. frequency in Hz (1..20000),
 *                        durationMs 1..600000. Returns null on bad arguments.
 *
 *   freeSound(sound)     Stops every voice playing it, then frees it.
 *
 *   getSoundDurationMs(sound)
 *                        Length of the sound in milliseconds.
 *
 * VOICES (one playing copy of a sound; up to 32 at once)
 *   playSound(sound)     Plays once at normal volume, centered.
 *                        Returns the voice id, or 0 if all voices are busy.
 *
 *   playSoundEx(sound, volume, pan, loop)
 *                        Same, with volume, pan and looping.
 *
 *   stopVoice(voice)     Stops one voice.
 *
 *   stopAllVoices()      Stops every voice.
 *
 *   setVoicePaused(voice, paused) 
 *                        Pauses or resumes a voice.
 *
 *   isVoicePlaying(voice)
 *                        True while the voice is playing or paused.
 *                        False once it finished or was stopped.
 *
 *   setVoiceVolume(voice, volume)
 *
 *   setVoicePan(voice, pan)
 *
 *   setVoicePitch(voice, pitch)
 *
 *   setVoiceLooping(voice, loop)
 *                        Change a voice while it plays.
 *
 *   getVoicePositionMs(voice)
 *                        Playback position inside the sound, in milliseconds.
 *
 * MASTER
 *   setMasterVolume(volume)   Volume applied to everything.
 *
 *   getMasterVolume()         Current master volume.
 *
 * Example:
 *   beep = createToneSound(880, 120, 1)   // short square-wave beep
 *   playSound(beep)
 *   ...
 *   freeSound(beep)
*/
_NativeCPP("audio") \
    bool initAudio() and \
    none shutdownAudio() and \
    \
    anyptr loadSound(path: str) and \
    anyptr createToneSound(frequency: int, durationMs: int, waveform: int) and \
    none freeSound(sound: anyptr) and \
    int getSoundDurationMs(sound: anyptr) and \
    \
    int playSound(sound: anyptr) and \
    int playSoundEx(              \
        sound: anyptr,            \
        volume: int, pan: int,    \
        loop: bool                \
    ) and \
    \
    none stopVoice(voice: int) and \
    none stopAllVoices() and \
    none setVoicePaused(voice: int, paused: bool) and \
    bool isVoicePlaying(voice: int) and \
    none setVoiceVolume(voice: int, volume: int) and \
    none setVoicePan(voice: int, pan: int) and \
    none setVoicePitch(voice: int, pitch: int) and \
    none setVoiceLooping(voice: int, loop: bool) and \
    int getVoicePositionMs(voice: int) and \
    \
    none setMasterVolume(volume: int) and \
    int getMasterVolume()
