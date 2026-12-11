using graphics
using graphics.keys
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
    global MAX_SAFE_DENSITY = 5                // Out of 10: the most obstacles the safe lane ever gets
    global HARD_LEVEL = 8                      // Past this level, extra difficulty keeps piling on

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

    // what a cell can hold
    global EMPTY = 0   // none
    global LOW = 1     // jump over it
    global TALL = 2    // change lane
    global BAR = 3     // duck under it
    global COIN = 4    // get it

    // colour themes: one per level colour, plus the crash
    global THEMES = 4
    global SLOTS = 9
    global SKY_TOP = 0
    global SKY_GLOW = 1
    global FOG = 2
    global SHOULDER = 3   // and 4 for the second stripe
    global ROAD = 5       // and 6 for the second stripe
    global SKYLINE = 7
    global MOON = 8

    // rendering cost
    global DEPTH_Z = 2600      // boxes farther than this are drawn flat and without details
    global SLICE_PIXELS = 4    // one depth slice per this many pixels of visible depth
    global MAX_SLICES = 10     // most slices a box ever gets (up close)
    global LANE_SLICE = 4      // height of one lane dash slice in pixels
    global STARS = 40
    global BUILDINGS = 20

    // music
    global MUSIC_FILE = "dodge3d_audio.wav"
    global MUSIC_VOLUME = 70        // percent
    global CRASH_VOLUME = 25        // percent, while the crash screen is up

    // screen
    global FPS = 30
    global TIME_PER_FRAME = 1_000_000_000d / FPS

struct View:
    screen: anyptr
    width: int
    height: int
    focal: int
    horizon: int
    center: int
    theme: int
    fogR: int
    fogG: int
    fogB: int

// colours are packed into one int as r * 65536 + g * 256 + b
func rgb(r: int, g: int, b: int) -> int:
    return r * 65536 + g * 256 + b

func red(c: int) -> int:
    return c / 65536

func green(c: int) -> int:
    return c / 256 % 256

func blue(c: int) -> int:
    return c % 256

// t = 0 gives a, t = 100 gives b
func mix(a: int, b: int, t: int) -> int:
    return a + (b - a) * t / 100

func mixColor(a: int, b: int, t: int) -> int:
    return rgb(mix(red(a), red(b), t), mix(green(a), green(b), t), mix(blue(a), blue(b), t))

func setPacked(screen: anyptr, c: int):
    setScreenColor(screen, red(c), green(c), blue(c), 255)

func addTheme(colors: List<int>, skyTop: int, skyGlow: int, fog: int, shoulderA: int, shoulderB: int, roadA: int, roadB: int, skyline: int, moon: int):
    colors.add(skyTop)
    colors.add(skyGlow)
    colors.add(fog)
    colors.add(shoulderA)
    colors.add(shoulderB)
    colors.add(roadA)
    colors.add(roadB)
    colors.add(skyline)
    colors.add(moon)

// cheap repeatable pseudo random numbers, for scenery that must not flicker
func hash(n: int) -> int:
    a = (n * 7919 + 104729) % 65521
    return (a * 4783 + n * 31) % 65521

func isqrt(n: int) -> int:
    if n <= 0:
        return 0

    x: mut = n
    y: mut = (x + 1) / 2

    while y < x:
        x = y
        y = (x + n / x) / 2

    return x

func createView(screen: anyptr, width: int, height: int, shift: int, theme: int, fog: int) -> View:
    focal = Math::min(width, height * 4 / 3) / 2
    return init View(screen, width, height, focal, height / 5, width / 2 + shift, theme, red(fog), green(fog), blue(fog))

// 3D to 2D
// divide by depth (z), so far things look smaller
func projectX(view: View, x: int, z: int) -> int:
    return view.center + x * view.focal / z

func projectY(view: View, y: int, z: int) -> int:
    return view.horizon + y * view.focal / z

// how much of its own colour something keeps at this depth (the rest is fog)
func fadeAt(z: int) -> int:
    return Math::clamp(100 - (z - 500) / 22, 12, 100)

func setFogged(view: View, r: int, g: int, b: int, fade: int):
    setScreenColor(view.screen, mix(view.fogR, r, fade), mix(view.fogG, g, fade), mix(view.fogB, b, fade), 255)

