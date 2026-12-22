using collections.list
using random.random

using level in self
using creatures in self

global LAST_FLOOR: int = 5

struct Game:
    rng: Random
    hero: Hero
    level: mut Level
    monsters: mut List<Monster>
    shots: mut List<Shot>
    items: mut List<Item>
    dist: List<int>        
    frontier: List<int>
    depth: mut int
    message: mut str
    won: mut bool
    frame: mut int
    distFor: mut int       
    difficulty: int        
    choosing: mut bool     
    popups: mut List<Popup>
    kills: mut int

func abs(v: int) -> int:
    return v if v >= 0 else -v

func sign(v: int) -> int:
    if v > 0:
        return 1
    if v < 0:
        return -1
    return 0


func toughness(game: Game) -> int:
    values = [80, 120, 140]
    return values[game.difficulty]

func isWall(game: Game, x: int, y: int) -> bool:
    if x < 0 or y < 0 or x >= WIDTH or y >= HEIGHT:
        return true
    return tileAt(game.level, x, y) == WALL

func monsterAt(game: Game, x: int, y: int) -> int:
    for i in range(len(game.monsters)):
        m = game.monsters.get(i)
        if m.hp > 0 and m.x == x and m.y == y:
            return i
    return -1

func addMonster(game: Game, kind: int, x: int, y: int):
    if isWall(game, x, y) or monsterAt(game, x, y) != -1:
        return
    if x == game.hero.x and y == game.hero.y:
        return
    base = monsterHealth(kind) + (game.depth - 1) * monsterHealth(kind) / 6
    hp = base * toughness(game) / 100
    game.monsters.add(init Monster(kind, x, y, hp, hp, false, 30, 0, 0, 0, 0))


func updateDistances(game: Game):
    start = game.hero.y * WIDTH + game.hero.x
    if start == game.distFor:
        return
    game.distFor = start

    for i in range(WIDTH * HEIGHT):
        game.dist.set(i, 9999)

    offsets = [1, -1, WIDTH, -WIDTH]
    game.frontier.clear()
    game.frontier.add(start)
    game.dist.set(start, 0)
    head: mut = 0

    while head < len(game.frontier):
        cell = game.frontier.get(head)
        head++
        for d in range(4):
            next = cell + offsets[d]
            if game.level.tiles.get(next) != WALL and game.dist.get(next) == 9999:
                game.dist.set(next, game.dist.get(cell) + 1)
                game.frontier.add(next)

func descend(game: Game):
    game.depth += 1
    game.level = generateLevel(game.rng)
    game.monsters = init List<Monster>()
    game.shots = init List<Shot>()
    game.items = init List<Item>()
    game.popups = init List<Popup>()
    game.distFor = -1

    game.hero.x = game.level.roomX.get(0)
    game.hero.y = game.level.roomY.get(0)
    game.hero.safe = 60

    rooms = len(game.level.roomX)
    lastX = game.level.roomX.get(rooms - 1)
    lastY = game.level.roomY.get(rooms - 1)

    if game.depth == LAST_FLOOR:
        addMonster(game, Kind.DRAGON, lastX, lastY)
    else:
        setTile(game.level, lastX, lastY, STAIRS)

    for r in range(1, rooms):
        x = game.level.roomX.get(r)
        y = game.level.roomY.get(r)

        
        strongest: mut = Kind.GOBLIN
        if game.depth >= 2:
            strongest = Kind.ARCHER
        if game.depth >= 3:
            strongest = Kind.ORC

        addMonster(game, game.rng.nextInt(0, strongest), x + 1, y)
        if game.depth >= 2 or r % 2 == 0:
            addMonster(game, game.rng.nextInt(0, strongest), x, y + 1)
        if game.depth >= 3:
            addMonster(game, Kind.RAT, x - 1, y + 1)

        if game.rng.nextInt(0, 99) < 65:
            roll = game.rng.nextInt(0, 9)
            loot: mut = Loot.GOLD
            if roll < 3:
                loot = Loot.POTION
            else if roll == 4 or roll == 5:
                loot = Loot.SWORD
            else if roll == 6:
                loot = Loot.ARMOUR
            game.items.add(init Item(loot, x - 1, y, false))

func newGame(seed: long, difficulty: int) -> Game:
    hero = init Hero(0, 0, 40, 40, 6, 1, 2, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 20, 75)
    empty = init Level(init List<int>(), init List<bool>(), init List<int>(), init List<int>())

    dist = init List<int>(WIDTH * HEIGHT)
    for _ in range(WIDTH * HEIGHT):
        dist.add(9999)

    game = init Game(                         \
        init Random(seed),                    \
        hero,                                 \
        empty,                                \
        init List<Monster>(),                 \
        init List<Shot>(),                    \
        init List<Item>(),                    \
        dist,                                 \
        init List<int>(WIDTH * HEIGHT),       \
        0,                                    \
        "Slay the dragon on floor 5.",        \
        false,                                \
        0,                                    \
        -1,                                   \
        difficulty,                           \
        false,                                \
        init List<Popup>(),                   \
        0                                    
    )

    descend(game)
    return game

