using collections.list

using level in self
using creatures in self
using game in self


func threatened(game: Game, x: int, y: int) -> bool:
    for i in range(len(game.shots)):
        s = game.shots.get(i)
        if not s.alive:
            continue
        for step in range(0, 4):
            px = s.x + s.dx * step
            py = s.y + s.dy * step
            if isWall(game, px, py):
                break
            if px == x and py == y:
                return true
    return false

func wanted(game: Game, x: int, y: int) -> bool:
    if monsterAt(game, x, y) != -1:
        return true
    for i in range(len(game.items)):
        item = game.items.get(i)
        if not item.taken and item.x == x and item.y == y:
            return true
    return false


func route(game: Game) -> int:
    offsets = [1, -1, WIDTH, -WIDTH]
    first = init List<int>(WIDTH * HEIGHT)
    for _ in range(WIDTH * HEIGHT):
        first.add(-1)

    start = game.hero.y * WIDTH + game.hero.x
    queue = init List<int>(WIDTH * HEIGHT)
    queue.add(start)
    first.set(start, 4)
    head: mut = 0
    stairs: mut = -1
    found: mut = -1

    while head < len(queue) and found == -1:
        cell = queue.get(head)
        head++
        for d in range(4):
            next = cell + offsets[d]
            if game.level.tiles.get(next) == WALL or first.get(next) != -1:
                continue

            dir: mut = d
            if cell != start:
                dir = first.get(cell)
            first.set(next, dir)
            queue.add(next)

            if game.level.tiles.get(next) == STAIRS:
                stairs = dir
            if wanted(game, next % WIDTH, next / WIDTH):
                found = dir
                break

    delete first.items
    delete queue.items
    return found if found != -1 else stairs

func botUpgrade(game: Game) -> int:
    if game.hero.hp < game.hero.maxHp / 2:
        return 1
    return 2

func botInput(game: Game) -> Input:
    input = init Input(0, 0, false, false, false)
    offX = [1, -1, 0, 0]
    offY = [0, 0, 1, -1]
    h = game.hero

    input.potion = h.hp < h.maxHp / 2

    
    if threatened(game, h.x, h.y):
        for d in range(4):
            x = h.x + offX[d]
            y = h.y + offY[d]
            if canStep(game, x, y) and not threatened(game, x, y):
                input.dx = offX[d]
                input.dy = offY[d]
                return input

    
    for d in range(4):
        index = monsterAt(game, h.x + offX[d], h.y + offY[d])
        if index == -1:
            continue

        m = game.monsters.get(index)
        if m.windup > 0 and m.windup < 12 and h.attackWait > 0 and h.dashWait == 0:
            for e in range(4):
                if canStep(game, h.x + offX[e], h.y + offY[e]):
                    input.dx = offX[e]
                    input.dy = offY[e]
                    input.dash = true
                    return input

        if h.faceX == offX[d] and h.faceY == offY[d]:
            input.attack = true
        else:
            input.dx = offX[d]
            input.dy = offY[d]
        return input

    
    d = route(game)
    if d != -1:
        input.dx = offX[d]
        input.dy = offY[d]
    return input