func setFoggedPacked(view: View, c: int, fade: int):
    setFogged(view, red(c), green(c), blue(c), fade)

// a box between heights low and high, with a lit top and shaded sides
func drawBox(view: View, x: int, z: int, depth: int, halfW: int, low: int, high: int, r: int, g: int, b: int):
    fade = fadeAt(z)
    yHigh = Config::CAMERA - high
    yLow = Config::CAMERA - low
    frontTop = projectY(view, yHigh, z)

    // depth is only worth drawing up close, and only as many slices as there are pixels to fill
    if z < Config::DEPTH_Z:
        backZ = z + depth
        backTop = projectY(view, yHigh, backZ)
        slices = Math::clamp((frontTop - backTop) / Config::SLICE_PIXELS, 1, Config::MAX_SLICES)

        // pass 1: the shaded sides, back to front
        setFogged(view, r / 2, g / 2, b / 2, fade)
        sz: mut = backZ

        for i in range(slices):
            left = projectX(view, x - halfW, sz)
            top = projectY(view, yHigh, sz)
            fillScreenRect(view.screen, left, top, projectX(view, x + halfW, sz) - left, projectY(view, yLow, sz) - top)
            sz = backZ - (i + 1) * depth / slices

        // pass 2: the top catches the light, one strip per slice.
        // Strips never overlap the sides of nearer slices, so the result matches drawing slice by slice
        setFogged(view, r + (255 - r) / 4, g + (255 - g) / 4, b + (255 - b) / 4, fade)
        sz = backZ
        top: mut = backTop

        for i in range(slices):
            next = backZ - (i + 1) * depth / slices
            nextTop = projectY(view, yHigh, next)
            h = projectY(view, yLow, sz) - top
            strip = Math::min(nextTop - top + 1, h)
            left = projectX(view, x - halfW, sz)
            fillScreenRect(view.screen, left, top, projectX(view, x + halfW, sz) - left, strip)
            sz = next
            top = nextTop

    left = projectX(view, x - halfW, z)
    w = projectX(view, x + halfW, z) - left
    h = projectY(view, yLow, z) - frontTop

    setFogged(view, r, g, b, fade)
    fillScreenRect(view.screen, left, frontTop, w, h)

// A flat rectangle facing the camera for details
func drawPanel(view: View, x: int, z: int, halfW: int, low: int, high: int, r: int, g: int, b: int):
    left = projectX(view, x - halfW, z)
    w = projectX(view, x + halfW, z) - left
    top = projectY(view, Config::CAMERA - high, z)
    h = projectY(view, Config::CAMERA - low, z) - top

    setFogged(view, r, g, b, fadeAt(z))
    fillScreenRect(view.screen, left, top, w, h)

// a dark patch on the road under something, so it looks grounded
func drawShadow(view: View, x: int, z: int, halfW: int, depth: int):
    left = projectX(view, x - halfW, z)
    top = projectY(view, Config::CAMERA, z + depth)

    setFogged(view, 4, 4, 8, fadeAt(z))
    fillScreenRect(view.screen, left, top, projectX(view, x + halfW, z) - left, projectY(view, Config::CAMERA, z) - top + 1)

func bottomOf(kind: int) -> int:
    if kind == Config::BAR:
        return 30    // between DUCK and STAND, so you have to duck
    if kind == Config::COIN:
        return 15
    return 0

func topOf(kind: int) -> int:
    if kind == Config::LOW:
        return 30
    if kind == Config::TALL:
        return 100
    if kind == Config::BAR:
        return 85
    return 45