func isOver(game: Game) -> bool:
    return game.won or game.hero.hp <= 0

func hurtHero(game: Game, amount: int, source: str):
    if game.hero.safe > 0:
        return
    damage: mut = amount * toughness(game) / 100 - game.hero.defense
    if damage < 1:
        damage = 1
    game.hero.hp -= damage
    game.popups.add(init Popup(game.hero.x, game.hero.y, damage, true, 0))
    game.hero.flash = 10
    game.hero.safe = 18
    game.message = source + " for " + damage + "!"

func gainXp(game: Game, amount: int):
    game.hero.xp += amount
    while game.hero.xp >= game.hero.rank * 25:
        game.hero.xp -= game.hero.rank * 25
        game.hero.rank += 1
        game.hero.maxHp += 6
        game.hero.hp += 8
        if game.hero.hp > game.hero.maxHp:
            game.hero.hp = game.hero.maxHp
        game.hero.attack += 2
        game.message = "You reach level " + game.hero.rank + "!"

func strike(game: Game, x: int, y: int):
    index = monsterAt(game, x, y)
    if index == -1:
        return

    m = game.monsters.get(index)
    damage = game.hero.attack + game.rng.nextInt(0, 3)
    m.hp -= damage
    game.popups.add(init Popup(x, y, damage, false, 0))
    m.awake = true
    m.flash = 8
    game.monsters.set(index, m)

    if m.hp <= 0:
        game.kills += 1
        if m.kind == Kind.DRAGON:
            game.won = true
        gainXp(game, monsterXp(m.kind))


func swing(game: Game):
    if game.hero.attackWait > 0:
        return
    game.hero.attackWait = game.hero.swingTime

    fx = game.hero.faceX
    fy = game.hero.faceY
    x = game.hero.x + fx
    y = game.hero.y + fy

    strike(game, x, y)
    strike(game, x + abs(fy), y + abs(fx))
    strike(game, x - abs(fy), y - abs(fx))

func pickUp(game: Game):
    for i in range(len(game.items)):
        item = game.items.get(i)
        if item.taken or item.x != game.hero.x or item.y != game.hero.y:
            continue

        item.taken = true
        game.items.set(i, item)

        if item.kind == Loot.POTION:
            game.hero.potions += 1
            game.message = "You pick up a potion."
        else if item.kind == Loot.GOLD:
            amount = game.rng.nextInt(5, 15) * game.depth
            game.hero.gold += amount
            game.message = "You find " + amount + " gold."
        else if item.kind == Loot.SWORD:
            game.hero.attack += 2
            game.message = "A sharper sword! Attack +2."
        else:
            game.hero.defense += 1
            game.message = "Better armour! Defense +1."

func stepHero(game: Game, dx: int, dy: int) -> bool:
    x = game.hero.x + dx
    y = game.hero.y + dy
    if isWall(game, x, y) or monsterAt(game, x, y) != -1:
        return false

    game.hero.x = x
    game.hero.y = y
    pickUp(game)
    return true

func heroUpdate(game: Game, input: Input):
    if game.hero.moveWait > 0:
        game.hero.moveWait -= 1
    if game.hero.attackWait > 0:
        game.hero.attackWait -= 1
    if game.hero.dashWait > 0:
        game.hero.dashWait -= 1
    if game.hero.potionWait > 0:
        game.hero.potionWait -= 1
    if game.hero.safe > 0:
        game.hero.safe -= 1
    if game.hero.flash > 0:
        game.hero.flash -= 1

    if input.potion and game.hero.potions > 0 and game.hero.potionWait == 0 and game.hero.hp < game.hero.maxHp:
        game.hero.potions -= 1
        game.hero.potionWait = 120
        game.hero.hp += 14
        if game.hero.hp > game.hero.maxHp:
            game.hero.hp = game.hero.maxHp
        game.message = "You drink a potion."

    moving = input.dx != 0 or input.dy != 0
    if moving:
        game.hero.faceX = input.dx
        game.hero.faceY = input.dy

    
    if input.dash and game.hero.dashWait == 0:
        game.hero.dashWait = game.hero.dashTime
        game.hero.safe = 16
        for _ in range(3):
            if not stepHero(game, game.hero.faceX, game.hero.faceY):
                break
            if tileAt(game.level, game.hero.x, game.hero.y) == STAIRS:
                break
    else if moving and game.hero.moveWait == 0:
        if monsterAt(game, game.hero.x + input.dx, game.hero.y + input.dy) != -1:
            swing(game)
        else if stepHero(game, input.dx, input.dy):
            game.hero.moveWait = 9

    if input.attack:
        swing(game)

    if tileAt(game.level, game.hero.x, game.hero.y) == STAIRS:
        game.hero.hp += game.hero.maxHp / 10
        if game.hero.hp > game.hero.maxHp:
            game.hero.hp = game.hero.maxHp
        descend(game)
        game.message = "You go down to floor " + game.depth + "."
        game.choosing = true

