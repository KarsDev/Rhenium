using graphics.win
using graphics.keys
using graphics.InputDevice
using clock.time
using random.random
using collections.list
using math
using console
using audio

namespace Config:
    // difficulty
    global START_SPEED = 10                    // The starting speed
    global MAX_SPEED = 100                     // Must stay below DASH_PERIOD / 2
    global SPEED_INCREMENT_TICKS = 45          // Ticks for +1 speed at the start. Each point of speed adds one more tick, so it ramps up slower and slower
    global REACTION = 28                       // Frames between rows at the starting level
    global MIN_REACTION = 13                   // Frames between rows at high levels
    global LEVEL_ROWS = 15                     // Rows needed to finish level 1
    global LEVEL_GROWTH = 2                    // Each level after that needs this many more rows
    global DOUBLE_LOW = 5                      // A repeated orange in one lane survives 1 time in this many (prevents double jumps)
    global START_DENSITY = 7                   // Out of 10: chance of an obstacle in an open lane at level 1
    global MAX_DENSITY = 9                     // Out of 10: the most it ever gets
    global MAX_SAFE_DENSITY = 6                // Out of 10: the most obstacles the safe lane ever gets
    global HARD_LEVEL = 5                      // Past this level, extra difficulty keeps piling on

    // coins
    global COIN_VALUE = 10                     // Points for a coin at level 1
    global COIN_PER_LEVEL = 5                  // Extra points per coin for each level after that

    // world
    global ROWS = 7
    global CAMERA = 220
    global DASH_LEN = 80      // length of one lane dash
    global DASH_PERIOD = 260  // dash + gap. Must be greater than twice MAX_SPEED
    global BAND = 130         // length of one light or dark stripe of road and curb
    global POST_PERIOD = 520  // distance between street lamps
    global SCROLL_WRAP = 1040 // a multiple of DASH_PERIOD, BAND and POST_PERIOD
    global ROAD_HALF = 180    // road edge, from the middle
    global POST_X = 260       // street lamps, from the middle
    global PASSED_Z = 140
    global BACK_GRACE = 30    // Forgiveness for clipping the back hitbox (0 to 60)
    global REMOVE_Z = 20

    // player
    global STAND = 40
    global DUCK = 20
    global JUMP = 18
    global LEDGE = 12    // Falling this close below a top still lands on it
    global JUMP_BUFFER = 5   // Frames a jump press is remembered before landing

    // colour themes: twelve that cycle with the levels, plus the crash
    global LEVEL_THEMES = 12
    global CRASH_THEME = 12
    global THEMES = 13
    global SNAPSHOT = 13          // spare slot: the on-screen colours when a fade starts, so fades never jump
    global SLOTS = 15
    global SKY_TOP = 0
    global SKY_GLOW = 1
    global FOG = 2
    global SHOULDER = 3   // and 4 for the second stripe
    global ROAD = 5       // and 6 for the second stripe
    global SKYLINE = 7
    global MOON = 8       // moon or sun
    global WINDOW = 9     // lit windows in the city
    global LAMP = 10      // street lamp light
    global LINE = 11      // lane lines (and the synthwave grid)
    global HILLS = 12     // distant hills behind the city
    global STAR_COUNT = 13
    global FEATURE = 14   // one of the FX_ values below
    global FX_POWER = 15  // live palette only: how strongly the feature shows during a fade (0 to 100)
    global PAL_SIZE = 16
    global BLEND_STEP = 3         // percent per frame when a new level changes the theme
    global CRASH_BLEND_STEP = 6   // the crash colours come in faster

    // rendering cost
    global DEPTH_Z = 3000      // boxes farther than this are drawn flat and without details
    global SLICE_PIXELS = 4    // one depth slice per this many pixels of visible depth
    global MAX_SLICES = 10     // most slices a box ever gets (up close)
    global LANE_SLICE = 4      // height of one lane dash slice in pixels
    global STARS = 60
    global BUILDINGS = 22
    global WINDOWS_PER = 8     // most windows per building
    global HILL_COLS = 96
    global PARTICLES = 70
    global MIN_SIZE = 32       // a smaller (minimised) window is not drawn at all

    // the sky cache: gradient colours, then a few colours that only change with the theme
    global SKY_BANDS = 48
    global C_HALO_OUT = SKY_BANDS
    global C_HALO_IN = SKY_BANDS + 1
    global C_CRATER = SKY_BANDS + 2
    global C_FAR_CITY = SKY_BANDS + 3
    global C_HILLS = SKY_BANDS + 4
    global C_HORIZON = SKY_BANDS + 5
    global C_HAZE = SKY_BANDS + 6
    global SKY_CACHE = SKY_BANDS + 8

    // music
    global MUSIC_FILE = "badpiggiestheme.wav"
    global MUSIC_VOLUME = 70        // percent
    global CRASH_VOLUME = 25        // percent, while the crash screen is up

    // screen
    global FPS = 30
    global TIME_PER_FRAME = 1_000_000_000d / FPS

// what a cell can hold
enum Kind:
    EMPTY    // none
    LOW      // jump over it
    TALL     // change lane
    BAR      // duck under it
    COIN     // get it

// sky and weather features a theme can have.
// Everything from SNOW on is weather drawn over the whole scene
enum Fx:
    NONE
    AURORA
    SYNTH
    SNOW
    RAIN
    EMBERS
    FIREFLIES

// the names shown under the level banner, in the same order as the themes
enum ThemeName:
    MIDNIGHT = "MIDNIGHT HIGHWAY"
    SUNSET = "SUNSET STRIP"
    DAWN = "TEAL DAWN"
    SYNTHWAVE = "SYNTHWAVE"
    AURORA = "AURORA PASS"
    DESERT = "DESERT NOON"
    FOREST = "FIREFLY FOREST"
    GOLDEN = "GOLDEN HOUR"
    BLIZZARD = "BLIZZARD"
    VOLCANO = "VOLCANO RUN"
    STORM = "THUNDERSTORM"
    NEON = "NEON CITY"

// a colour packed into one int as r * 65536 + g * 256 + b
type Color = int

struct View:
    screen: anyptr
    width: int
    height: int
    focal: int
    horizon: int
    center: int
    fogR: int
    fogG: int
    fogB: int

func rgb(r: int, g: int, b: int) -> Color:
    return r * 65536 + g * 256 + b

func red(c: Color) -> int:
    return c / 65536

func green(c: Color) -> int:
    return c / 256 % 256

func blue(c: Color) -> int:
    return c % 256

// t = 0 gives a, t = 100 gives b
func mix(a: int, b: int, t: int) -> int:
    return a + (b - a) * t / 100

func mixColor(a: Color, b: Color, t: int) -> Color:
    return rgb(mix(red(a), red(b), t), mix(green(a), green(b), t), mix(blue(a), blue(b), t))

func setPacked(screen: anyptr, c: Color):
    setScreenColor(screen, red(c), green(c), blue(c), 255)

func zeros(list: List<int>, n: int):
    for i in range(n):
        list.add(0)

func addTheme(              \
        colors: List<int>,  \
        skyTop: Color,      \
        skyGlow: Color,     \
        fog: Color,         \
        shoulderA: Color,   \
        shoulderB: Color,   \
        roadA: Color,       \
        roadB: Color,       \
        skyline: Color,     \
        moon: Color,        \
        windows: Color,     \
        lamp: Color,        \
        line: Color,        \
        hills: Color,       \
        stars: int,         \
        feature: int        \
    ):

    colors.add(skyTop)
    colors.add(skyGlow)
    colors.add(fog)
    colors.add(shoulderA)
    colors.add(shoulderB)
    colors.add(roadA)
    colors.add(roadB)
    colors.add(skyline)
    colors.add(moon)
    colors.add(windows)
    colors.add(lamp)
    colors.add(line)
    colors.add(hills)
    colors.add(stars)
    colors.add(feature)

// the live palette: theme 'from' faded towards theme 'to' by t percent
func buildPalette(colors: List<int>, pal: List<int>, from: int, to: int, t: int):
    for s in range(Config::SLOTS):
        a = colors.get(from * Config::SLOTS + s)
        b = colors.get(to * Config::SLOTS + s)

        if s == Config::FEATURE:
            pal.set(s, a if t < 50 else b)
        else if s == Config::STAR_COUNT:
            pal.set(s, mix(a, b, t))
        else:
            pal.set(s, mixColor(a, b, t))

    // a feature fades out over the first half and the new one fades in over the second
    fa = colors.get(from * Config::SLOTS + Config::FEATURE)
    fb = colors.get(to * Config::SLOTS + Config::FEATURE)

    if fa == fb:
        pal.set(Config::FX_POWER, 100)
    else if t < 50:
        pal.set(Config::FX_POWER, 100 - t * 2)
    else:
        pal.set(Config::FX_POWER, t * 2 - 100)

// cheap repeatable pseudo random numbers, for scenery that must not flicker
func hash(n: int) -> int:
    a = (n * 7919 + 104729) % 65521
    return (a * 4783 + n * 31) % 65521

// a triangle wave from 0 up to 100 and back down, repeating every period (x must not be negative)
func tri(x: int, period: int) -> int:
    p = x % period * 200 / period
    return p if p <= 100 else 200 - p