func drawCell(view: View, column: int, z: int, kind: int, ticks: int):
    if kind == Config::EMPTY:
        return

    x = (column - 1) * 120
    detail = z < Config::DEPTH_Z

    if kind == Config::LOW:
        // a road barrier with hazard stripes and a blinking beacon
        drawShadow(view, x, z, 52, 66)
        drawBox(view, x, z, 60, 45, 0, 30, 255, 140, 30)

        if detail:
            // each diagonal stripe is three small steps
            for s in range(3):
                for k in range(3):
                    drawPanel(view, x - 35 + s * 30 + k * 5, z, 5, 3 + k * 8, 11 + k * 8, 35, 25, 20)

            if (ticks / 5 + column) % 2 == 0:
                drawPanel(view, x, z + 30, 5, 30, 37, 255, 245, 150)
            else:
                drawPanel(view, x, z + 30, 5, 30, 37, 130, 70, 20)

    else if kind == Config::TALL:
        // a shipping container: reflective band and ribs
        drawShadow(view, x, z, 48, 66)
        drawBox(view, x, z, 60, 40, 0, 100, 235, 50, 70)

        if detail:
            drawPanel(view, x, z, 40, 44, 50, 255, 225, 210)

            for s in range(3):
                drawPanel(view, x - 24 + s * 24, z, 2, 8, 92, 150, 25, 45)

    else if kind == Config::BAR:
        // an overhead gate on two poles, with a glowing underside
        drawShadow(view, x, z, 58, 66)
        drawPanel(view, x - 50, z + 30, 3, 0, 30, 110, 120, 130)
        drawPanel(view, x + 50, z + 30, 3, 0, 30, 110, 120, 130)
        drawBox(view, x, z, 60, 55, 30, 85, 50, 220, 200)

        if detail:
            drawPanel(view, x, z, 46, 42, 76, 25, 140, 130)
            drawPanel(view, x, z, 55, 30, 34, 200, 255, 250)

    else if kind == Config::COIN:
        // a thin coin that spins and bobs
        p = (ticks * 2 + column * 13) % 40
        spin = p if p < 20 else 40 - p
        halfW = 3 + spin * 11 / 20
        phase = (ticks + column * 7) % 24
        bob = (phase if phase < 12 else 24 - phase) / 2

        drawShadow(view, x, z, halfW + 4, 30)
        drawBox(view, x, z + 25, 10, halfW, 15 + bob, 45 + bob, 255, 215, 40)

        if detail and halfW > 7:
            drawPanel(view, x, z + 25, halfW * 3 / 5, 21 + bob, 39 + bob, 215, 160, 20)
            drawPanel(view, x - halfW / 3, z + 25, 2, 19 + bob, 41 + bob, 255, 250, 210)

// A sports car seen from behind
func drawPlayer(view: View, x: int, y: int, h: int, lean: int, ground: int, ticks: int):
    // underglow on whatever is below you, smaller when you are higher (helps judge jumps)
    glow = Math::clamp(30 - (y - ground) / 5, 12, 30)
    drawPanel(view, x, 200, glow, ground - 3, ground, 25, 60, 120)
    drawPanel(view, x, 200, glow / 2, ground - 2, ground, 90, 190, 255)

    beltline = y + h * 11 / 20
    wheelTop = y + h * 3 / 10
    bumperTop = y + h / 5

    // tyres with a hub, sticking out a little on each side
    drawBox(view, x - 24, 200, 60, 5, y, wheelTop, 22, 22, 28)
    drawBox(view, x + 24, 200, 60, 5, y, wheelTop, 22, 22, 28)
    drawPanel(view, x - 24, 199, 2, y + h / 10, bumperTop, 120, 125, 135)
    drawPanel(view, x + 24, 199, 2, y + h / 10, bumperTop, 120, 125, 135)

    // body with racing stripes and a bumper
    drawBox(view, x, 200, 60, 22, y + h / 10, beltline, 50, 120, 240)
    drawPanel(view, x - 5, 199, 2, bumperTop, beltline, 235, 240, 255)
    drawPanel(view, x + 5, 199, 2, bumperTop, beltline, 235, 240, 255)
    drawPanel(view, x, 199, 23, y + h / 10, bumperTop, 30, 34, 44)

    // cabin, set back a little (it leans into turns), with a glint on the rear window
    drawBox(view, x + lean, 210, 50, 16, beltline, y + h, 40, 100, 210)
    drawPanel(view, x + lean, 208, 12, beltline + 1, y + h - 2, 20, 32, 55)
    drawPanel(view, x + lean - 6, 207, 2, beltline + h / 8, y + h - 4, 110, 150, 200)

    // spoiler
    drawPanel(view, x - 14, 199, 2, beltline, beltline + h / 8, 25, 28, 36)
    drawPanel(view, x + 14, 199, 2, beltline, beltline + h / 8, 25, 28, 36)
    drawPanel(view, x, 198, 26, beltline + h / 8, beltline + h / 8 + 3, 30, 60, 140)

    // tail lights with a hot core, and the number plate
    drawPanel(view, x - 16, 198, 5, wheelTop, y + h * 2 / 5, 200, 20, 30)
    drawPanel(view, x + 16, 198, 5, wheelTop, y + h * 2 / 5, 200, 20, 30)
    drawPanel(view, x - 16, 197, 3, wheelTop + 1, y + h * 2 / 5 - 1, 255, 150, 140)
    drawPanel(view, x + 16, 197, 3, wheelTop + 1, y + h * 2 / 5 - 1, 255, 150, 140)
    drawPanel(view, x, 198, 6, bumperTop, wheelTop, 235, 235, 235)

    // exhaust with a flickering flame
    flicker = ticks % 3
    drawPanel(view, x - 12, 197, 2, y + h / 10, y + h / 10 + 3, 40, 40, 44)
    drawPanel(view, x - 12, 194, 1 + flicker, y + h / 10, y + h / 10 + 2 + flicker, 255, 160 + flicker * 30, 40)