func lineOfFire(game: Game, x: int, y: int) -> bool:
    hx = game.hero.x
    hy = game.hero.y
    if x != hx and y != hy:
        return false
    far = abs(hx - x) + abs(hy - y)
    if far > 9:
        return false

    sx = sign(hx - x)
    sy = sign(hy - y)
    for i in range(1, far):
        if isWall(game, x + sx * i, y + sy * i):
            return false
    return true

func canStep(game: Game, x: int, y: int) -> bool:
    if x == game.hero.x and y == game.hero.y:
        return false
    return not isWall(game, x, y) and monsterAt(game, x, y) == -1


func chase(game: Game, m: Monster):
    offX = [1, -1, 0, 0]
    offY = [0, 0, 1, -1]
    best: mut = game.dist.get(m.y * WIDTH + m.x)
    bx: mut = m.x
    by: mut = m.y

    for d in range(4):
        x = m.x + offX[d]
        y = m.y + offY[d]
        if canStep(game, x, y) and game.dist.get(y * WIDTH + x) < best:
            best = game.dist.get(y * WIDTH + x)
            bx = x
            by = y

    m.x = bx
    m.y = by

func release(game: Game, m: Monster):
    ranged = m.kind == Kind.ARCHER or m.kind == Kind.DRAGON
    if ranged and (m.aimX != 0 or m.aimY != 0):
        game.shots.add(init Shot(m.x, m.y, m.aimX, m.aimY, m.kind == Kind.DRAGON, 0, true))
    else if abs(game.hero.x - m.x) + abs(game.hero.y - m.y) == 1:
        hurtHero(game, monsterAttack(m.kind), "A monster hits you")

func monsterUpdate(game: Game, m: Monster):
    if m.flash > 0:
        m.flash -= 1

    if not m.awake:
        if canSee(game.level, m.x, m.y, game.hero.x, game.hero.y):
            m.awake = true
        return

    if m.windup > 0:
        m.windup -= 1
        if m.windup == 0:
            release(game, m)
            
            m.cooldown = monsterSpeed(m.kind) if m.kind != Kind.DRAGON or m.hp > m.maxHp / 2 else 12
        return

    if m.cooldown > 0:
        m.cooldown -= 1
        return

    far = abs(game.hero.x - m.x) + abs(game.hero.y - m.y)
    ranged = m.kind == Kind.ARCHER or m.kind == Kind.DRAGON

    if far == 1:
        m.aimX = 0
        m.aimY = 0
        m.windup = monsterWindup(m.kind)
    else if ranged and lineOfFire(game, m.x, m.y):
        m.aimX = sign(game.hero.x - m.x)
        m.aimY = sign(game.hero.y - m.y)
        m.windup = monsterWindup(m.kind)
    else:
        chase(game, m)
        m.cooldown = monsterSpeed(m.kind)

func shotsUpdate(game: Game):
    for i in range(len(game.shots)):
        s = game.shots.get(i)
        if not s.alive:
            continue

        if s.timer > 0:
            s.timer -= 1
        else:
            s.timer = 4
            s.x += s.dx
            s.y += s.dy
            if isWall(game, s.x, s.y):
                s.alive = false

        if s.alive and s.x == game.hero.x and s.y == game.hero.y:
            s.alive = false
            if s.fire:
                hurtHero(game, monsterAttack(Kind.DRAGON), "Dragon fire burns you")
            else:
                hurtHero(game, monsterAttack(Kind.ARCHER), "An arrow hits you")

        game.shots.set(i, s)

func chooseUpgrade(game: Game, choice: int):
    if not game.choosing or choice < 1 or choice > 3:
        return

    if choice == 1:
        game.hero.maxHp += 15
        game.hero.hp += 25
        if game.hero.hp > game.hero.maxHp:
            game.hero.hp = game.hero.maxHp
        game.message = "You feel tougher."
    else if choice == 2:
        game.hero.attack += 3
        game.message = "You feel stronger."
    else:
        game.hero.dashTime -= 12
        game.hero.swingTime -= 2
        game.message = "You feel quicker."

    game.choosing = false

func score(game: Game) -> int:
    points: mut = game.hero.gold + game.kills * 10 + game.depth * 50
    if game.won:
        points += 1000
    return points * toughness(game) / 100

func update(game: Game, input: Input):
    if isOver(game) or game.choosing:
        return

    game.frame += 1

    for i in range(len(game.popups)):
        p = game.popups.get(i)
        p.age += 1
        game.popups.set(i, p)

    count = len(game.popups)
    if count > 0:
        newest = game.popups.get(count - 1)
        if newest.age >= 40:
            game.popups.clear()

    heroUpdate(game, input)
    if isOver(game) or game.choosing:
        return

    updateDistances(game)

    for i in range(len(game.monsters)):
        m = game.monsters.get(i)
        if m.hp <= 0:
            continue

        monsterUpdate(game, m)
        game.monsters.set(i, m)
        
        if m.kind == Kind.DRAGON and m.awake and game.frame % 360 == 0:
            addMonster(game, Kind.RAT, m.x + 1, m.y)
            addMonster(game, Kind.RAT, m.x - 1, m.y)

    shotsUpdate(game)