func isqrt(n: int) -> int:
    if n <= 0:
        return 0

    x: mut = n
    y: mut = (x + 1) / 2

    while y < x:
        x = y
        y = (x + n / x) / 2

    return x

func createView(screen: anyptr, width: int, height: int, shift: int, fog: int) -> View:
    focal = Math::min(width, height * 4 / 3) / 2
    return init View(screen, width, height, focal, height / 5, width / 2 + shift, red(fog), green(fog), blue(fog))

// how much of its own colour something keeps at this depth (the rest is fog)
func fadeAt(z: int) -> int:
    return Math::clamp(100 - (z - 500) / 22, 12, 100)

func bottomOf(kind: int) -> int:
    if kind == Kind.BAR:
        return 30    // between DUCK and STAND, so you have to duck
    if kind == Kind.COIN:
        return 15
    return 0

func topOf(kind: int) -> int:
    if kind == Kind.LOW:
        return 30
    if kind == Kind.TALL:
        return 100
    if kind == Kind.BAR:
        return 85
    return 45

impl View:
    // 3D to 2D
    // divide by depth (z), so far things look smaller
    func projectX(x: int, z: int) -> int:
        return this.center + x * this.focal / z

    func projectY(y: int, z: int) -> int:
        return this.horizon + y * this.focal / z

    func setFogged(r: int, g: int, b: int, fade: int):
        setScreenColor(this.screen, mix(this.fogR, r, fade), mix(this.fogG, g, fade), mix(this.fogB, b, fade), 255)

    func setFoggedPacked(c: Color, fade: int):
        this.setFogged(red(c), green(c), blue(c), fade)

    // a box between heights low and high, with a lit top and shaded sides
    func drawBox(x: int, z: int, depth: int, halfW: int, low: int, high: int, r: int, g: int, b: int):
        fade = fadeAt(z)
        yHigh = Config::CAMERA - high
        yLow = Config::CAMERA - low
        frontTop = this.projectY(yHigh, z)

        // depth is only worth drawing up close, and only as many slices as there are pixels to fill
        if z < Config::DEPTH_Z:
            backZ = z + depth
            backTop = this.projectY(yHigh, backZ)
            slices = Math::clamp((frontTop - backTop) / Config::SLICE_PIXELS, 1, Config::MAX_SLICES)

            // pass 1: the shaded sides.
            // Each slice only draws the thin strip that sticks out past the next nearer slice.
            // The rest of it would be painted over by nearer slices, the top strips or the front face anyway,
            // so the picture is the same as filling whole slices, for a fraction of the pixels
            this.setFogged(r / 2, g / 2, b / 2, fade)
            sz: mut = backZ

            for i in range(slices):
                next = backZ - (i + 1) * depth / slices
                left = this.projectX(x - halfW, sz)
                right = this.projectX(x + halfW, sz)
                nearLeft = this.projectX(x - halfW, next)
                nearRight = this.projectX(x + halfW, next)
                top = this.projectY(yHigh, next)
                h = this.projectY(yLow, sz) - top

                if h > 0:
                    if left < nearLeft:
                        fillScreenRect(this.screen, left, top, nearLeft - left, h)

                    if right > nearRight:
                        fillScreenRect(this.screen, nearRight, top, right - nearRight, h)

                sz = next

            // pass 2: the top catches the light, one strip per slice.
            // Strips never overlap the sides of nearer slices, so the result matches drawing slice by slice
            this.setFogged(r + (255 - r) / 4, g + (255 - g) / 4, b + (255 - b) / 4, fade)
            sz = backZ
            top: mut = backTop

            for i in range(slices):
                next = backZ - (i + 1) * depth / slices
                nextTop = this.projectY(yHigh, next)
                h = this.projectY(yLow, sz) - top
                strip = Math::min(nextTop - top + 1, h)
                left = this.projectX(x - halfW, sz)
                fillScreenRect(this.screen, left, top, this.projectX(x + halfW, sz) - left, strip)
                sz = next
                top = nextTop

        left = this.projectX(x - halfW, z)
        w = this.projectX(x + halfW, z) - left
        h = this.projectY(yLow, z) - frontTop

        this.setFogged(r, g, b, fade)
        fillScreenRect(this.screen, left, frontTop, w, h)

    // A flat rectangle facing the camera for details
    func drawPanel(x: int, z: int, halfW: int, low: int, high: int, r: int, g: int, b: int):
        left = this.projectX(x - halfW, z)
        w = this.projectX(x + halfW, z) - left
        top = this.projectY(Config::CAMERA - high, z)
        h = this.projectY(Config::CAMERA - low, z) - top

        this.setFogged(r, g, b, fadeAt(z))
        fillScreenRect(this.screen, left, top, w, h)

    // a flat patch lying on the road, from z to z + depth: shadows and pools of lamp light
    func drawGroundPatch(x: int, z: int, halfW: int, depth: int, c: Color):
        left = this.projectX(x - halfW, z)
        top = this.projectY(Config::CAMERA, z + depth)

        this.setFoggedPacked(c, fadeAt(z))
        fillScreenRect(this.screen, left, top, this.projectX(x + halfW, z) - left, this.projectY(Config::CAMERA, z) - top + 1)

    // a dark patch on the road under something, so it looks grounded
    func drawShadow(x: int, z: int, halfW: int, depth: int):
        this.drawGroundPatch(x, z, halfW, depth, rgb(4, 4, 8))

    func drawCell(column: int, z: int, kind: int, ticks: int):
        if kind == Kind.EMPTY:
            return

        x = (column - 1) * 120
        detail = z < Config::DEPTH_Z

        if kind == Kind.LOW:
            // a road barrier with hazard stripes and a blinking beacon
            this.drawShadow(x, z, 52, 66)
            this.drawBox(x, z, 60, 45, 0, 30, 255, 140, 30)

            if detail:
                // each diagonal stripe is three small steps
                for s in range(3):
                    for k in range(3):
                        this.drawPanel(x - 35 + s * 30 + k * 5, z, 5, 3 + k * 8, 11 + k * 8, 35, 25, 20)

                // reflector strip along the top edge
                this.drawPanel(x, z, 45, 26, 28, 255, 215, 150)

                if (ticks / 5 + column) % 2 == 0:
                    this.drawPanel(x, z + 30, 9, 29, 40, 140, 110, 40)
                    this.drawPanel(x, z + 30, 5, 30, 37, 255, 245, 150)
                else:
                    this.drawPanel(x, z + 30, 5, 30, 37, 130, 70, 20)

        else if kind == Kind.TALL:
            // a shipping container: reflective band and ribs
            this.drawShadow(x, z, 48, 66)
            this.drawBox(x, z, 60, 40, 0, 100, 235, 50, 70)

            if detail:
                this.drawPanel(x, z, 40, 44, 50, 255, 225, 210)

                for s in range(3):
                    this.drawPanel(x - 24 + s * 24, z, 2, 8, 92, 150, 25, 45)

                // door handles and a darker roof lip
                this.drawPanel(x + 34, z, 2, 20, 70, 120, 30, 40)
                this.drawPanel(x, z, 40, 94, 100, 190, 40, 60)

        else if kind == Kind.BAR:
            // an overhead gate on two poles, with a glowing underside
            this.drawShadow(x, z, 58, 66)
            this.drawPanel(x - 50, z + 30, 3, 0, 30, 110, 120, 130)
            this.drawPanel(x + 50, z + 30, 3, 0, 30, 110, 120, 130)
            this.drawBox(x, z, 60, 55, 30, 85, 50, 220, 200)

            if detail:
                this.drawPanel(x, z, 46, 42, 76, 25, 140, 130)
                this.drawPanel(x, z, 55, 30, 34, 200, 255, 250)

                // a row of small lights that chase along the gate
                for s in range(5):
                    if (ticks / 3 + s) % 5 == 0:
                        this.drawPanel(x - 36 + s * 18, z, 3, 56, 62, 255, 255, 255)
                    else:
                        this.drawPanel(x - 36 + s * 18, z, 3, 56, 62, 60, 200, 190)

        else if kind == Kind.COIN:
            // a thin coin that spins and bobs
            p = (ticks * 2 + column * 13) % 40
            spin = p if p < 20 else 40 - p
            halfW = 3 + spin * 11 / 20
            phase = (ticks + column * 7) % 24
            bob = (phase if phase < 12 else 24 - phase) / 2

            this.drawShadow(x, z, halfW + 4, 30)
            this.drawBox(x, z + 25, 10, halfW, 15 + bob, 45 + bob, 255, 215, 40)

            if detail and halfW > 7:
                this.drawPanel(x, z + 25, halfW * 3 / 5, 21 + bob, 39 + bob, 215, 160, 20)
                this.drawPanel(x - halfW / 3, z + 25, 2, 19 + bob, 41 + bob, 255, 250, 210)

            // now and then a star-shaped glint
            if detail and (ticks + column * 11) % 36 < 4:
                this.drawPanel(x + halfW / 2, z + 24, 1, 33 + bob, 47 + bob, 255, 255, 255)
                this.drawPanel(x + halfW / 2, z + 24, 6, 39 + bob, 41 + bob, 255, 255, 255)

    // A sports car seen from behind
    func drawPlayer(x: int, y: int, h: int, lean: int, ground: int, ticks: int, speed: int):
        // underglow on whatever is below you, smaller when you are higher (helps judge jumps)
        glow = Math::clamp(30 - (y - ground) / 5, 12, 30)
        this.drawPanel(x, 200, glow + 6, ground - 4, ground, 14, 30, 60)
        this.drawPanel(x, 200, glow, ground - 3, ground, 25, 60, 120)
        this.drawPanel(x, 200, glow / 2, ground - 2, ground, 90, 190, 255)

        beltline = y + h * 11 / 20
        wheelTop = y + h * 3 / 10
        bumperTop = y + h / 5

        // tyres with a hub, sticking out a little on each side
        this.drawBox(x - 24, 200, 60, 5, y, wheelTop, 22, 22, 28)
        this.drawBox(x + 24, 200, 60, 5, y, wheelTop, 22, 22, 28)
        this.drawPanel(x - 24, 199, 2, y + h / 10, bumperTop, 120, 125, 135)
        this.drawPanel(x + 24, 199, 2, y + h / 10, bumperTop, 120, 125, 135)

        // body with racing stripes, a highlight along the shoulder line, and a bumper
        this.drawBox(x, 200, 60, 22, y + h / 10, beltline, 50, 120, 240)
        this.drawPanel(x, 199, 21, beltline - 2, beltline, 130, 190, 255)
        this.drawPanel(x - 5, 199, 2, bumperTop, beltline, 235, 240, 255)
        this.drawPanel(x + 5, 199, 2, bumperTop, beltline, 235, 240, 255)
        this.drawPanel(x, 199, 23, y + h / 10, bumperTop, 30, 34, 44)

        // cabin, set back a little (it leans into turns), with a glint on the rear window
        this.drawBox(x + lean, 210, 50, 16, beltline, y + h, 40, 100, 210)
        this.drawPanel(x + lean, 208, 12, beltline + 1, y + h - 2, 20, 32, 55)
        this.drawPanel(x + lean - 6, 207, 2, beltline + h / 8, y + h - 4, 110, 150, 200)

        // spoiler
        this.drawPanel(x - 14, 199, 2, beltline, beltline + h / 8, 25, 28, 36)
        this.drawPanel(x + 14, 199, 2, beltline, beltline + h / 8, 25, 28, 36)
        this.drawPanel(x, 198, 26, beltline + h / 8, beltline + h / 8 + 3, 30, 60, 140)
        this.drawPanel(x, 197, 24, beltline + h / 8 + 2, beltline + h / 8 + 3, 110, 170, 255)

        // tail lights with a soft glow and a hot core, and the number plate
        this.drawPanel(x - 16, 199, 8, wheelTop - 2, y + h * 2 / 5 + 2, 110, 14, 24)
        this.drawPanel(x + 16, 199, 8, wheelTop - 2, y + h * 2 / 5 + 2, 110, 14, 24)
        this.drawPanel(x - 16, 198, 5, wheelTop, y + h * 2 / 5, 200, 20, 30)
        this.drawPanel(x + 16, 198, 5, wheelTop, y + h * 2 / 5, 200, 20, 30)
        this.drawPanel(x - 16, 197, 3, wheelTop + 1, y + h * 2 / 5 - 1, 255, 150, 140)
        this.drawPanel(x + 16, 197, 3, wheelTop + 1, y + h * 2 / 5 - 1, 255, 150, 140)
        this.drawPanel(x, 198, 6, bumperTop, wheelTop, 235, 235, 235)

        // exhaust with a flickering flame that grows with speed
        flicker = ticks % 3
        flame = 2 + flicker + speed / 25
        this.drawPanel(x - 12, 197, 2, y + h / 10, y + h / 10 + 3, 40, 40, 44)
        this.drawPanel(x - 12, 195, 2 + flicker, y + h / 10 - 1, y + h / 10 + flame + 1, 255, 90, 30)
        this.drawPanel(x - 12, 194, 1 + flicker / 2, y + h / 10, y + h / 10 + flame, 255, 200 + flicker * 20, 120)

    // sparks flying off the car after a crash. age counts up from 0
    func drawSparks(x: int, y: int, age: int):
        heat = Math::min(age * 8, 200)

        for i in range(18):
            vx = hash(i * 5 + 3) % 25 - 12
            vy = 3 + hash(i * 5 + 4) % 9
            sx = x + vx * age
            sy = y + 20 + vy * age - age * age / 4

            if sy > 0:
                this.drawPanel(sx, 190, 2, sy, sy + 3, 255, Math::max(230 - heat, 40), Math::max(120 - heat, 0))

    func drawDisc(cx: int, cy: int, r: int, step: int):
        dy: mut = -r

        while dy < r:
            mid = dy + step / 2
            hw = isqrt(r * r - mid * mid)
            fillScreenRect(this.screen, cx - hw, cy + dy, hw * 2, step)
            dy += step

    // a disc that shades from colour a at the top to colour b at the bottom
    func drawGradientDisc(cx: int, cy: int, r: int, step: int, a: Color, b: Color):
        dy: mut = -r

        while dy < r:
            mid = dy + step / 2
            hw = isqrt(r * r - mid * mid)
            setPacked(this.screen, mixColor(a, b, (dy + r) * 100 / (2 * r)))
            fillScreenRect(this.screen, cx - hw, cy + dy, hw * 2, step)
            dy += step

    // everything in the sky that only depends on the window size is worked out here, once per resize,
    // instead of hashing it all again every frame
    func buildScenery(bld: List<int>, win: List<int>, hills: List<int>, stars: List<int>):
        unit = Math::max(this.width / 16, 1)

        // two layers of buildings: x, width, height, and whether it has an antenna (0)
        for layer in range(2):
            seed = 300 + layer * 400
            tallest = 24 - layer * 8

            for i in range(Config::BUILDINGS):
                at = (layer * Config::BUILDINGS + i) * 4
                bld.set(at, (i - 3) * unit + hash(i + seed) % (unit / 2 + 1))
                bld.set(at + 1, Math::max(unit * (50 + hash(i + seed + 40) % 60) / 100, 4))
                bld.set(at + 2, this.horizon * (6 + hash(i + seed + 80) % tallest) / 100)
                bld.set(at + 3, hash(i * 11 + seed) % 4)

        // windows of the near layer: x and y inside the building, and whether it is lit
        size = Math::max(this.height / 300, 2)

        for i in range(Config::BUILDINGS):
            at = (Config::BUILDINGS + i) * 4
            bw = bld.get(at + 1)
            bh = bld.get(at + 2)
            lit = 2 + hash(i * 7 + 700) % (Config::WINDOWS_PER - 1)

            for j in range(Config::WINDOWS_PER):
                w = (i * Config::WINDOWS_PER + j) * 3
                win.set(w, 2 + hash(i * 13 + j * 29 + 700) % Math::max(bw - size - 4, 1))
                win.set(w + 1, 3 + hash(i * 17 + j * 31 + 700) % Math::max(bh - size - 6, 1))
                win.set(w + 2, 1 if j < lit else 0)

        // a rolling ridge of hills: two slow waves plus a little noise
        for c in range(Config::HILL_COLS):
            ridge = tri(c * 7, 160) * 9 + tri(c * 19 + 50, 230) * 5 + hash(c + 900) % 40
            hills.set(c, this.horizon * (10 + ridge * 28 / 1440) / 100)

        // stars: x, y, brightness, twinkle offset
        for i in range(Config::STARS):
            stars.set(i * 4, hash(i * 2) % 1000 * this.width / 1000)
            stars.set(i * 4 + 1, hash(i * 2 + 1) % 1000 * (this.horizon * 3 / 5) / 1000)
            stars.set(i * 4 + 2, 110 + hash(i * 5) % 120)
            stars.set(i * 4 + 3, hash(i * 3))

    func skyBandCount() -> int:
        return Math::clamp(this.horizon / 5, 16, Config::SKY_BANDS)

    // sky colours that only change with the theme, worked out once instead of every frame
    func buildSkyCache(pal: List<int>, cache: List<int>):
        top = pal.get(Config::SKY_TOP)
        glow = pal.get(Config::SKY_GLOW)
        bands = this.skyBandCount()
        last = (bands - 1) * (bands - 1)

        // the glow gathers near the horizon
        for i in range(bands):
            cache.set(i, mixColor(top, glow, i * i * 100 / last))

        sky = mixColor(top, glow, 16)
        moon = pal.get(Config::MOON)

        cache.set(Config::C_HALO_OUT, mixColor(sky, moon, 10))
        cache.set(Config::C_HALO_IN, mixColor(sky, moon, 24))
        cache.set(Config::C_CRATER, mixColor(moon, sky, 18))
        cache.set(Config::C_FAR_CITY, mixColor(pal.get(Config::SKYLINE), glow, 45))
        cache.set(Config::C_HILLS, mixColor(pal.get(Config::HILLS), glow, 30))
        cache.set(Config::C_HORIZON, mixColor(glow, rgb(255, 255, 255), 30))
        cache.set(Config::C_HAZE, mixColor(cache.get(bands - 1), glow, 50))

    // curtains of northern lights
    func drawAurora(cache: List<int>, bands: int, ticks: int, parallax: int, power: int):
        cols = 64
        cw = this.width / cols + 1
        shift = parallax / 12

        for i in range(cols + 2):
            wave = tri(i * 9 + ticks / 2, 120)
            wave2 = tri(i * 23 + ticks / 3 + 40, 200)
            y = this.horizon * (6 + wave * 22 / 100) / 100
            h = this.horizon * (12 + wave2 * 30 / 100) / 100
            strength = (25 + wave2 * 35 / 100) * power / 100
            back = cache.get(Math::min(y * bands / this.horizon, bands - 1))
            x = (i - 1) * cw - shift

            setPacked(this.screen, mixColor(back, rgb(70, 255, 160), strength))
            fillScreenRect(this.screen, x, y, cw, h)
            setPacked(this.screen, mixColor(back, rgb(190, 130, 255), strength * 2 / 3))
            fillScreenRect(this.screen, x, y + h, cw, h / 3)
            setPacked(this.screen, mixColor(back, rgb(215, 255, 230), Math::min(strength + 25, 100)))
            fillScreenRect(this.screen, x, y, cw, Math::max(h / 10, 2))

    // one layer of city skyline on the horizon. The near layer gets antennas and lit windows
    func drawCity(bld: List<int>, win: List<int>, layer: int, shift: int, color: Color, windows: Color, ticks: int):
        first = layer * Config::BUILDINGS
        setPacked(this.screen, color)

        for i in range(Config::BUILDINGS):
            at = (first + i) * 4
            bh = bld.get(at + 2)
            fillScreenRect(this.screen, bld.get(at) - shift, this.horizon - bh, bld.get(at + 1), bh)

        if layer == 0:
            return

        // antennas
        mast = Math::max(this.horizon / 14, 4)

        for i in range(Config::BUILDINGS):
            at = (first + i) * 4

            if bld.get(at + 3) == 0:
                fillScreenRect(this.screen, bld.get(at) - shift + bld.get(at + 1) / 2 - 1, this.horizon - bld.get(at + 2) - mast, 2, mast)

        // windows in two shades, a few switching on and off slowly
        size = Math::max(this.height / 300, 2)

        for p in range(2):
            if p == 0:
                setPacked(this.screen, windows)
            else:
                setPacked(this.screen, mixColor(windows, color, 45))

            for i in range(Config::BUILDINGS):
                at = (first + i) * 4
                bx = bld.get(at) - shift
                top = this.horizon - bld.get(at + 2)

                for j in range(Config::WINDOWS_PER):
                    w = (i * Config::WINDOWS_PER + j) * 3

                    if win.get(w + 2) == 1 and (i + j) % 2 == p and (i * 3 + j + ticks / 150) % 9 != 0:
                        fillScreenRect(this.screen, bx + win.get(w), top + win.get(w + 1), size + 1, size)

        // blinking red lights on top of the antennas
        setScreenColor(this.screen, 255, 50, 50, 255)
        dot = Math::max(this.height / 250, 2)

        for i in range(Config::BUILDINGS):
            at = (first + i) * 4

            if bld.get(at + 3) == 0 and (ticks / 12 + i) % 5 < 2:
                fillScreenRect(this.screen, bld.get(at) - shift + bld.get(at + 1) / 2 - dot / 2, this.horizon - bld.get(at + 2) - mast - dot / 2, dot, dot)

    // gradient sky, stars, aurora, moon or sun, lightning, hills and the city on the horizon
    func drawSky(pal: List<int>, cache: List<int>, bld: List<int>, win: List<int>, hills: List<int>, stars: List<int>, ticks: int, parallax: int, flash: int, boltX: int):
        bands = this.skyBandCount()
        feature = pal.get(Config::FEATURE)
        power = pal.get(Config::FX_POWER)
        white = rgb(235, 240, 255)

        for i in range(bands):
            y0 = this.horizon * i / bands
            y1 = this.horizon * (i + 1) / bands

            if flash > 0:
                setPacked(this.screen, mixColor(cache.get(i), white, flash))
            else:
                setPacked(this.screen, cache.get(i))

            fillScreenRect(this.screen, 0, y0, this.width, y1 - y0)

        // stars, a few of them twinkling
        scale = Math::max(this.height / 400, 1)
        count = Math::min(pal.get(Config::STAR_COUNT), Config::STARS)

        for i in range(count):
            bright: mut = stars.get(i * 4 + 2)
            size: mut = scale

            if (ticks / 4 + stars.get(i * 4 + 3)) % 23 == 0:
                bright = 255
                size = scale * 2

            setScreenColor(this.screen, bright, bright, Math::min(bright + 25, 255), 255)
            fillScreenRect(this.screen, stars.get(i * 4) - parallax / 16, stars.get(i * 4 + 1), size, size)

        if feature == Fx.AURORA and power > 0:
            this.drawAurora(cache, bands, ticks, parallax, power)

        moon = pal.get(Config::MOON)

        if feature == Fx.SYNTH:
            // a big striped sun sinking into the horizon
            r = this.height / 9
            mx = this.width / 2 - parallax / 8
            my = this.horizon - r / 3

            this.drawGradientDisc(mx, my, r, Math::max(r / 14, 2), moon, rgb(255, 50, 150))

            for k in range(6):
                sy = my + k * r / 6
                setPacked(this.screen, cache.get(Math::clamp(sy * bands / this.horizon, 0, bands - 1)))
                fillScreenRect(this.screen, mx - r - 2, sy, r * 2 + 4, 1 + k * r / 40)
        else:
            // moon (or sun) with a soft halo
            r = this.height / 14
            mx = this.width * 7 / 10 - parallax / 8
            my = this.horizon * 2 / 5

            setPacked(this.screen, cache.get(Config::C_HALO_OUT))
            this.drawDisc(mx, my, r * 2, Math::max(r / 3, 2))
            setPacked(this.screen, cache.get(Config::C_HALO_IN))
            this.drawDisc(mx, my, r * 3 / 2, Math::max(r / 4, 2))
            setPacked(this.screen, moon)
            this.drawDisc(mx, my, r, Math::max(r / 8, 2))
            setPacked(this.screen, cache.get(Config::C_CRATER))
            fillScreenRect(this.screen, mx - r / 3, my - r / 4, r / 4, r / 5)
            fillScreenRect(this.screen, mx + r / 6, my + r / 5, r / 5, r / 6)

        // a jagged lightning bolt during a flash
        if flash > 0:
            setScreenColor(this.screen, 235, 240, 255, 255)
            bx: mut = boltX
            by: mut = 0
            thick = Math::max(this.height / 250, 2)

            for k in range(7):
                ny = by + this.horizon / 7
                nx = bx + hash(boltX + k * 17) % 41 - 20
                fillScreenRect(this.screen, bx, by, thick, ny - by)
                fillScreenRect(this.screen, Math::min(bx, nx), ny, Math::max(bx, nx) - Math::min(bx, nx) + thick, thick)
                bx = nx
                by = ny

        // distant hills
        setPacked(this.screen, cache.get(Config::C_HILLS))
        colW = this.width / (Config::HILL_COLS - 8) + 1
        hillShift = parallax / 10

        for c in range(Config::HILL_COLS):
            h = hills.get(c)
            fillScreenRect(this.screen, (c - 4) * colW - hillShift, this.horizon - h, colW, h)

        // far city, then near city with antennas and windows
        this.drawCity(bld, win, 0, parallax / 6, cache.get(Config::C_FAR_CITY), 0, ticks)
        this.drawCity(bld, win, 1, parallax / 3, pal.get(Config::SKYLINE), pal.get(Config::WINDOW), ticks)

        // city lights along the horizon, with a little haze above them
        setPacked(this.screen, cache.get(Config::C_HAZE))
        fillScreenRect(this.screen, 0, this.horizon - 4, this.width, 2)
        setPacked(this.screen, cache.get(Config::C_HORIZON))
        fillScreenRect(this.screen, 0, this.horizon - 2, this.width, 2)

    // the ground in light and dark bands that scroll towards you, with red and white curbs.
    // Each band is one rectangle for the shoulders, a few for the road, and thin slices for the curbs
    func drawGround(scroll: int, pal: List<int>):
        cf = Config::CAMERA * this.focal
        farRows = Math::max(this.height / 16, 1)
        farZ = cf / farRows
        yFar = this.horizon + farRows
        nearZ = cf / (this.height - this.horizon)
        synth = pal.get(Config::FEATURE) == Fx.SYNTH and pal.get(Config::FX_POWER) > 40
        line = pal.get(Config::LINE)

        // the strip by the horizon is lost in the fog
        farFade = fadeAt(farZ)
        this.setFoggedPacked(pal.get(Config::SHOULDER), farFade)
        fillScreenRect(this.screen, 0, this.horizon, this.width, farRows)
        this.setFoggedPacked(pal.get(Config::ROAD), farFade)

        for y in range(this.horizon, yFar, 3):
            offset = (y - this.horizon) * Config::ROAD_HALF / Config::CAMERA
            fillScreenRect(this.screen, this.center - offset, y, offset * 2, 3)

        zs: mut = nearZ - (nearZ + scroll) % Config::BAND

        while zs < farZ:
            yTop = Math::max(this.horizon + cf / (zs + Config::BAND), yFar)
            yBot = this.height if zs <= nearZ else this.horizon + cf / zs

            if yTop < yBot:
                stripe = (zs + scroll) / Config::BAND % 2
                fade = fadeAt(zs + Config::BAND / 2)

                this.setFoggedPacked(pal.get(Config::SHOULDER + stripe), fade)
                fillScreenRect(this.screen, 0, yTop, this.width, yBot - yTop)

                // synthwave: glowing grid lines across the ground
                if synth:
                    this.setFoggedPacked(line, fade * 3 / 4)
                    fillScreenRect(this.screen, 0, yTop, this.width, Math::max((yBot - yTop) / 12, 1))

                // road: taller slices are fine, the curbs hide the steps
                this.setFoggedPacked(pal.get(Config::ROAD + stripe), fade)
                y: mut = yTop

                while y < yBot:
                    sliceH = Math::min(2 + (y - this.horizon) / 40, yBot - y)
                    offset = (y + sliceH / 2 - this.horizon) * Config::ROAD_HALF / Config::CAMERA
                    fillScreenRect(this.screen, this.center - offset, y, offset * 2, sliceH)
                    y += sliceH

                if stripe == 0:
                    this.setFogged(235, 235, 240, fade)
                else:
                    this.setFogged(215, 40, 50, fade)

                y = yTop

                while y < yBot:
                    below = y - this.horizon
                    sliceH = Math::min(3 + below / 80, yBot - y)
                    offset = (below + sliceH / 2) * Config::ROAD_HALF / Config::CAMERA
                    w = 2 + below * 12 / Config::CAMERA

                    fillScreenRect(this.screen, this.center - offset - w / 2, y, w, sliceH)
                    fillScreenRect(this.screen, this.center + offset - w / 2, y, w, sliceH)
                    y += sliceH

            zs += Config::BAND

        // synthwave: grid lines running out to the horizon on both shoulders
        if synth:
            this.setFoggedPacked(line, 55)
            y: mut = yFar

            while y < this.height:
                below = y - this.horizon
                sliceH = Math::min(3 + below / 30, this.height - y)
                w = 1 + below * 3 / Config::CAMERA

                for k in range(4):
                    offset = (below + sliceH / 2) * (330 + k * 140 + k * k * 65) / Config::CAMERA
                    fillScreenRect(this.screen, this.center - offset - w / 2, y, w, sliceH)
                    fillScreenRect(this.screen, this.center + offset - w / 2, y, w, sliceH)

                y += sliceH

    // dashed lines between the lanes.
    // Near dashes are walked one dash at a time, so the gaps cost nothing.
    // Only the last few rows by the horizon, where dashes are under a pixel, are sampled row by row
    func drawLaneLines(scroll: int, line: Color):
        cf = Config::CAMERA * this.focal
        farRows = Math::max(this.height / 16, 1)
        farZ = cf / farRows
        yFar = this.horizon + farRows
        nearZ = cf / (this.height - this.horizon)

        zs: mut = nearZ - (nearZ + scroll) % Config::DASH_PERIOD

        while zs < farZ:
            yTop = Math::max(this.horizon + cf / (zs + Config::DASH_LEN), yFar)
            yBot = this.height if zs <= nearZ else this.horizon + cf / zs

            if yTop < yBot:
                this.setFoggedPacked(line, fadeAt(zs + Config::DASH_LEN / 2))
                y: mut = yTop

                while y < yBot:
                    sliceH = Math::min(Config::LANE_SLICE, yBot - y)
                    below = y - this.horizon
                    offset = below * 60 / Config::CAMERA
                    w = 1 + below * 4 / Config::CAMERA

                    fillScreenRect(this.screen, this.center - offset - w / 2, y, w, sliceH)
                    fillScreenRect(this.screen, this.center + offset - w / 2, y, w, sliceH)
                    y += sliceH

            zs += Config::DASH_PERIOD

        this.setFoggedPacked(line, fadeAt(farZ))

        for y in range(this.horizon + 1, yFar, 2):
            below = y - this.horizon

            if (cf / below + scroll) % Config::DASH_PERIOD < Config::DASH_LEN:
                offset = below * 60 / Config::CAMERA
                w = 1 + below * 4 / Config::CAMERA

                fillScreenRect(this.screen, this.center - offset - w / 2, y, w, 2)
                fillScreenRect(this.screen, this.center + offset - w / 2, y, w, 2)

    // street lamps on both sides, far to near, each with a pool of light on the ground
    func drawPosts(scroll: int, pal: List<int>):
        lamp = pal.get(Config::LAMP)
        outer = mixColor(pal.get(Config::SHOULDER), lamp, 14)
        inner = mixColor(pal.get(Config::SHOULDER), lamp, 30)
        farZ = Config::CAMERA * this.focal / Math::max(this.height / 16, 1)
        first = 150 + (Config::POST_PERIOD - (150 + scroll) % Config::POST_PERIOD) % Config::POST_PERIOD
        k: mut = (farZ - first) / Config::POST_PERIOD

        while k >= 0:
            z = first + k * Config::POST_PERIOD

            for side in range(2):
                out = side * 2 - 1    // -1 on the left, 1 on the right
                px = out * Config::POST_X

                // Subtle, elongated pool of warm light.
                pool = mixColor(pal.get(Config::SHOULDER), lamp, 12)
                this.drawLampPool(out * 236, z - 65, 65, 130, pool)

                this.drawPanel(px, z, 3, 0, 150, 70, 76, 92)
                this.drawPanel(px - out * 18, z, 18, 146, 151, 70, 76, 92)
                this.drawPanel(px - out * 36, z, 9, 134, 146, 60, 64, 78)
                this.drawPanel(px - out * 36, z, 6, 136, 146, red(lamp), green(lamp), blue(lamp))

            k--

    // snow, rain, embers or fireflies drifting across the screen
    func drawWeather(kind: int, power: int, ticks: int, lamp: Color):
        n = Config::PARTICLES * power / 100
        w = this.width
        h = this.height

        if kind == Fx.SNOW:
            size = Math::max(h / 250, 2)
            setScreenColor(this.screen, 240, 245, 255, 255)

            for i in range(n):
                fall = 2 + hash(i * 3) % 4
                sway = tri(ticks + i * 13, 90) * w / 2000
                sx = (hash(i * 3 + 1) % 1000 * w / 1000 + sway) % w
                sy = (hash(i * 3 + 2) % 1000 * h / 1000 + ticks * fall) % h
                fillScreenRect(this.screen, sx, sy, size + i % 2, size + i % 2)

        else if kind == Fx.RAIN:
            streak = Math::max(h / 28, 6)
            thick = Math::max(h / 500, 1)
            setScreenColor(this.screen, 160, 175, 210, 255)

            for i in range(n * 2):
                fall = 22 + hash(i * 3) % 10
                sx = (hash(i * 3 + 1) % 1000 * w / 1000 + w - ticks * 4 % w) % w
                sy = (hash(i * 3 + 2) % 1000 * h / 1000 + ticks * fall) % h
                fillScreenRect(this.screen, sx, sy, thick, streak / 2)
                fillScreenRect(this.screen, sx - thick, sy + streak / 2, thick, streak / 2)

        else if kind == Fx.EMBERS:
            size = Math::max(h / 300, 2)

            for p in range(2):
                if p == 0:
                    setScreenColor(this.screen, 255, 110, 30, 255)
                else:
                    setScreenColor(this.screen, 255, 215, 120, 255)

                for i in range(n):
                    if i % 2 == p:
                        rise = 2 + hash(i * 3) % 4
                        sway = tri(ticks * 2 + i * 17, 70) * w / 1500
                        sx = (hash(i * 3 + 1) % 1000 * w / 1000 + sway) % w
                        sy = h - 1 - (hash(i * 3 + 2) % 1000 * h / 1000 + ticks * rise) % h
                        fillScreenRect(this.screen, sx, sy, size, size)

        else if kind == Fx.FIREFLIES:
            size = Math::max(h / 280, 2)
            band = (h - this.horizon) / 2 + this.horizon / 3
            setPacked(this.screen, mixColor(lamp, rgb(200, 255, 120), 60))

            for i in range(n / 2):
                if (ticks / 5 + hash(i)) % 12 < 7:
                    sx = (hash(i * 3 + 1) % 1000 * w / 1000 + tri(ticks + i * 29, 160) * w / 700) % w
                    sy = this.horizon - this.horizon / 3 + (hash(i * 3 + 2) % 1000 * band / 1000 + tri(ticks * 2 + i * 7, 120) * h / 1500) % band
                    fillScreenRect(this.screen, sx, sy, size, size)


    // A soft, perspective-shaped pool of streetlamp light.
    func drawLampPool(x: int, z: int, halfW: int, depth: int, c: Color):
        slices = 12

        for i in range(slices):
            // Taper the light towards both ends.
            t = i * 2 - (slices - 1)
            l_width = halfW * (slices * slices - t * t) / (slices * slices)

            if this.width > 0:
                nearZ = z + i * depth / slices
                farZ = z + (i + 1) * depth / slices

                left = this.projectX(x - l_width, nearZ)
                right = this.projectX(x + l_width, nearZ)
                top = this.projectY(Config::CAMERA, farZ)
                bottom = this.projectY(Config::CAMERA, nearZ)

                fade = fadeAt(nearZ + depth / 2)
                this.setFoggedPacked(c, fade)
                fillScreenRect(this.screen, left, top, right - left, bottom - top + 1)