func drawDisc(view: View, cx: int, cy: int, r: int, step: int):
    dy: mut = -r

    while dy < r:
        mid = dy + step / 2
        hw = isqrt(r * r - mid * mid)
        fillScreenRect(view.screen, cx - hw, cy + dy, hw * 2, step)
        dy += step

// one layer of city skyline on the horizon, with lit windows
func drawSkyline(view: View, seed: int, tallest: int, shift: int, color: int, windows: int):
    unit = view.width / 16
    setPacked(view.screen, color)

    for i in range(Config::BUILDINGS):
        bx = (i - 2) * unit - shift + hash(i + seed) % (unit / 2 + 1)
        bw = unit * (50 + hash(i + seed + 40) % 60) / 100
        bh = view.horizon * (6 + hash(i + seed + 80) % tallest) / 100
        fillScreenRect(view.screen, bx, view.horizon - bh, bw, bh)

    if windows < 0:
        return

    setPacked(view.screen, windows)
    size = Math::max(view.height / 300, 2)

    for i in range(Config::BUILDINGS):
        bx = (i - 2) * unit - shift + hash(i + seed) % (unit / 2 + 1)
        bw = unit * (50 + hash(i + seed + 40) % 60) / 100
        bh = view.horizon * (6 + hash(i + seed + 80) % tallest) / 100

        for j in range(hash(i * 7 + seed) % 4):
            wx = bx + 2 + hash(i * 13 + j * 29 + seed) % Math::max(bw - 6, 1)
            wy = view.horizon - bh + 3 + hash(i * 17 + j * 31 + seed) % Math::max(bh - 8, 1)
            fillScreenRect(view.screen, wx, wy, size, size)

