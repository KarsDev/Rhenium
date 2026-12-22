using collections.list
using random.random

global WIDTH: int = 48
global HEIGHT: int = 18
global SIGHT: int = 7

global WALL: int = 0
global FLOOR: int = 1
global STAIRS: int = 2

struct Level:
    tiles: List<int>
    seen: List<bool>      
    roomX: List<int>      
    roomY: List<int>

func tileAt(level: Level, x: int, y: int) -> int:
    return level.tiles.get(y * WIDTH + x)

func setTile(level: Level, x: int, y: int, tile: int):
    level.tiles.set(y * WIDTH + x, tile)

func overlaps(level: Level, x: int, y: int, w: int, h: int) -> bool:
    for j in range(y - 1, y + h + 1):
        for i in range(x - 1, x + w + 1):
            if tileAt(level, i, j) != WALL:
                return true
    return false


func connect(level: Level, x1: int, y1: int, x2: int, y2: int):
    x: mut = x1
    y: mut = y1
    while x != x2:
        x += 1 if x2 > x else -1
        setTile(level, x, y, FLOOR)
    while y != y2:
        y += 1 if y2 > y else -1
        setTile(level, x, y, FLOOR)

func generateLevel(rng: Random) -> Level:
    tiles = init List<int>(WIDTH * HEIGHT)
    seen = init List<bool>(WIDTH * HEIGHT)
    for _ in range(WIDTH * HEIGHT):
        tiles.add(WALL)
        seen.add(false)

    level = init Level(tiles, seen, init List<int>(), init List<int>())

    for attempt in range(200):
        if len(level.roomX) == 8:
            break

        w = rng.nextInt(4, 9)
        h = rng.nextInt(3, 5)
        x = rng.nextInt(1, WIDTH - w - 2)
        y = rng.nextInt(1, HEIGHT - h - 2)

        if overlaps(level, x, y, w, h):
            continue

        for j in range(y, y + h):
            for i in range(x, x + w):
                setTile(level, i, j, FLOOR)

        cx = x + w / 2
        cy = y + h / 2
        count = len(level.roomX)
        if count > 0:
            connect(level, level.roomX.get(count - 1), level.roomY.get(count - 1), cx, cy)

        level.roomX.add(cx)
        level.roomY.add(cy)

    return level


func canSee(level: Level, x1: int, y1: int, x2: int, y2: int) -> bool:
    dx = x2 - x1
    dy = y2 - y1
    ax = dx if dx >= 0 else -dx
    ay = dy if dy >= 0 else -dy
    steps = ax if ax > ay else ay

    if steps > SIGHT:
        return false

    for i in range(1, steps):
        x = x1 + (dx * i * 2 + (steps if dx >= 0 else -steps)) / (steps * 2)
        y = y1 + (dy * i * 2 + (steps if dy >= 0 else -steps)) / (steps * 2)
        if tileAt(level, x, y) == WALL:
            return false

    return true