// one random row. The safe lane is never TALL, so there is always a way through
func spawnRow(row: int, level: int, rng: Random, cells: List<int>):
    safe = rng.nextInt(299) % 3
    previous = (row + Config::ROWS - 1) % Config::ROWS

    for column in range(3):
        kind: mut = Kind.EMPTY
        roll = rng.nextInt(299) % 10

        if column == safe:
            // obstacles in the safe lane are capped, so coins can still appear at high levels
            if roll < Math::min(1 + level / 2, Config::MAX_SAFE_DENSITY):
                kind = Kind.LOW if rng.nextInt(299) % 2 == 0 else Kind.BAR
            else if roll > 6:
                kind = Kind.COIN
        else if roll < Math::min(Config::START_DENSITY + level / 2, Config::MAX_DENSITY):
            pick = rng.nextInt(299) % 4

            if pick == 0:
                kind = Kind.LOW
            else if pick == 1:
                kind = Kind.BAR
            else:
                kind = Kind.TALL

        // two oranges back to back are really hard, so the second usually becomes a bar.
        // Past HARD_LEVEL they slip through more and more often
        if kind == Kind.LOW and cells.get(previous * 3 + column) == Kind.LOW:
            hard = Math::max(level - Config::HARD_LEVEL, 0)
            odds = Math::max(Config::DOUBLE_LOW - hard / 2, 2)

            if rng.nextInt(299) % odds != 0:
                kind = Kind.BAR

        cells.set(row * 3 + column, kind)