// gradient sky, stars, a moon or sun, and the city on the horizon
func drawSky(view: View, colors: List<int>, ticks: int, parallax: int):
    base = view.theme * Config::SLOTS
    top = colors.get(base + Config::SKY_TOP)
    glow = colors.get(base + Config::SKY_GLOW)

    // the glow gathers near the horizon
    bands = 16

    for i in range(bands):
        y0 = view.horizon * i / bands
        y1 = view.horizon * (i + 1) / bands
        setPacked(view.screen, mixColor(top, glow, i * i * 100 / ((bands - 1) * (bands - 1))))
        fillScreenRect(view.screen, 0, y0, view.width, y1 - y0)

    // stars, a few of them twinkling
    scale = Math::max(view.height / 400, 1)

    for i in range(Config::STARS):
        sx = hash(i * 2) % 1000 * view.width / 1000
        sy = hash(i * 2 + 1) % 1000 * (view.horizon * 3 / 5) / 1000
        bright: mut = 110 + hash(i * 5) % 120
        size: mut = scale

        if (ticks / 4 + hash(i * 3)) % 23 == 0:
            bright = 255
            size = scale * 2

        setScreenColor(view.screen, bright, bright, Math::min(bright + 25, 255), 255)
        fillScreenRect(view.screen, sx - parallax / 16, sy, size, size)

    // moon (or sun) with a soft halo
    moon = colors.get(base + Config::MOON)
    r = view.height / 14
    mx = view.width * 7 / 10 - parallax / 8
    my = view.horizon * 2 / 5
    sky = mixColor(top, glow, 16)

    setPacked(view.screen, mixColor(sky, moon, 12))
    drawDisc(view, mx, my, r * 2, Math::max(r / 3, 2))
    setPacked(view.screen, mixColor(sky, moon, 28))
    drawDisc(view, mx, my, r * 3 / 2, Math::max(r / 4, 2))
    setPacked(view.screen, moon)
    drawDisc(view, mx, my, r, Math::max(r / 8, 2))
    setPacked(view.screen, mixColor(moon, sky, 18))
    fillScreenRect(view.screen, mx - r / 3, my - r / 4, r / 4, r / 5)
    fillScreenRect(view.screen, mx + r / 6, my + r / 5, r / 5, r / 6)

    // far city, then near city with windows
    skyline = colors.get(base + Config::SKYLINE)
    drawSkyline(view, 300, 24, parallax / 6, mixColor(skyline, glow, 45), -1)
    drawSkyline(view, 700, 16, parallax / 3, skyline, mixColor(rgb(255, 205, 110), skyline, 30))

    // city lights along the horizon
    setPacked(view.screen, mixColor(glow, rgb(255, 255, 255), 30))
    fillScreenRect(view.screen, 0, view.horizon - 2, view.width, 2)

// the ground in light and dark bands that scroll towards you, with red and white curbs.
// Each band is one rectangle for the shoulders, a few for the road, and thin slices for the curbs
func drawGround(view: View, scroll: int, colors: List<int>):
    base = view.theme * Config::SLOTS
    cf = Config::CAMERA * view.focal
    farRows = Math::max(view.height / 16, 1)
    farZ = cf / farRows
    yFar = view.horizon + farRows
    nearZ = cf / (view.height - view.horizon)

    // the strip by the horizon is lost in the fog
    farFade = fadeAt(farZ)
    setFoggedPacked(view, colors.get(base + Config::SHOULDER), farFade)
    fillScreenRect(view.screen, 0, view.horizon, view.width, farRows)
    setFoggedPacked(view, colors.get(base + Config::ROAD), farFade)

    for y in range(view.horizon, yFar, 3):
        offset = (y - view.horizon) * Config::ROAD_HALF / Config::CAMERA
        fillScreenRect(view.screen, view.center - offset, y, offset * 2, 3)

    zs: mut = nearZ - (nearZ + scroll) % Config::BAND

    while zs < farZ:
        yTop = Math::max(view.horizon + cf / (zs + Config::BAND), yFar)
        yBot = view.height if zs <= nearZ else view.horizon + cf / zs

        if yTop < yBot:
            stripe = (zs + scroll) / Config::BAND % 2
            fade = fadeAt(zs + Config::BAND / 2)

            setFoggedPacked(view, colors.get(base + Config::SHOULDER + stripe), fade)
            fillScreenRect(view.screen, 0, yTop, view.width, yBot - yTop)

            // road: taller slices are fine, the curbs hide the steps
            setFoggedPacked(view, colors.get(base + Config::ROAD + stripe), fade)
            y: mut = yTop

            while y < yBot:
                sliceH = Math::min(2 + (y - view.horizon) / 40, yBot - y)
                offset = (y + sliceH / 2 - view.horizon) * Config::ROAD_HALF / Config::CAMERA
                fillScreenRect(view.screen, view.center - offset, y, offset * 2, sliceH)
                y += sliceH

            if stripe == 0:
                setFogged(view, 235, 235, 240, fade)
            else:
                setFogged(view, 215, 40, 50, fade)

            y = yTop

            while y < yBot:
                below = y - view.horizon
                sliceH = Math::min(3 + below / 80, yBot - y)
                offset = (below + sliceH / 2) * Config::ROAD_HALF / Config::CAMERA
                w = 2 + below * 12 / Config::CAMERA

                fillScreenRect(view.screen, view.center - offset - w / 2, y, w, sliceH)
                fillScreenRect(view.screen, view.center + offset - w / 2, y, w, sliceH)
                y += sliceH

        zs += Config::BAND

