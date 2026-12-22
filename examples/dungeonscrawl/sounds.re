using collections.list
using random.random
using clock.time
using audio

using creatures in self
using game in self

global HEARING: int = 16       

struct SoundBank:
    clips: List<anyptr>        
    rng: Random                
    muted: mut bool

impl SoundBank:
    init():
        this.clips = init List<anyptr>()
        this.rng = init Random(Time::millis())
        this.muted = false

        names = ["swing", "hit", "kill", "hurt", "dash", "arrow", "fire", "roar", "gold", "pickup", "drink", "upgrade", "levelup", "stairs", "die", "win"]
        for i in range(16):
            clip = loadSound("sfx/" + names[i] + ".wav")
            if clip is null:
                println("missing sound: sfx/" + names[i] + ".wav")
            this.clips.add(clip)

    func play(id: int, dx: int, dy: int):
        clip = this.clips.get(id)
        if clip is null:
            return

        far: mut = Math::abs(dx) + Math::abs(dy)
        if far > HEARING:
            far = HEARING
        volume = 100 - far * 70 / HEARING

        pan: mut = dx * 8
        if pan > 80:
            pan = 80
        if pan < -80:
            pan = -80

        voice = playSoundEx(clip, volume, pan, false)

        if voice != 0 and id <= Sfx.DASH:
            setVoicePitch(voice, this.rng.nextInt(92, 108))

    func playQueued(game: Game):
        played = init List<bool>(16)
        for _ in range(16):
            played.add(false)

        for i in range(len(game.sounds)):
            e = game.sounds.get(i)
            if played.get(e.id):
                continue
            played.set(e.id, true)
            this.play(e.id, e.x - game.hero.x, e.y - game.hero.y)

        game.sounds.clear()

    func toggleMute():
        this.muted = not this.muted
        setMasterVolume(0 if this.muted else 100)

    func free():
        for i in range(len(this.clips)):
            clip = this.clips.get(i)
            if clip is not null:
                freeSound(clip)
