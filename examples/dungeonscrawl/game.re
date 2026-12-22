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
    sounds: List<SoundEvent>

func sign(v: int) -> int:
    if v > 0:
        return 1
    if v < 0:
        return -1
    return 0

impl Game:
    init(random: Random, hero: Hero, level: Level, dist: List<int>, difficulty: int):
        this.rng = random
        this.hero = hero
        this.level = level
        this.monsters = init List<Monster>()
        this.shots = init List<Shot>()
        this.items = init List<Item>()
        this.dist = dist
        this.frontier = init List<int>(WIDTH * HEIGHT)
        this.depth = 0
        this.message = "Slay the dragon on floor 5."
        this.won = false
        this.frame = 0
        this.distFor = -1
        this.difficulty = difficulty
        this.choosing = false
        this.popups = init List<Popup>()
        this.kills = 0
        this.sounds = init List<SoundEvent>()

    func emit(id: int, x: int, y: int):
        this.sounds.add(init SoundEvent(id, x, y))

    func isOver() -> bool:
        return this.won or this.hero.hp <= 0

    func toughness() -> int:
        values = [80, 120, 140]
        return values[this.difficulty]

    func isWall(x: int, y: int) -> bool:
        if x < 0 or y < 0 or x >= WIDTH or y >= HEIGHT:
            return true
        return this.level.tileAt(x, y) == WALL

    func monsterAt(x: int, y: int) -> int:
        for i in range(len(this.monsters)):
            m = this.monsters.get(i)
            if m.hp > 0 and m.x == x and m.y == y:
                return i
        return -1

    func addMonster(kind: int, x: int, y: int):
        if this.isWall(x, y) or this.monsterAt(x, y) != -1:
            return
        if x == this.hero.x and y == this.hero.y:
            return
        base = monsterHealth(kind) + (this.depth - 1) * monsterHealth(kind) / 6
        hp = base * this.toughness() / 100
        this.monsters.add(init Monster(kind, x, y, hp))

    func updateDistances():
        start = this.hero.y * WIDTH + this.hero.x
        if start == this.distFor:
            return
        this.distFor = start

        for i in range(WIDTH * HEIGHT):
            this.dist.set(i, 9999)

        offsets = [1, -1, WIDTH, -WIDTH]
        this.frontier.clear()
        this.frontier.add(start)
        this.dist.set(start, 0)
        head: mut = 0

        while head < len(this.frontier):
            cell = this.frontier.get(head)
            head++
            for d in range(4):
                next = cell + offsets[d]
                if this.level.tiles.get(next) != WALL and this.dist.get(next) == 9999:
                    this.dist.set(next, this.dist.get(cell) + 1)
                    this.frontier.add(next)

    func descend():
        this.depth += 1
        this.level = generateLevel(this.rng)
        this.monsters = init List<Monster>()
        this.shots = init List<Shot>()
        this.items = init List<Item>()
        this.popups = init List<Popup>()
        this.distFor = -1

        this.hero.x = this.level.roomX.get(0)
        this.hero.y = this.level.roomY.get(0)
        this.hero.safe = 60

        rooms = len(this.level.roomX)
        lastX = this.level.roomX.get(rooms - 1)
        lastY = this.level.roomY.get(rooms - 1)

        if this.depth == LAST_FLOOR:
            this.addMonster(Kind.DRAGON, lastX, lastY)
        else:
            this.level.setTile(lastX, lastY, STAIRS)

        for r in range(1, rooms):
            x = this.level.roomX.get(r)
            y = this.level.roomY.get(r)

            
            strongest: mut = Kind.GOBLIN
            if this.depth >= 2:
                strongest = Kind.ARCHER
            if this.depth >= 3:
                strongest = Kind.ORC

            this.addMonster(this.rng.nextInt(0, strongest), x + 1, y)
            if this.depth >= 2 or r % 2 == 0:
                this.addMonster(this.rng.nextInt(0, strongest), x, y + 1)
            if this.depth >= 3:
                this.addMonster(Kind.RAT, x - 1, y + 1)

            if this.rng.nextInt(0, 99) < 65:
                roll = this.rng.nextInt(0, 9)
                loot: mut = Loot.GOLD
                if roll < 3:
                    loot = Loot.POTION
                else if roll == 4 or roll == 5:
                    loot = Loot.SWORD
                else if roll == 6:
                    loot = Loot.ARMOUR
                this.items.add(init Item(loot, x - 1, y))

    func hurtHero(amount: int, source: str):
        if this.hero.safe > 0:
            return
        damage: mut = amount * this.toughness() / 100 - this.hero.defense
        if damage < 1:
            damage = 1
        this.hero.hp -= damage
        this.popups.add(init Popup(this.hero.x, this.hero.y, damage, true))
        this.hero.flash = 10
        this.hero.safe = 18
        this.emit(Sfx.DIE if this.hero.hp <= 0 else Sfx.HURT, this.hero.x, this.hero.y)
        this.message = source + " for " + damage + "!"

    func gainXp(amount: int):
        this.hero.xp += amount
        while this.hero.xp >= this.hero.rank * 25:
            this.hero.xp -= this.hero.rank * 25
            this.hero.rank += 1
            this.hero.maxHp += 6
            this.hero.hp += 8
            if this.hero.hp > this.hero.maxHp:
                this.hero.hp = this.hero.maxHp
            this.hero.attack += 2
            this.message = "You reach level " + this.hero.rank + "!"
            this.emit(Sfx.LEVELUP, this.hero.x, this.hero.y)

    func strike(x: int, y: int):
        index = this.monsterAt(x, y)
        if index == -1:
            return

        m = this.monsters.get(index)
        damage = this.hero.attack + this.rng.nextInt(0, 3)
        m.hp -= damage
        this.emit(Sfx.HIT, x, y)
        this.popups.add(init Popup(x, y, damage, false))
        m.awake = true
        m.flash = 8
        this.monsters.set(index, m)

        if m.hp <= 0:
            this.kills += 1
            this.emit(Sfx.KILL, x, y)
            if m.kind == Kind.DRAGON:
                this.won = true
                this.emit(Sfx.WIN, this.hero.x, this.hero.y)
            this.gainXp(monsterXp(m.kind))

    func swing():
        if this.hero.attackWait > 0:
            return
        this.hero.attackWait = this.hero.swingTime
        this.emit(Sfx.SWING, this.hero.x, this.hero.y)

        fx = this.hero.faceX
        fy = this.hero.faceY
        x = this.hero.x + fx
        y = this.hero.y + fy

        this.strike(x, y)
        this.strike(x + Math::abs(fy), y + Math::abs(fx))
        this.strike(x - Math::abs(fy), y - Math::abs(fx))

    func pickUp():
        for i in range(len(this.items)):
            item = this.items.get(i)
            if item.taken or item.x != this.hero.x or item.y != this.hero.y:
                continue

            item.taken = true
            this.items.set(i, item)
            this.emit(Sfx.GOLD if item.kind == Loot.GOLD else Sfx.PICKUP, this.hero.x, this.hero.y)

            if item.kind == Loot.POTION:
                this.hero.potions += 1
                this.message = "You pick up a potion."
            else if item.kind == Loot.GOLD:
                amount = this.rng.nextInt(5, 15) * this.depth
                this.hero.gold += amount
                this.message = "You find " + amount + " gold."
            else if item.kind == Loot.SWORD:
                this.hero.attack += 2
                this.message = "A sharper sword! Attack +2."
            else:
                this.hero.defense += 1
                this.message = "Better armour! Defense +1."

    func stepHero(dx: int, dy: int) -> bool:
        x = this.hero.x + dx
        y = this.hero.y + dy
        if this.isWall(x, y) or this.monsterAt(x, y) != -1:
            return false

        this.hero.x = x
        this.hero.y = y
        this.pickUp()
        return true

    func heroUpdate(input: Input):
        if this.hero.moveWait > 0:
            this.hero.moveWait -= 1
        if this.hero.attackWait > 0:
            this.hero.attackWait -= 1
        if this.hero.dashWait > 0:
            this.hero.dashWait -= 1
        if this.hero.potionWait > 0:
            this.hero.potionWait -= 1
        if this.hero.safe > 0:
            this.hero.safe -= 1
        if this.hero.flash > 0:
            this.hero.flash -= 1

        if input.potion and this.hero.potions > 0 and this.hero.potionWait == 0 and this.hero.hp < this.hero.maxHp:
            this.hero.potions -= 1
            this.hero.potionWait = 120
            this.hero.hp += 14
            if this.hero.hp > this.hero.maxHp:
                this.hero.hp = this.hero.maxHp
            this.message = "You drink a potion."
            this.emit(Sfx.DRINK, this.hero.x, this.hero.y)

        moving = input.dx != 0 or input.dy != 0
        if moving:
            this.hero.faceX = input.dx
            this.hero.faceY = input.dy


        if input.dash and this.hero.dashWait == 0:
            this.hero.dashWait = this.hero.dashTime
            this.hero.safe = 16
            this.emit(Sfx.DASH, this.hero.x, this.hero.y)
            for _ in range(3):
                if not this.stepHero(this.hero.faceX, this.hero.faceY):
                    break
                if this.level.tileAt(this.hero.x, this.hero.y) == STAIRS:
                    break
        else if moving and this.hero.moveWait == 0:
            if this.monsterAt(this.hero.x + input.dx, this.hero.y + input.dy) != -1:
                this.swing()
            else if this.stepHero(input.dx, input.dy):
                this.hero.moveWait = 9

        if input.attack:
            this.swing()

        if this.level.tileAt(this.hero.x, this.hero.y) == STAIRS:
            this.hero.hp += this.hero.maxHp / 10
            if this.hero.hp > this.hero.maxHp:
                this.hero.hp = this.hero.maxHp
            this.descend()
            this.emit(Sfx.STAIRS, this.hero.x, this.hero.y)
            this.message = "You go down to floor " + this.depth + "."
            this.choosing = true

    func lineOfFire(x: int, y: int) -> bool:
        hx = this.hero.x
        hy = this.hero.y
        if x != hx and y != hy:
            return false
        far = Math::abs(hx - x) + Math::abs(hy - y)
        if far > 9:
            return false

        sx = sign(hx - x)
        sy = sign(hy - y)
        for i in range(1, far):
            if this.isWall(x + sx * i, y + sy * i):
                return false
        return true

    func canStep(x: int, y: int) -> bool:
        if x == this.hero.x and y == this.hero.y:
            return false
        return not this.isWall(x, y) and this.monsterAt(x, y) == -1

    func chase(m: Monster):
        offX = [1, -1, 0, 0]
        offY = [0, 0, 1, -1]
        best: mut = this.dist.get(m.y * WIDTH + m.x)
        bx: mut = m.x
        by: mut = m.y

        for d in range(4):
            x = m.x + offX[d]
            y = m.y + offY[d]
            if this.canStep(x, y) and this.dist.get(y * WIDTH + x) < best:
                best = this.dist.get(y * WIDTH + x)
                bx = x
                by = y

        m.x = bx
        m.y = by

    func release(m: Monster):
        ranged = m.kind == Kind.ARCHER or m.kind == Kind.DRAGON
        if ranged and (m.aimX != 0 or m.aimY != 0):
            this.shots.add(init Shot(m.x, m.y, m.aimX, m.aimY, m.kind == Kind.DRAGON))
            this.emit(Sfx.FIRE if m.kind == Kind.DRAGON else Sfx.ARROW, m.x, m.y)
        else if Math::abs(this.hero.x - m.x) + Math::abs(this.hero.y - m.y) == 1:
            this.hurtHero(monsterAttack(m.kind), "A monster hits you")

    func monsterUpdate(m: Monster):
        if m.flash > 0:
            m.flash -= 1

        if not m.awake:
            if this.level.canSee(m.x, m.y, this.hero.x, this.hero.y):
                m.awake = true
                if m.kind == Kind.DRAGON:
                    this.emit(Sfx.ROAR, m.x, m.y)
            return

        if m.windup > 0:
            m.windup -= 1
            if m.windup == 0:
                this.release(m)

                m.cooldown = monsterSpeed(m.kind) if m.kind != Kind.DRAGON or m.hp > m.maxHp / 2 else 12
            return

        if m.cooldown > 0:
            m.cooldown -= 1
            return

        far = Math::abs(this.hero.x - m.x) + Math::abs(this.hero.y - m.y)
        ranged = m.kind == Kind.ARCHER or m.kind == Kind.DRAGON

        if far == 1:
            m.aimX = 0
            m.aimY = 0
            m.windup = monsterWindup(m.kind)
        else if ranged and this.lineOfFire(m.x, m.y):
            m.aimX = sign(this.hero.x - m.x)
            m.aimY = sign(this.hero.y - m.y)
            m.windup = monsterWindup(m.kind)
        else:
            this.chase(m)
            m.cooldown = monsterSpeed(m.kind)

    func shotsUpdate():
        for i in range(len(this.shots)):
            s = this.shots.get(i)
            if not s.alive:
                continue

            if s.timer > 0:
                s.timer -= 1
            else:
                s.timer = 4
                s.x += s.dx
                s.y += s.dy
                if this.isWall(s.x, s.y):
                    s.alive = false

            if s.alive and s.x == this.hero.x and s.y == this.hero.y:
                s.alive = false
                if s.fire:
                    this.hurtHero(monsterAttack(Kind.DRAGON), "Dragon fire burns you")
                else:
                    this.hurtHero(monsterAttack(Kind.ARCHER), "An arrow hits you")

            this.shots.set(i, s)

    func chooseUpgrade(choice: int):
        if not this.choosing or choice < 1 or choice > 3:
            return

        if choice == 1:
            this.hero.maxHp += 15
            this.hero.hp += 25
            if this.hero.hp > this.hero.maxHp:
                this.hero.hp = this.hero.maxHp
            this.message = "You feel tougher."
        else if choice == 2:
            this.hero.attack += 3
            this.message = "You feel stronger."
        else:
            this.hero.dashTime -= 12
            this.hero.swingTime -= 2
            this.message = "You feel quicker."

        this.choosing = false
        this.emit(Sfx.UPGRADE, this.hero.x, this.hero.y)

    func score() -> int:
        points: mut = this.hero.gold + this.kills * 10 + this.depth * 50
        if this.won:
            points += 1000
        return points * this.toughness() / 100

    func update(input: Input):
        if this.isOver() or this.choosing:
            return

        this.frame += 1

        for i in range(len(this.popups)):
            p = this.popups.get(i)
            p.age += 1
            this.popups.set(i, p)

        count = len(this.popups)
        if count > 0:
            newest = this.popups.get(count - 1)
            if newest.age >= 40:
                this.popups.clear()

        this.heroUpdate(input)
        if this.isOver() or this.choosing:
            return

        this.updateDistances()

        for i in range(len(this.monsters)):
            m = this.monsters.get(i)
            if m.hp <= 0:
                continue

            this.monsterUpdate(m)
            this.monsters.set(i, m)

            if m.kind == Kind.DRAGON and m.awake and this.frame % 360 == 0:
                this.addMonster(Kind.RAT, m.x + 1, m.y)
                this.addMonster(Kind.RAT, m.x - 1, m.y)

        this.shotsUpdate()

func newGame(seed: long, difficulty: int) -> Game:
    hero = init Hero()
    empty = init Level()

    dist = init List<int>(WIDTH * HEIGHT)
    for _ in range(WIDTH * HEIGHT):
        dist.add(9999)

    game = init Game(init Random(seed), hero, empty, dist, difficulty)

    game.descend()
    return game