func resetRows(rng: Random, cells: List<int>, depths: List<int>):
    for i in range(Config::ROWS):
        spawnRow(i, 0, rng, cells)
        depths.set(i, 2000 + i * Config::START_SPEED * Config::REACTION)

func main() -> int:
    width: mut = 1280
    height: mut = 720

    Console::initConsole()
    Console::hide()

    screen = createScreen(width, height, "Dodge 3D")
    rng = init Random()

    // small formulas used in several places
    laneX = lambda(column: int) = (column - 1) * 120
    coinValue = lambda(l: int) = Config::COIN_VALUE + l * Config::COIN_PER_LEVEL
    levelRows = lambda(l: int) = Config::LEVEL_ROWS + l * Config::LEVEL_GROWTH
    textWidth = lambda(text: str) = len(text) * 9    // the HUD font is about 9 pixels per character

    music = loadSound(Config::MUSIC_FILE)
    musicVoice = playSoundEx(music, Config::MUSIC_VOLUME, 0, true)

    // sky top, sky glow, fog, shoulder A, shoulder B, road A, road B, skyline, moon,
    // windows, lamps, lane lines, hills, number of stars, feature
    colors = init List<int>((Config::THEMES + 1) * Config::SLOTS)

    // 1 midnight highway
    addTheme(colors, rgb(6, 8, 28), rgb(90, 60, 140), rgb(46, 40, 84), rgb(18, 24, 44), rgb(22, 30, 52), rgb(34, 34, 48), rgb(40, 40, 56), rgb(14, 12, 30), rgb(230, 230, 255), rgb(255, 205, 110), rgb(255, 240, 190), rgb(215, 215, 200), rgb(30, 26, 62), 50, Fx.NONE)
    // 2 sunset strip
    addTheme(colors, rgb(28, 6, 40), rgb(250, 120, 80), rgb(130, 62, 82), rgb(40, 16, 40), rgb(50, 20, 46), rgb(44, 30, 46), rgb(52, 36, 54), rgb(40, 10, 40), rgb(255, 200, 90), rgb(255, 190, 110), rgb(255, 220, 150), rgb(240, 215, 190), rgb(90, 32, 66), 12, Fx.NONE)
    // 3 teal dawn
    addTheme(colors, rgb(4, 22, 40), rgb(120, 200, 190), rgb(50, 110, 115), rgb(10, 40, 44), rgb(14, 50, 52), rgb(30, 40, 46), rgb(36, 48, 54), rgb(6, 30, 40), rgb(240, 255, 230), rgb(255, 230, 160), rgb(230, 255, 240), rgb(215, 235, 225), rgb(16, 66, 72), 30, Fx.NONE)
    // 4 synthwave
    addTheme(colors, rgb(16, 2, 36), rgb(255, 60, 160), rgb(90, 20, 96), rgb(26, 6, 46), rgb(30, 8, 52), rgb(20, 10, 36), rgb(24, 12, 42), rgb(30, 6, 54), rgb(255, 220, 90), rgb(0, 235, 255), rgb(255, 90, 210), rgb(0, 235, 255), rgb(70, 12, 100), 35, Fx.SYNTH)
    // 5 aurora pass
    addTheme(colors, rgb(2, 10, 26), rgb(30, 100, 130), rgb(50, 80, 104), rgb(150, 168, 190), rgb(166, 184, 206), rgb(40, 48, 62), rgb(46, 54, 70), rgb(8, 20, 36), rgb(220, 240, 255), rgb(255, 225, 150), rgb(200, 230, 255), rgb(230, 240, 255), rgb(70, 92, 124), 60, Fx.AURORA)
    // 6 desert noon
    addTheme(colors, rgb(40, 110, 205), rgb(250, 215, 160), rgb(225, 190, 145), rgb(200, 150, 92), rgb(214, 164, 104), rgb(74, 66, 64), rgb(84, 74, 70), rgb(160, 110, 80), rgb(255, 252, 225), rgb(110, 70, 55), rgb(255, 245, 210), rgb(250, 225, 110), rgb(196, 138, 96), 0, Fx.NONE)
    // 7 firefly forest
    addTheme(colors, rgb(2, 14, 10), rgb(46, 118, 70), rgb(22, 54, 38), rgb(10, 34, 18), rgb(14, 42, 22), rgb(30, 36, 34), rgb(36, 42, 40), rgb(4, 22, 12), rgb(230, 255, 200), rgb(255, 215, 120), rgb(255, 230, 140), rgb(220, 230, 190), rgb(8, 44, 26), 30, Fx.FIREFLIES)
    // 8 golden hour
    addTheme(colors, rgb(64, 44, 100), rgb(255, 185, 95), rgb(185, 125, 105), rgb(92, 62, 52), rgb(104, 70, 58), rgb(52, 44, 50), rgb(60, 50, 56), rgb(66, 34, 54), rgb(255, 235, 160), rgb(255, 215, 140), rgb(255, 210, 120), rgb(255, 232, 185), rgb(128, 76, 76), 5, Fx.NONE)
    // 9 blizzard
    addTheme(colors, rgb(62, 72, 92), rgb(175, 188, 208), rgb(155, 165, 185), rgb(200, 210, 226), rgb(214, 222, 236), rgb(72, 78, 90), rgb(80, 86, 98), rgb(94, 104, 124), rgb(240, 245, 255), rgb(255, 215, 140), rgb(255, 240, 200), rgb(255, 200, 70), rgb(142, 152, 174), 0, Fx.SNOW)
    // 10 volcano run
    addTheme(colors, rgb(20, 4, 4), rgb(255, 92, 24), rgb(112, 32, 18), rgb(32, 14, 12), rgb(40, 18, 14), rgb(28, 20, 22), rgb(34, 24, 26), rgb(18, 6, 6), rgb(255, 160, 60), rgb(255, 120, 40), rgb(255, 150, 70), rgb(255, 185, 95), rgb(66, 16, 10), 8, Fx.EMBERS)
    // 11 thunderstorm
    addTheme(colors, rgb(10, 12, 22), rgb(64, 74, 104), rgb(42, 48, 66), rgb(16, 22, 28), rgb(20, 26, 34), rgb(24, 28, 36), rgb(28, 32, 42), rgb(12, 14, 24), rgb(170, 180, 205), rgb(255, 210, 120), rgb(220, 230, 255), rgb(200, 210, 225), rgb(26, 30, 44), 0, Fx.RAIN)
    // 12 neon city
    addTheme(colors, rgb(0, 6, 22), rgb(0, 120, 255), rgb(12, 40, 92), rgb(6, 12, 30), rgb(8, 16, 38), rgb(14, 16, 32), rgb(18, 20, 38), rgb(4, 10, 32), rgb(180, 240, 255), rgb(120, 255, 235), rgb(0, 255, 200), rgb(255, 40, 190), rgb(10, 32, 74), 25, Fx.NONE)
    // crash
    addTheme(colors, rgb(30, 2, 6), rgb(170, 30, 30), rgb(90, 20, 24), rgb(36, 10, 12), rgb(44, 12, 14), rgb(40, 22, 26), rgb(48, 26, 30), rgb(24, 4, 8), rgb(255, 120, 100), rgb(255, 110, 80), rgb(255, 120, 100), rgb(220, 160, 150), rgb(60, 10, 16), 20, Fx.NONE)
    // the snapshot slot
    zeros(colors, Config::SLOTS)

    pal = init List<int>(Config::PAL_SIZE)
    zeros(pal, Config::PAL_SIZE)
    skyCache = init List<int>(Config::SKY_CACHE)
    zeros(skyCache, Config::SKY_CACHE)
    bld = init List<int>(Config::BUILDINGS * 8)
    zeros(bld, Config::BUILDINGS * 8)
    win = init List<int>(Config::BUILDINGS * Config::WINDOWS_PER * 3)
    zeros(win, Config::BUILDINGS * Config::WINDOWS_PER * 3)
    hills = init List<int>(Config::HILL_COLS)
    zeros(hills, Config::HILL_COLS)
    stars = init List<int>(Config::STARS * 4)
    zeros(stars, Config::STARS * 4)

    cells = init List<int>(Config::ROWS * 3)
    depths = init List<int>(Config::ROWS)

    for i in range(Config::ROWS * 3):
        cells.add(Kind.EMPTY)

    for i in range(Config::ROWS):
        depths.add(0)

    resetRows(rng, cells, depths)

    front: mut = 0
    passed: mut = false
    lane: mut = 1
    playerX: mut = 0
    playerY: mut = 0
    playerH: mut = Config::STAND
    jumpSpeed: mut = 0
    ground: mut = 0        // height of the surface under the player
    pinned: mut = false    // whether there is something right above a ducking player
    speed: mut = Config::START_SPEED
    speedTimer: mut = 0
    ticks: mut = 0
    rowsDone: mut = 0
    level: mut = 0
    score: mut = 0
    best: mut = 0
    coins: mut = 0
    scroll: mut = 0
    banner: mut = 0
    shake: mut = 0
    alive: mut = true
    prevLeft: mut = false
    prevRight: mut = false
    prevJump: mut = false
    prevDown: mut = false
    jumpBuffer: mut = 0      // frames left on a buffered jump press
    dropping: mut = false    // fast drop, started by a fresh duck press in the air
    fullscreen: mut = false
    prevF11: mut = false
    popTimer: mut = 0        // frames left on the "+points" that floats up from a coin
    popX: mut = 0
    popText: mut = ""
    nextTick: mut = Time::nanos() + Config::TIME_PER_FRAME

    // theme fading: the palette goes from themeFrom to themeTo as blend goes from 0 to 100
    themeFrom: mut = 0
    themeTo: mut = 0
    blend: mut = 100
    buildPalette(colors, pal, 0, 0, 100)

    // the view is only rebuilt when the window size, the shake or the colours change
    view: mut = createView(screen, width, height, 0, pal.get(Config::FOG))
    viewShift: mut = 0
    view.buildSkyCache(pal, skyCache)
    view.buildScenery(bld, win, hills, stars)

    // HUD text is only rebuilt when a number on it changes, not every frame
    hudScore: mut = ""
    hudLevel: mut = ""
    hudBanner: mut = ""
    hudName: mut = ""
    shownScore: mut = -1
    shownBest: mut = -1
    shownCoins: mut = -1
    shownLevel: mut = -1
    shownSpeed: mut = -1

    crashText = "CRASH! - press Enter to restart"

    // once the crash screen has settled, it is drawn once and then left alone
    still: mut = false

    while isScreenRunning(screen):
        pollScreenEvents(screen)

        // F11 switches between fullscreen and windowed
        f11 = isKeyPressed(Keys::KEY_F11)

        if f11 and not prevF11:
            fullscreen = not fullscreen
            setScreenFullscreen(screen, fullscreen)

        prevF11 = f11

        width = getScreenWidth(screen)
        height = getScreenHeight(screen)

        left = isKeyPressed(Keys::KEY_LEFT) or isKeyPressed(Keys::KEY_A)
        right = isKeyPressed(Keys::KEY_RIGHT) or isKeyPressed(Keys::KEY_D)

        if alive and left and not prevLeft and lane > 0:
            lane--

        if alive and right and not prevRight and lane < 2:
            lane++

        prevLeft = left
        prevRight = right

        if alive:
            ticks++

            // each step up in speed takes a little longer than the last,
            // but past HARD_LEVEL the steps come quicker again
            speedTimer++
            hard = Math::max(level - Config::HARD_LEVEL, 0)
            speedTicks = Math::max(Config::SPEED_INCREMENT_TICKS + speed - hard * 3, Config::SPEED_INCREMENT_TICKS)

            if speedTimer >= speedTicks and speed < Config::MAX_SPEED:
                speed++
                speedTimer = 0

            if banner > 0:
                banner--

            if popTimer > 0:
                popTimer--

            // slide towards the chosen lane
            targetX = laneX(lane)

            if playerX < targetX:
                playerX += 30

            if playerX > targetX:
                playerX -= 30

            // move world first
            for i in range(Config::ROWS):
                depths.set(i, depths.get(i) - speed)

            scroll = (scroll + speed) % Config::SCROLL_WRAP

            ground = 0
            pinned = false

            // true only while the nearest row really overlaps the ship in depth:
            // the ship covers z 200..260 and a box covers z..z+60.
            // The window is 120 long, so even at MAX_SPEED a row can't skip it
            z = depths.get(front)
            beside = z > Config::PASSED_Z and z <= 260

            if beside:
                for column in range(3):
                    kind = cells.get(front * 3 + column)
                    dx = playerX - laneX(column)
                    solid = kind == Kind.LOW or kind == Kind.TALL or kind == Kind.BAR

                    if solid and dx > -64 and dx < 64:
                        top = topOf(kind)
                        onTop = playerY >= top or (jumpSpeed <= 0 and playerY >= top - Config::LEDGE)

                        // coming from above
                        // this is something to stand on
                        if onTop and top > ground:
                            ground = top

                        // already ducked underneath
                        // can't stand up yet
                        if playerH == Config::DUCK and playerY + Config::DUCK <= bottomOf(kind) and playerY + Config::STAND > bottomOf(kind):
                            pinned = true

            if playerY < ground:
                playerY = ground
                jumpSpeed = 0

            // jump, duck, or drop quickly out of a jump
            down = isKeyPressed(Keys::KEY_DOWN) or isKeyPressed(Keys::KEY_SHIFT) or isKeyPressed(Keys::KEY_S)
            jump = isKeyPressed(Keys::KEY_SPACE) or isKeyPressed(Keys::KEY_UP) or isKeyPressed(Keys::KEY_W)

            // holding jump keeps jumping every time you land, even while ducking.
            // A quick tap is also remembered for a few frames, so tapping just before landing still works
            if jump and not prevJump:
                jumpBuffer = Config::JUMP_BUFFER
            else if jumpBuffer > 0:
                jumpBuffer--

            // a fresh duck press in the air starts a fast drop. Holding duck from the ground doesn't
            if not down:
                dropping = false
            else if not prevDown and playerY > ground:
                dropping = true

            prevJump = jump
            prevDown = down

            if playerY == ground and (jump or jumpBuffer > 0) and not pinned:
                jumpSpeed = Config::JUMP
                jumpBuffer = 0
                dropping = false
            else if playerY > ground and dropping:
                jumpSpeed = -Config::JUMP

            playerY += jumpSpeed

            if playerY > ground:
                jumpSpeed -= 2
            else:
                playerY = ground
                jumpSpeed = 0

            // duck on the ground or while dropping. Jumping out of a duck stands you up in the air
            ducking = down and (playerY == ground or dropping)
            playerH = Config::DUCK if ducking or pinned else Config::STAND

            // collisions and coins
            // clipping the back end of a box that is almost gone doesn't crash.
            // The first frame beside the ship always counts, so fast rows can't skip it
            solidHit = z > Config::PASSED_Z + Config::BACK_GRACE or z + speed > 260

            if beside:
                for column in range(3):
                    kind = cells.get(front * 3 + column)
                    dx = playerX - laneX(column)
                    touching = dx > -64 and dx < 64 and playerY < topOf(kind) and playerY + playerH > bottomOf(kind)

                    if kind != Kind.EMPTY and touching:
                        if kind == Kind.COIN:
                            value = coinValue(level)
                            coins++
                            score += value
                            cells.set(front * 3 + column, Kind.EMPTY)
                            popTimer = 20
                            popX = laneX(column)
                            popText = "+" + value
                        else if solidHit:
                            alive = false
                            shake = 24
                            setVoiceVolume(musicVoice, Config::CRASH_VOLUME)

            if alive and not passed and depths.get(front) <= Config::PASSED_Z:
                passed = true
                rowsDone++
                score += 1 + level

                if rowsDone >= levelRows(level):
                    level++
                    rowsDone = 0
                    banner = 75

            if score > best:
                best = score

            if alive and depths.get(front) <= Config::REMOVE_Z:
                last = (front + Config::ROWS - 1) % Config::ROWS
                frames = Math::clamp(Config::REACTION - level, Config::MIN_REACTION, Config::REACTION)

                spawnRow(front, level, rng, cells)
                depths.set(front, depths.get(last) + speed * frames)

                front = (front + 1) % Config::ROWS
                passed = false

        else if isKeyPressed(Keys::KEY_ENTER):
            resetRows(rng, cells, depths)
            front = 0
            passed = false
            lane = 1
            playerX = 0
            playerY = 0
            playerH = Config::STAND
            jumpSpeed = 0
            ground = 0
            pinned = false
            speed = Config::START_SPEED
            speedTimer = 0
            ticks = 0
            rowsDone = 0
            level = 0
            score = 0
            coins = 0
            scroll = 0
            banner = 0
            shake = 0
            alive = true
            jumpBuffer = 0
            dropping = false
            popTimer = 0
            setVoiceVolume(musicVoice, Config::MUSIC_VOLUME)

        // the camera shakes after a crash
        if shake > 0:
            shake--

        shift = (shake if shake % 2 == 0 else -shake) * 2

        // a new level (or a crash) fades smoothly into its colours.
        // The fade starts from whatever is on screen, even if another fade was still running
        target = Config::CRASH_THEME if not alive else level % Config::LEVEL_THEMES
        dirty: mut = false

        if target != themeTo:
            for s in range(Config::SLOTS):
                colors.set(Config::SNAPSHOT * Config::SLOTS + s, pal.get(s))

            themeFrom = Config::SNAPSHOT
            themeTo = target
            blend = 0

        if blend < 100:
            blend = Math::min(blend + (Config::BLEND_STEP if alive else Config::CRASH_BLEND_STEP), 100)
            buildPalette(colors, pal, themeFrom, themeTo, blend)
            dirty = true

        // nothing is drawn while the window is minimised (and nothing divides by a zero height)
        drawable = width >= Config::MIN_SIZE and height >= Config::MIN_SIZE
        resized = width != view.width or height != view.height

        if drawable and (resized or dirty or shift != viewShift):
            view = createView(screen, width, height, shift, pal.get(Config::FOG))
            viewShift = shift

            if resized or dirty:
                view.buildSkyCache(pal, skyCache)

            if resized:
                view.buildScenery(bld, win, hills, stars)

        if drawable and (resized or dirty or alive or shake > 0 or not still):
            still = not alive and shake == 0 and blend >= 100

            feature = pal.get(Config::FEATURE)
            power = pal.get(Config::FX_POWER)

            // thunderstorms: every few seconds there may be a lightning flash
            flash: mut = 0
            boltX: mut = 0

            if feature == Fx.RAIN and alive:
                cycle = ticks % 150

                if hash(ticks / 150 + 3) % 3 == 0 and cycle < 8:
                    flash = (8 - cycle) * 8 * power / 100
                    boltX = hash(ticks / 150 + 11) % 1000 * view.width / 1000

            // sky and ground together cover the whole screen, so there is no need to clear it
            parallax = playerX / 4
            view.drawSky(pal, skyCache, bld, win, hills, stars, ticks, parallax, flash, boltX)
            view.drawGround(scroll, pal)
            view.drawLaneLines(scroll, pal.get(Config::LINE))
            view.drawPosts(scroll, pal)

            // far rows first
            for k in range(Config::ROWS - 1):
                i = (front + Config::ROWS - 1 - k) % Config::ROWS
                depth = depths.get(i)

                for column in range(3):
                    view.drawCell(column, depth, cells.get(i * 3 + column), ticks)

            // nearest row: boxes the player is level with go behind it, the rest in front
            near = depths.get(front)

            for column in range(3):
                kind = cells.get(front * 3 + column)

                if not (near < 200 and playerY < topOf(kind)):
                    view.drawCell(column, near, kind, ticks)

            lean = (laneX(lane) - playerX) / 10
            view.drawPlayer(playerX, playerY, playerH, lean, ground, ticks, speed)

            if near < 200:
                for column in range(3):
                    kind = cells.get(front * 3 + column)

                    if playerY < topOf(kind):
                        view.drawCell(column, near, kind, ticks)

            if not alive and shake > 0:
                view.drawSparks(playerX, playerY, 24 - shake)

            if feature >= Fx.SNOW and power > 0:
                view.drawWeather(feature, power, ticks, pal.get(Config::LAMP))

            // points floating up from a collected coin
            if popTimer > 0 and alive:
                px = view.projectX(popX, 200) - textWidth(popText) / 2
                py = view.projectY(Config::CAMERA - 70 - (20 - popTimer) * 3, 200)
                setScreenColor(screen, 0, 0, 0, 255)
                drawScreenText(screen, popText, px + 2, py + 2)
                setScreenColor(screen, 255, 225, 90, 255)
                drawScreenText(screen, popText, px, py)

            if score != shownScore or best != shownBest or coins != shownCoins:
                hudScore = "SCORE: " + score + "   BEST: " + best + "   COINS: " + coins
                shownScore = score
                shownBest = best
                shownCoins = coins

            if level != shownLevel:
                which = level % Config::LEVEL_THEMES

                if which == 0:
                    hudName = ThemeName.MIDNIGHT
                else if which == 1:
                    hudName = ThemeName.SUNSET
                else if which == 2:
                    hudName = ThemeName.DAWN
                else if which == 3:
                    hudName = ThemeName.SYNTHWAVE
                else if which == 4:
                    hudName = ThemeName.AURORA
                else if which == 5:
                    hudName = ThemeName.DESERT
                else if which == 6:
                    hudName = ThemeName.FOREST
                else if which == 7:
                    hudName = ThemeName.GOLDEN
                else if which == 8:
                    hudName = ThemeName.BLIZZARD
                else if which == 9:
                    hudName = ThemeName.VOLCANO
                else if which == 10:
                    hudName = ThemeName.STORM
                else:
                    hudName = ThemeName.NEON

            if level != shownLevel or speed != shownSpeed:
                hudLevel = "LEVEL: " + (level + 1) + "   SPEED: " + speed + "   COIN: +" + coinValue(level)
                hudBanner = "LEVEL " + (level + 1) + "!"
                shownLevel = level
                shownSpeed = speed

            // HUD text with a drop shadow, so it reads on any sky
            tx = view.width / 40
            setScreenColor(screen, 0, 0, 0, 255)
            drawScreenText(screen, hudScore, tx + 2, view.height / 40 + 2)
            drawScreenText(screen, hudLevel, tx + 2, view.height / 12 + 2)
            setScreenColor(screen, 255, 255, 255, 255)
            drawScreenText(screen, hudScore, tx, view.height / 40)
            drawScreenText(screen, hudLevel, tx, view.height / 12)

            // segmented speed gauge, green when slow and red when fast
            gw = view.width / 4
            gx = view.width - gw - view.width / 40
            gy = view.height / 40
            gh = Math::max(view.height / 60, 6)
            segs = 20
            sw = Math::max(gw / segs, 3)
            filled = speed * segs / Config::MAX_SPEED

            setScreenColor(screen, 0, 0, 0, 255)
            fillScreenRect(screen, gx - 2, gy - 2, sw * segs + 3, gh + 4)

            for s in range(segs):
                tt = s * 100 / (segs - 1)
                c: mut = rgb(mix(80, 255, tt), mix(220, 60, tt), 60)

                if s >= filled:
                    c = mixColor(c, rgb(0, 0, 0), 78)

                setPacked(screen, c)
                fillScreenRect(screen, gx + s * sw + 1, gy, sw - 2, gh)

            ty = view.horizon + view.height / 12

            if banner > 0 and alive:
                setScreenColor(screen, 0, 0, 0, 255)
                bx = view.width / 2 - textWidth(hudBanner) / 2
                drawScreenText(screen, hudBanner, bx + 2, ty + 2)
                setScreenColor(screen, 255, 230, 120, 255)
                drawScreenText(screen, hudBanner, bx, ty)

                nx = view.width / 2 - textWidth(hudName) / 2
                ny = ty + view.height / 24
                setScreenColor(screen, 0, 0, 0, 255)
                drawScreenText(screen, hudName, nx + 2, ny + 2)
                setScreenColor(screen, 210, 235, 255, 255)
                drawScreenText(screen, hudName, nx, ny)

            if not alive:
                setScreenColor(screen, 20, 0, 4, 255)
                fillScreenRect(screen, view.width / 2 - 165, ty - 14, 330, 48)
                setScreenColor(screen, 255, 90, 90, 255)
                fillScreenRect(screen, view.width / 2 - 165, ty + 32, 330, 2)
                setScreenColor(screen, 255, 255, 255, 255)
                drawScreenText(screen, crashText, view.width / 2 - textWidth(crashText) / 2, ty)

            presentScreen(screen)

        if isKeyPressed(Keys::KEY_ESCAPE):
            closeScreen(screen)

        now = Time::nanos()
        remaining = nextTick - now

        if remaining > 0:
            Time::sleepNanos(remaining)

        nextTick += Config::TIME_PER_FRAME

        if nextTick < now:
            nextTick = now + Config::TIME_PER_FRAME

    freeSound(music)
    shutdownAudio()
    return 0