// dashed lines between the lanes.
// Near dashes are walked one dash at a time, so the gaps cost nothing.
// Only the last few rows by the horizon, where dashes are under a pixel, are sampled row by row
func drawLaneLines(view: View, scroll: int):
    cf = Config::CAMERA * view.focal
    farRows = Math::max(view.height / 16, 1)
    farZ = cf / farRows
    yFar = view.horizon + farRows
    nearZ = cf / (view.height - view.horizon)

    zs: mut = nearZ - (nearZ + scroll) % Config::DASH_PERIOD

    while zs < farZ:
        yTop = Math::max(view.horizon + cf / (zs + Config::DASH_LEN), yFar)
        yBot = view.height if zs <= nearZ else view.horizon + cf / zs

        if yTop < yBot:
            setFogged(view, 215, 215, 200, fadeAt(zs + Config::DASH_LEN / 2))
            y: mut = yTop

            while y < yBot:
                sliceH = Math::min(Config::LANE_SLICE, yBot - y)
                below = y - view.horizon
                offset = below * 60 / Config::CAMERA
                w = 1 + below * 4 / Config::CAMERA

                fillScreenRect(view.screen, view.center - offset - w / 2, y, w, sliceH)
                fillScreenRect(view.screen, view.center + offset - w / 2, y, w, sliceH)
                y += sliceH

        zs += Config::DASH_PERIOD

    setFogged(view, 215, 215, 200, fadeAt(farZ))

    for y in range(view.horizon + 1, yFar, 2):
        below = y - view.horizon

        if (cf / below + scroll) % Config::DASH_PERIOD < Config::DASH_LEN:
            offset = below * 60 / Config::CAMERA
            w = 1 + below * 4 / Config::CAMERA

            fillScreenRect(view.screen, view.center - offset - w / 2, y, w, 2)
            fillScreenRect(view.screen, view.center + offset - w / 2, y, w, 2)

// street lamps on both sides, far to near
func drawPosts(view: View, scroll: int):
    farZ = Config::CAMERA * view.focal / Math::max(view.height / 16, 1)
    first = 150 + (Config::POST_PERIOD - (150 + scroll) % Config::POST_PERIOD) % Config::POST_PERIOD
    k: mut = (farZ - first) / Config::POST_PERIOD

    while k >= 0:
        z = first + k * Config::POST_PERIOD

        for side in range(2):
            out = side * 2 - 1    // -1 on the left, 1 on the right
            px = out * Config::POST_X

            drawPanel(view, px, z, 3, 0, 150, 70, 76, 92)
            drawPanel(view, px - out * 18, z, 18, 146, 151, 70, 76, 92)
            drawPanel(view, px - out * 36, z, 9, 134, 146, 150, 120, 60)
            drawPanel(view, px - out * 36, z, 6, 137, 146, 255, 240, 190)

        k--

