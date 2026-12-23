using collections.list
using random.random

using level in self
using creatures in self

global DRAGON_EVERY: int = 5
global MAX_MONSTERS: int = 90
global MIN_SWING: int = 8
global MIN_DASH: int = 27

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
    dragonsSlain: mut int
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
        this.message = "How deep can you go? A dragon waits on floor 5."
        this.dragonsSlain = 0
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
        return this.hero.hp <= 0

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

    func tier() -> int:
        return (this.depth - 1) / DRAGON_EVERY

    func dragonRank() -> int:
        rank: mut = this.depth / DRAGON_EVERY
        if rank < 1:
            rank = 1
        return rank

    func isDragonFloor() -> bool:
        return this.depth % DRAGON_EVERY == 0

    func alive(kind: int) -> int:
        count: mut = 0
        for i in range(len(this.monsters)):
            m = this.monsters.get(i)
            if m.hp > 0 and (kind == -1 or m.kind == kind):
                count++
        return count

    func monsterDamage(kind: int) -> int:
        return monsterAttack(kind) * (100 + (this.depth - 1) * 7) / 100

    func cooldownFor(kind: int) -> int:
        wait: mut = monsterSpeed(kind) - this.tier() * 2
        if wait < 6:
            wait = 6
        return wait

    func addMonster(kind: int, x: int, y: int):
        if this.alive(-1) >= MAX_MONSTERS and kind != Kind.DRAGON:
            return
        if this.isWall(x, y) or this.monsterAt(x, y) != -1:
            return
        if x == this.hero.x and y == this.hero.y:
            return
        base: mut = monsterHealth(kind) * (100 + (this.depth - 1) * 16 + this.tier() * 20) / 100
        if kind == Kind.DRAGON:
            base = monsterHealth(kind) + (this.dragonRank() - 1) * 200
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

        if this.isDragonFloor():
            dragons: mut = 1 + (this.dragonRank() - 1) / 2
            if dragons > 3:
                dragons = 3
            for i in range(dragons):
                r = rooms - 1 - i
                if r > 0:
                    this.addMonster(Kind.DRAGON, this.level.roomX.get(r), this.level.roomY.get(r))
        else:
            this.level.setTile(lastX, lastY, STAIRS)

        for r in range(1, rooms):
            x = this.level.roomX.get(r)
            y = this.level.roomY.get(r)

            pack: mut = 2 + this.depth / 2
            if pack > 10:
                pack = 10
            this.spawnPack(pack, x, y)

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

    func newcomer() -> int:
        for kind in range(KIND_COUNT):
            if kind != Kind.GOBLIN and monsterFloor(kind) == this.depth:
                return kind
        return -1

    func pickMonster() -> int:
        while true:
            kind = this.rng.nextInt(0, KIND_COUNT - 1)
            if monsterFloor(kind) > this.depth:
                continue
            if kind == Kind.RAT and this.tier() >= 1:
                continue
            if kind == Kind.GOBLIN and this.tier() >= 2:
                continue
            return kind
        return Kind.GOBLIN

    func spawnPack(count: int, cx: int, cy: int):
        placed: mut = 0
        for _ in range(count * 5):
            if placed == count:
                break
            x = cx + this.rng.nextInt(0, 6) - 3
            y = cy + this.rng.nextInt(0, 4) - 2
            if this.isWall(x, y) or this.monsterAt(x, y) != -1:
                continue
            if this.level.tileAt(x, y) == STAIRS:
                continue
            if Math::abs(x - this.hero.x) + Math::abs(y - this.hero.y) < 6:
                continue
            kind: mut = this.pickMonster()
            if placed == 0 and this.newcomer() != -1:
                kind = this.newcomer()
            this.addMonster(kind, x, y)
            placed++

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
        risen: mut = false
        if m.hp <= 0 and m.kind == Kind.SKELETON and not m.revived:
            m.revived = true
            m.hp = m.maxHp / 2
            m.windup = 0
            m.cooldown = 45
            risen = true
        kind = m.kind
        dead = m.hp <= 0
        this.emit(Sfx.HIT, x, y)
        this.popups.add(init Popup(x, y, damage, false))
        m.awake = true
        m.flash = 8
        this.monsters.set(index, m)

        if risen:
            this.message = "The skeleton pulls itself back together!"

        if dead:
            this.kills += 1
            this.emit(Sfx.KILL, x, y)
            this.gainXp(monsterXp(kind))
            if kind == Kind.DRAGON:
                this.slayDragon(x, y)
            if kind == Kind.SLIME:
                this.split(x, y)

    func split(x: int, y: int):
        offX = [0, 1, -1, 0, 0]
        offY = [0, 0, 0, 1, -1]
        placed: mut = 0
        for d in range(5):
            if placed == 2:
                break
            sx = x + offX[d]
            sy = y + offY[d]
            if not this.canStep(sx, sy):
                continue
            this.addMonster(Kind.SLIMELING, sx, sy)
            placed++

    func slayDragon(x: int, y: int):
        this.dragonsSlain += 1
        this.hero.potions += 2
        this.emit(Sfx.WIN, this.hero.x, this.hero.y)
        if this.alive(Kind.DRAGON) == 0:
            this.level.setTile(x, y, STAIRS)
            this.message = "The dragon is dead! The way down opens."
        else:
            this.message = "A dragon falls, but another still lives."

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
            if this.newcomer() != -1:
                this.message = "Floor " + this.depth + ". Something new stirs: the " + monsterName(this.newcomer()) + "."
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
        if m.kind == Kind.BOMBER:
            this.explode(m)
        else if isRanged(m.kind) and (m.aimX != 0 or m.aimY != 0):
            this.shots.add(init Shot(m.x, m.y, m.aimX, m.aimY, m.kind))
            if m.kind == Kind.DRAGON and this.dragonRank() >= 2:
                sideX = Math::abs(m.aimY)
                sideY = Math::abs(m.aimX)
                if not this.isWall(m.x + sideX, m.y + sideY):
                    this.shots.add(init Shot(m.x + sideX, m.y + sideY, m.aimX, m.aimY, m.kind))
                if not this.isWall(m.x - sideX, m.y - sideY):
                    this.shots.add(init Shot(m.x - sideX, m.y - sideY, m.aimX, m.aimY, m.kind))
            this.emit(Sfx.ARROW if m.kind == Kind.ARCHER else Sfx.FIRE, m.x, m.y)
        else if Math::abs(this.hero.x - m.x) + Math::abs(this.hero.y - m.y) == 1:
            this.hurtHero(this.monsterDamage(m.kind), "The " + monsterName(m.kind) + " hits you")

    func explode(m: Monster):
        if Math::abs(this.hero.x - m.x) <= 1 and Math::abs(this.hero.y - m.y) <= 1:
            this.hurtHero(this.monsterDamage(Kind.BOMBER), "The bomber explodes")
        this.emit(Sfx.FIRE, m.x, m.y)
        m.hp = 0

    func healAllies(x: int, y: int):
        for i in range(len(this.monsters)):
            ally = this.monsters.get(i)
            if ally.hp <= 0 or ally.hp >= ally.maxHp or ally.kind == Kind.DRAGON:
                continue
            far = Math::abs(ally.x - x) + Math::abs(ally.y - y)
            if far == 0 or far > 4:
                continue
            ally.hp += ally.maxHp / 5
            if ally.hp > ally.maxHp:
                ally.hp = ally.maxHp
            ally.flash = 6
            this.monsters.set(i, ally)

    func monsterUpdate(m: Monster):
        if m.flash > 0:
            m.flash -= 1

        if not m.awake:
            if this.level.canSee(m.x, m.y, this.hero.x, this.hero.y):
                m.awake = true
                if m.kind == Kind.DRAGON:
                    this.emit(Sfx.ROAR, m.x, m.y)
            return

        if m.kind == Kind.TROLL and m.hp < m.maxHp and this.frame % 30 == 0:
            m.hp += m.maxHp / 25 + 1
            if m.hp > m.maxHp:
                m.hp = m.maxHp
        if m.kind == Kind.SHAMAN and this.frame % 90 == 0:
            this.healAllies(m.x, m.y)

        if m.windup > 0:
            m.windup -= 1
            if m.windup == 0:
                this.release(m)

                m.cooldown = this.cooldownFor(m.kind) if m.kind != Kind.DRAGON or m.hp > m.maxHp / 2 else 12
            return

        if m.cooldown > 0:
            m.cooldown -= 1
            return

        far = Math::abs(this.hero.x - m.x) + Math::abs(this.hero.y - m.y)
        ranged = isRanged(m.kind)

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
            m.cooldown = this.cooldownFor(m.kind)

    func summon(m: Monster):
        rank = this.dragonRank()
        every: mut = 360 - (rank - 1) * 60
        if every < 150:
            every = 150
        if this.frame % every != 0:
            return

        helpers = [Kind.RAT, Kind.BAT, Kind.SKELETON, Kind.WRAITH, Kind.DEMON]
        step: mut = rank - 1
        if step > 4:
            step = 4
        kind = helpers[step]

        this.addMonster(kind, m.x + 1, m.y)
        this.addMonster(kind, m.x - 1, m.y)
        if rank >= 2:
            this.addMonster(kind, m.x, m.y + 1)
            this.addMonster(kind, m.x, m.y - 1)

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
                    this.hurtHero(this.monsterDamage(s.source), "The " + monsterName(s.source) + "'s fire burns you")
                else:
                    this.hurtHero(this.monsterDamage(Kind.ARCHER), "An arrow hits you")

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
        else if this.hero.swingTime > MIN_SWING or this.hero.dashTime > MIN_DASH:
            this.hero.dashTime -= 12
            if this.hero.dashTime < MIN_DASH:
                this.hero.dashTime = MIN_DASH
            this.hero.swingTime -= 2
            if this.hero.swingTime < MIN_SWING:
                this.hero.swingTime = MIN_SWING
            this.message = "You feel quicker."
        else:
            this.hero.defense += 2
            this.message = "You can't get any quicker. Defense +2."

        this.choosing = false
        this.emit(Sfx.UPGRADE, this.hero.x, this.hero.y)

    func score() -> int:
        points: mut = this.hero.gold + this.kills * 10 + this.depth * 50
        points += this.dragonsSlain * 1000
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

            if m.hp > 0 and m.kind == Kind.DRAGON and m.awake:
                this.summon(m)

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