// one random row. The safe lane is never TALL, so there is always a way through
func spawnRow(row: int, level: int, rng: Random, cells: List<int>):
    safe = rng.nextInt(299) % 3
    previous = (row + Config::ROWS - 1) % Config::ROWS

    for column in range(3):
        kind: mut = Config::EMPTY
        roll = rng.nextInt(299) % 10

        if column == safe:
            // obstacles in the safe lane are capped, so coins can still appear at high levels
            if roll < Math::min(1 + level / 2, Config::MAX_SAFE_DENSITY):
                kind = Config::LOW if rng.nextInt(299) % 2 == 0 else Config::BAR
            else if roll > 6:
                kind = Config::COIN
        else if roll < Math::min(Config::START_DENSITY + level / 2, Config::MAX_DENSITY):
            pick = rng.nextInt(299) % 4

            if pick == 0:
                kind = Config::LOW
            else if pick == 1:
                kind = Config::BAR
            else:
                kind = Config::TALL

        // two oranges back to back are really hard, so the second usually becomes a bar.
        // Past HARD_LEVEL they slip through more and more often
        if kind == Config::LOW and cells.get(previous * 3 + column) == Config::LOW:
            hard = Math::max(level - Config::HARD_LEVEL, 0)
            odds = Math::max(Config::DOUBLE_LOW - hard / 2, 2)

            if rng.nextInt(299) % odds != 0:
                kind = Config::BAR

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
    
    music = loadSound(Config::MUSIC_FILE)
    musicVoice = playSoundEx(music, Config::MUSIC_VOLUME, 0, true)

    // sky top, sky glow, fog, shoulder A, shoulder B, road A, road B, skyline, moon
    colors = init List<int>(Config::THEMES * Config::SLOTS)
    addTheme(colors, rgb(6, 8, 28), rgb(90, 60, 140), rgb(46, 40, 84), rgb(18, 24, 44), rgb(22, 30, 52), rgb(34, 34, 48), rgb(40, 40, 56), rgb(14, 12, 30), rgb(230, 230, 255))
    addTheme(colors, rgb(28, 6, 40), rgb(250, 120, 80), rgb(130, 62, 82), rgb(40, 16, 40), rgb(50, 20, 46), rgb(44, 30, 46), rgb(52, 36, 54), rgb(40, 10, 40), rgb(255, 200, 90))
    addTheme(colors, rgb(4, 22, 40), rgb(120, 200, 190), rgb(50, 110, 115), rgb(10, 40, 44), rgb(14, 50, 52), rgb(30, 40, 46), rgb(36, 48, 54), rgb(6, 30, 40), rgb(240, 255, 230))
    addTheme(colors, rgb(30, 2, 6), rgb(170, 30, 30), rgb(90, 20, 24), rgb(36, 10, 12), rgb(44, 12, 14), rgb(40, 22, 26), rgb(48, 26, 30), rgb(24, 4, 8), rgb(255, 120, 100))

    cells = init List<int>(Config::ROWS * 3)
    depths = init List<int>(Config::ROWS)

    for i in range(Config::ROWS * 3):
        cells.add(Config::EMPTY)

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
    unducked: mut = false    // jump cancelled the duck, until the duck key is released
    jumpUsed: mut = false    // that jump press can't also jump, until it is released
    fullscreen: mut = false
    prevF11: mut = false
    nextTick: mut = Time::nanos() + Config::TIME_PER_FRAME

    // the view is only rebuilt when the window size, the shake or the theme changes
    view: mut = createView(screen, width, height, 0, 0, colors.get(Config::FOG))
    viewShift: mut = 0

    // HUD text is only rebuilt when a number on it changes, not every frame
    hudScore: mut = ""
    hudLevel: mut = ""
    hudBanner: mut = ""
    shownScore: mut = -1
    shownBest: mut = -1
    shownCoins: mut = -1
    shownLevel: mut = -1
    shownSpeed: mut = -1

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

            // slide towards the chosen lane
            targetX = (lane - 1) * 120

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
                    dx = playerX - (column - 1) * 120
                    solid = kind == Config::LOW or kind == Config::TALL or kind == Config::BAR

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

            if not down:
                unducked = false

            if not jump:
                jumpUsed = false

            // jumping while ducked only stands you up
            if jump and down and not unducked and playerY == ground and not pinned:
                unducked = true
                jumpUsed = true

            ducking = down and not unducked

            if playerY == ground and jump and not jumpUsed and not pinned:
                jumpSpeed = Config::JUMP
            else if playerY > ground and ducking:
                jumpSpeed = -Config::JUMP

            playerY += jumpSpeed

            if playerY > ground:
                jumpSpeed -= 2
            else:
                playerY = ground
                jumpSpeed = 0

            playerH = Config::DUCK if ducking or pinned else Config::STAND

            // collisions and coins
            // clipping the back end of a box that is almost gone doesn't crash.
            // The first frame beside the ship always counts, so fast rows can't skip it
            solidHit = z > Config::PASSED_Z + Config::BACK_GRACE or z + speed > 260

            if beside:
                for column in range(3):
                    kind = cells.get(front * 3 + column)
                    dx = playerX - (column - 1) * 120
                    touching = dx > -64 and dx < 64 and playerY < topOf(kind) and playerY + playerH > bottomOf(kind)

                    if kind != Config::EMPTY and touching:
                        if kind == Config::COIN:
                            coins++
                            score += Config::COIN_VALUE + level * Config::COIN_PER_LEVEL
                            cells.set(front * 3 + column, Config::EMPTY)
                        else if solidHit:
                            alive = false
                            shake = 24
                            setVoiceVolume(musicVoice, Config::CRASH_VOLUME)

            if alive and not passed and depths.get(front) <= Config::PASSED_Z:
                passed = true
                rowsDone++
                score += 1 + level

                if rowsDone >= Config::LEVEL_ROWS + level * Config::LEVEL_GROWTH:
                    level++
                    rowsDone = 0
                    banner = 60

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
            unducked = false
            jumpUsed = false
            setVoiceVolume(musicVoice, Config::MUSIC_VOLUME)

        // the camera shakes after a crash
        if shake > 0:
            shake--

        shift = (shake if shake % 2 == 0 else -shake) * 2
        theme = 3 if not alive else level % 3
        resized = width != view.width or height != view.height

        if resized or shift != viewShift or theme != view.theme:
            view = createView(screen, width, height, shift, theme, colors.get(theme * Config::SLOTS + Config::FOG))
            viewShift = shift

        if resized or alive or shake > 0 or not still:
            still = not alive and shake == 0

            // sky and ground together cover the whole screen, so there is no need to clear it
            parallax = playerX / 4
            drawSky(view, colors, ticks, parallax)
            drawGround(view, scroll, colors)
            drawLaneLines(view, scroll)
            drawPosts(view, scroll)

            // far rows first
            for k in range(Config::ROWS - 1):
                i = (front + Config::ROWS - 1 - k) % Config::ROWS
                depth = depths.get(i)

                for column in range(3):
                    drawCell(view, column, depth, cells.get(i * 3 + column), ticks)

            // nearest row: boxes the player is level with go behind it, the rest in front
            near = depths.get(front)

            for column in range(3):
                kind = cells.get(front * 3 + column)

                if not (near < 200 and playerY < topOf(kind)):
                    drawCell(view, column, near, kind, ticks)

            lean = ((lane - 1) * 120 - playerX) / 10
            drawPlayer(view, playerX, playerY, playerH, lean, ground, ticks)

            if near < 200:
                for column in range(3):
                    kind = cells.get(front * 3 + column)

                    if playerY < topOf(kind):
                        drawCell(view, column, near, kind, ticks)

            if score != shownScore or best != shownBest or coins != shownCoins:
                hudScore = "SCORE: " + score + "   BEST: " + best + "   COINS: " + coins
                shownScore = score
                shownBest = best
                shownCoins = coins

            if level != shownLevel or speed != shownSpeed:
                hudLevel = "LEVEL: " + (level + 1) + "   SPEED: " + speed + "   COIN: +" + (Config::COIN_VALUE + level * Config::COIN_PER_LEVEL)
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

            // speed gauge, green when slow and red when fast
            gw = view.width / 4
            gx = view.width - gw - view.width / 40
            gy = view.height / 40
            gh = Math::max(view.height / 60, 6)
            t = speed * 100 / Config::MAX_SPEED

            setScreenColor(screen, 0, 0, 0, 255)
            fillScreenRect(screen, gx - 2, gy - 2, gw + 4, gh + 4)
            setScreenColor(screen, mix(80, 255, t), mix(220, 60, t), 60, 255)
            fillScreenRect(screen, gx, gy, gw * speed / Config::MAX_SPEED, gh)

            ty = view.horizon + view.height / 12

            if banner > 0 and alive:
                setScreenColor(screen, 0, 0, 0, 255)
                drawScreenText(screen, hudBanner, view.width / 2 - 33, ty + 2)
                setScreenColor(screen, 255, 230, 120, 255)
                drawScreenText(screen, hudBanner, view.width / 2 - 35, ty)

            if not alive:
                setScreenColor(screen, 20, 0, 4, 255)
                fillScreenRect(screen, view.width / 2 - 165, ty - 14, 330, 48)
                setScreenColor(screen, 255, 90, 90, 255)
                fillScreenRect(screen, view.width / 2 - 165, ty + 32, 330, 2)
                setScreenColor(screen, 255, 255, 255, 255)
                drawScreenText(screen, "CRASH! - press Enter to restart", view.width / 2 - 140, ty)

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
