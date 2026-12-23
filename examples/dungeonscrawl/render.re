using collections.list
using graphics

using level in self
using creatures in self
using game in self

global WINDOW_W: int = 1152   
global WINDOW_H: int = 530
global BASE: int = 24         
global HUD_H: int = 98        
global MIN_CELL: int = 12

struct View:
    width: int
    cell: int      
    left: int      
    top: int
    mapW: int
    mapH: int
    hudX: int
    hudY: int


impl View:
    init(screen: anyptr):
        this.width = getScreenWidth(screen)
        height = getScreenHeight(screen)

        cell: mut = this.width / WIDTH
        if (height - HUD_H) / HEIGHT < cell:
            cell = (height - HUD_H) / HEIGHT
        if cell < MIN_CELL:
            cell = MIN_CELL

        mapW = cell * WIDTH
        mapH = cell * HEIGHT
        left: mut = (this.width - mapW) / 2
        if left < 0:
            left = 0
        top: mut = (height - mapH - HUD_H) / 2
        if top < 0:
            top = 0
        hudX: mut = (this.width - WINDOW_W) / 2
        if hudX < 0:
            hudX = 0

        this.cell = cell
        this.left = left
        this.top = top
        this.mapW = mapW
        this.mapH = mapH
        this.hudX = hudX
        this.hudY = top + mapH

    func sz(n: int) -> int:
        return n * this.cell / BASE

    func sx(x: int) -> int:
        return this.left + x * this.cell

    func sy(y: int) -> int:
        return this.top + y * this.cell

func box(screen: anyptr, v: View, px: int, py: int, x: int, y: int, w: int, h: int):
    fillScreenRect(screen, px + v.sz(x), py + v.sz(y), v.sz(x + w) - v.sz(x), v.sz(y + h) - v.sz(y))

func disc(screen: anyptr, v: View, px: int, py: int, x: int, y: int, r: int):
    fillScreenCircle(screen, px + v.sz(x), py + v.sz(y), v.sz(r))

func tri(screen: anyptr, v: View, px: int, py: int, x1: int, y1: int, x2: int, y2: int, x3: int, y3: int):
    fillScreenTriangle(screen, px + v.sz(x1), py + v.sz(y1), px + v.sz(x2), py + v.sz(y2), px + v.sz(x3), py + v.sz(y3))

func stroke(screen: anyptr, v: View, px: int, py: int, x1: int, y1: int, x2: int, y2: int):
    drawScreenLine(screen, px + v.sz(x1), py + v.sz(y1), px + v.sz(x2), py + v.sz(y2))

func color(screen: anyptr, r: int, g: int, b: int):
    setScreenColor(screen, r, g, b, 255)


func drawRun(screen: anyptr, v: View, tile: int, lit: bool, x: int, y: int, count: int):
    size = v.cell
    px = v.sx(x)
    py = v.sy(y)
    width = count * size

    if tile == WALL:
        if lit:
            color(screen, 120, 92, 70)
        else:
            color(screen, 50, 46, 62)
        fillScreenRect(screen, px, py, width, size)

        if lit:
            color(screen, 80, 60, 46)
        else:
            color(screen, 34, 32, 44)
        drawScreenLine(screen, px, py + size / 2, px + width - 1, py + size / 2)
        drawScreenLine(screen, px, py + size - 1, px + width - 1, py + size - 1)
        for i in range(count):
            mid = px + i * size + size / 2
            drawScreenLine(screen, mid, py, mid, py + size / 2)
        return

    if lit:
        color(screen, 48, 42, 38)
    else:
        color(screen, 22, 22, 30)
    fillScreenRect(screen, px, py, width, size - 1)

    if tile == STAIRS:
        if lit:
            color(screen, 90, 220, 120)
        else:
            color(screen, 40, 100, 60)
        for n in range(count):
            for i in range(4):
                box(screen, v, px + n * size, py, 3 + i * 4, 4 + i * 4, 18 - i * 4, 3)


func drawMap(screen: anyptr, v: View, game: Game):
    for y in range(HEIGHT):
        start: mut = 0
        current: mut = 0

        for x in range(WIDTH + 1):
            state: mut = 0
            if x < WIDTH:
                index = y * WIDTH + x
                lit = game.level.canSee(game.hero.x, game.hero.y, x, y)
                if lit:
                    game.level.seen.set(index, true)
                if game.level.seen.get(index):
                    state = game.level.tileAt(x, y) * 2 + (2 if lit else 1)

            if state != current:
                if current != 0:
                    drawRun(screen, v, (current - 1) / 2, current % 2 == 0, start, y, x - start)
                start = x
                current = state

func drawLoot(screen: anyptr, v: View, kind: int, px: int, py: int):
    if kind == Loot.POTION:
        color(screen, 220, 60, 90)
        disc(screen, v, px, py, 12, 15, 6)
        color(screen, 210, 210, 220)
        box(screen, v, px, py, 10, 4, 4, 6)
    else if kind == Loot.GOLD:
        color(screen, 240, 195, 40)
        disc(screen, v, px, py, 9, 15, 5)
        disc(screen, v, px, py, 15, 11, 5)
    else if kind == Loot.SWORD:
        color(screen, 205, 215, 230)
        tri(screen, v, px, py, 12, 2, 9, 15, 15, 15)
        color(screen, 170, 120, 60)
        box(screen, v, px, py, 6, 15, 12, 3)
        box(screen, v, px, py, 10, 18, 4, 4)
    else:
        color(screen, 90, 140, 220)
        box(screen, v, px, py, 6, 4, 12, 9)
        tri(screen, v, px, py, 6, 13, 18, 13, 12, 21)

func drawHero(screen: anyptr, v: View, px: int, py: int):
    color(screen, 60, 170, 230)
    box(screen, v, px, py, 7, 11, 10, 10)
    color(screen, 240, 200, 160)
    disc(screen, v, px, py, 12, 7, 5)
    color(screen, 220, 225, 235)
    box(screen, v, px, py, 19, 3, 2, 14)


func body(screen: anyptr, m: Monster, r: int, g: int, b: int):
    if m.flash > 0:
        color(screen, 255, 255, 255)
    else:
        color(screen, r, g, b)

func eyes(screen: anyptr, v: View, px: int, py: int, x: int, y: int, r: int, g: int, b: int):
    color(screen, r, g, b)
    box(screen, v, px, py, x, y, 2, 2)
    box(screen, v, px, py, x + 5, y, 2, 2)

func drawStrange(screen: anyptr, v: View, m: Monster, px: int, py: int):
    if m.kind == Kind.BAT:
        body(screen, m, 140, 100, 170)
        tri(screen, v, px, py, 1, 6, 10, 11, 7, 16)
        tri(screen, v, px, py, 23, 6, 14, 11, 17, 16)
        disc(screen, v, px, py, 12, 12, 4)
    else if m.kind == Kind.SPIDER:
        body(screen, m, 120, 90, 120)
        stroke(screen, v, px, py, 2, 6, 22, 20)
        stroke(screen, v, px, py, 22, 6, 2, 20)
        stroke(screen, v, px, py, 1, 13, 23, 13)
        disc(screen, v, px, py, 12, 13, 6)
        eyes(screen, v, px, py, 9, 10, 255, 60, 60)
    else if m.kind == Kind.SKELETON:
        body(screen, m, 235, 235, 225)
        disc(screen, v, px, py, 12, 7, 5)
        box(screen, v, px, py, 11, 12, 2, 10)
        box(screen, v, px, py, 6, 13, 12, 2)
        box(screen, v, px, py, 7, 17, 10, 2)
        eyes(screen, v, px, py, 9, 6, 20, 20, 20)
    else if m.kind == Kind.SLIME or m.kind == Kind.SLIMELING:
        body(screen, m, 80, 210, 150)
        if m.kind == Kind.SLIME:
            disc(screen, v, px, py, 12, 14, 8)
            box(screen, v, px, py, 3, 17, 18, 5)
            eyes(screen, v, px, py, 9, 11, 20, 60, 40)
        else:
            disc(screen, v, px, py, 12, 17, 5)
            eyes(screen, v, px, py, 9, 15, 20, 60, 40)
    else if m.kind == Kind.BOMBER:
        body(screen, m, 75, 75, 85)
        disc(screen, v, px, py, 12, 14, 8)
        color(screen, 255, 150, 40)
        stroke(screen, v, px, py, 14, 7, 18, 2)
        disc(screen, v, px, py, 18, 3, 2)
        eyes(screen, v, px, py, 9, 12, 255, 90, 40)
    else if m.kind == Kind.SHAMAN:
        body(screen, m, 60, 160, 160)
        tri(screen, v, px, py, 12, 3, 5, 22, 19, 22)
        color(screen, 240, 220, 80)
        box(screen, v, px, py, 20, 6, 2, 16)
        disc(screen, v, px, py, 21, 5, 3)
        eyes(screen, v, px, py, 9, 11, 255, 255, 255)
    else if m.kind == Kind.WRAITH:
        body(screen, m, 150, 180, 230)
        disc(screen, v, px, py, 12, 9, 7)
        tri(screen, v, px, py, 5, 10, 8, 23, 12, 12)
        tri(screen, v, px, py, 9, 12, 13, 21, 16, 12)
        tri(screen, v, px, py, 13, 12, 19, 23, 19, 10)
        eyes(screen, v, px, py, 9, 7, 20, 20, 50)
    else if m.kind == Kind.MAGE:
        body(screen, m, 110, 80, 210)
        tri(screen, v, px, py, 12, 1, 6, 10, 18, 10)
        tri(screen, v, px, py, 12, 9, 5, 22, 19, 22)
        color(screen, 250, 120, 30)
        disc(screen, v, px, py, 20, 14, 3)
    else if m.kind == Kind.TROLL:
        body(screen, m, 90, 150, 110)
        disc(screen, v, px, py, 12, 7, 5)
        box(screen, v, px, py, 5, 10, 14, 11)
        box(screen, v, px, py, 2, 11, 3, 11)
        box(screen, v, px, py, 19, 11, 3, 11)
        eyes(screen, v, px, py, 9, 6, 255, 230, 60)
    else if m.kind == Kind.GOLEM:
        body(screen, m, 140, 130, 120)
        box(screen, v, px, py, 7, 2, 10, 7)
        box(screen, v, px, py, 3, 9, 18, 10)
        box(screen, v, px, py, 6, 19, 4, 4)
        box(screen, v, px, py, 14, 19, 4, 4)
        eyes(screen, v, px, py, 9, 4, 90, 220, 250)
    else:
        body(screen, m, 170, 30, 90)
        tri(screen, v, px, py, 4, 1, 10, 8, 6, 10)
        tri(screen, v, px, py, 20, 1, 14, 8, 18, 10)
        disc(screen, v, px, py, 12, 11, 6)
        box(screen, v, px, py, 8, 15, 8, 8)
        eyes(screen, v, px, py, 9, 9, 255, 230, 60)

func drawMonster(screen: anyptr, v: View, m: Monster, px: int, py: int):
    if m.kind == Kind.RAT:
        body(screen, m, 150, 135, 130)
        disc(screen, v, px, py, 11, 16, 5)
        disc(screen, v, px, py, 17, 14, 3)
        stroke(screen, v, px, py, 2, 12, 7, 16)
    else if m.kind == Kind.GOBLIN:
        body(screen, m, 110, 190, 70)
        disc(screen, v, px, py, 12, 11, 6)
        tri(screen, v, px, py, 2, 6, 8, 9, 7, 13)
        tri(screen, v, px, py, 22, 6, 16, 9, 17, 13)
        box(screen, v, px, py, 8, 16, 8, 6)
    else if m.kind == Kind.ARCHER:
        body(screen, m, 215, 210, 190)
        disc(screen, v, px, py, 9, 8, 5)
        box(screen, v, px, py, 7, 13, 5, 9)
        color(screen, 170, 120, 60)
        stroke(screen, v, px, py, 16, 4, 21, 12)
        stroke(screen, v, px, py, 21, 12, 16, 20)
        stroke(screen, v, px, py, 16, 4, 16, 20)
    else if m.kind == Kind.ORC:
        body(screen, m, 70, 130, 60)
        box(screen, v, px, py, 4, 6, 16, 16)
        color(screen, 240, 240, 220)
        tri(screen, v, px, py, 7, 18, 9, 13, 11, 18)
        tri(screen, v, px, py, 13, 18, 15, 13, 17, 18)
    else if m.kind == Kind.DRAGON:
        body(screen, m, 210, 50, 40)
        tri(screen, v, px, py, 0, 2, 10, 10, 2, 17)
        tri(screen, v, px, py, 23, 2, 14, 10, 22, 17)
        disc(screen, v, px, py, 12, 13, 8)

    else:
        drawStrange(screen, v, m, px, py)

    color(screen, 255, 230, 60)
    if m.kind == Kind.GOBLIN or m.kind == Kind.ORC or m.kind == Kind.DRAGON:
        box(screen, v, px, py, 9, 9, 2, 2)
        box(screen, v, px, py, 14, 9, 2, 2)

    
    if m.windup > 0:
        color(screen, 255, 50, 40)
        drawScreenRect(screen, px, py, v.cell, v.cell)
        drawScreenRect(screen, px + 1, py + 1, v.cell - 2, v.cell - 2)
        if m.kind == Kind.BOMBER:
            drawScreenRect(screen, px - v.cell, py - v.cell, v.cell * 3, v.cell * 3)

    if m.hp < m.maxHp:
        color(screen, 90, 20, 20)
        box(screen, v, px, py, 2, 0, 20, 3)
        color(screen, 240, 70, 60)
        fillScreenRect(screen, px + v.sz(2), py, v.sz(20) * m.hp / m.maxHp, v.sz(3))


func drawAim(screen: anyptr, v: View, game: Game, m: Monster):
    color(screen, 190, 60, 50)
    wide: mut = 0
    if m.kind == Kind.DRAGON and game.dragonRank() >= 2:
        wide = 1
    for lane in range(-wide, wide + 1):
        startX = m.x + lane * Math::abs(m.aimY)
        startY = m.y + lane * Math::abs(m.aimX)
        if game.isWall(startX, startY):
            continue
        for i in range(1, 10):
            x = startX + m.aimX * i
            y = startY + m.aimY * i
            if game.isWall(x, y):
                break
            box(screen, v, v.sx(x), v.sy(y), 11, 11, 3, 3)

func drawShot(screen: anyptr, v: View, s: Shot):
    px = v.sx(s.x) + v.sz(12)
    py = v.sy(s.y) + v.sz(12)
    if s.fire:
        color(screen, 250, 120, 30)
        fillScreenCircle(screen, px, py, v.sz(8))
        color(screen, 255, 225, 90)
        fillScreenCircle(screen, px, py, v.sz(4))
    else:
        color(screen, 235, 225, 200)
        drawScreenLine(screen, px - s.dx * v.sz(9), py - s.dy * v.sz(9), px + s.dx * v.sz(7), py + s.dy * v.sz(7))
        fillScreenCircle(screen, px + s.dx * v.sz(7), py + s.dy * v.sz(7), v.sz(2))


func drawSwing(screen: anyptr, v: View, game: Game):
    h = game.hero
    if h.attackWait < h.swingTime - 7:
        return
    color(screen, 235, 240, 255)
    cx = v.sx(h.x + h.faceX) + v.sz(12)
    cy = v.sy(h.y + h.faceY) + v.sz(12)
    wx = h.faceY if h.faceY >= 0 else -h.faceY
    wy = h.faceX if h.faceX >= 0 else -h.faceX
    reach = v.sz(30)
    tipX = cx + h.faceX * v.sz(6)
    tipY = cy + h.faceY * v.sz(6)
    drawScreenLine(screen, cx - wx * reach, cy - wy * reach, tipX, tipY)
    drawScreenLine(screen, tipX, tipY, cx + wx * reach, cy + wy * reach)

func drawReady(screen: anyptr, v: View, caption: str, wait: int, full: int, x: int):
    color(screen, 45, 45, 60)
    fillScreenRect(screen, v.hudX + x, v.hudY + 68, 90, 8)
    if wait == 0:
        color(screen, 90, 220, 120)
    else:
        color(screen, 120, 120, 140)
    
    filled: mut = full - wait
    if filled < 0:
        filled = 0
    fillScreenRect(screen, v.hudX + x, v.hudY + 68, 90 * filled / full, 8)
    color(screen, 190, 190, 200)
    drawScreenText(screen, caption, v.hudX + x, v.hudY + 82)

func drawHud(screen: anyptr, v: View, game: Game, botOn: bool):
    h = game.hero
    shownHp = h.hp if h.hp > 0 else 0
    x = v.hudX
    y = v.hudY

    color(screen, 90, 20, 30)
    fillScreenRect(screen, x + 16, y + 14, 200, 14)
    color(screen, 220, 60, 70)
    fillScreenRect(screen, x + 16, y + 14, 200 * shownHp / h.maxHp, 14)

    color(screen, 235, 235, 235)
    drawScreenText(screen, "HP " + shownHp + "/" + h.maxHp, x + 230, y + 14)
    drawScreenText(screen, "Floor " + game.depth + "    Dragons slain " + game.dragonsSlain + "    Level " + h.rank + "    Attack " + h.attack + "    Defense " + h.defense + "    Potions " + h.potions + "    Gold " + h.gold, x + 330, y + 14)

    color(screen, 250, 220, 120)
    drawScreenText(screen, game.message, x + 16, y + 42)

    drawReady(screen, v, "SWORD", h.attackWait, h.swingTime, 16)
    drawReady(screen, v, "DASH", h.dashWait, h.dashTime, 126)

    color(screen, 150, 150, 165)
    drawScreenText(screen, "WASD/arrows: move  Space: swing  Shift: dash  P: potion  Tab: pause  B: bot  R: restart  M: mute", x + 250, y + 72)

    if botOn:
        color(screen, 90, 220, 250)
        drawScreenText(screen, "BOT IS PLAYING", x + WINDOW_W - 140, y + 42)

func drawPopups(screen: anyptr, v: View, game: Game):
    for i in range(len(game.popups)):
        p = game.popups.get(i)
        if p.age >= 40:
            continue
        if p.onHero:
            color(screen, 255, 90, 90)
        else:
            color(screen, 255, 240, 150)
        drawScreenText(screen, intToStr(p.amount), v.sx(p.x) + v.sz(7), v.sy(p.y) - v.sz(p.age / 3))


func panel(screen: anyptr, v: View, w: int, h: int):
    x = v.left + v.mapW / 2 - w / 2
    y = v.top + v.mapH / 2 - h / 2
    color(screen, 8, 8, 14)
    fillScreenRect(screen, x, y, w, h)
    color(screen, 250, 220, 120)
    drawScreenRect(screen, x, y, w, h)

func line(screen: anyptr, v: View, text: str, offset: int):
    
    drawScreenText(screen, text, v.left + v.mapW / 2 - len(text) * 3, v.top + v.mapH / 2 + offset)

func drawTitle(screen: anyptr, best: int):
    v = init View(screen)
    color(screen, 10, 10, 16)
    clearScreen(screen)
    panel(screen, v, 520, 260)

    color(screen, 210, 50, 40)
    line(screen, v, "D U N G E O N", -96)
    color(screen, 235, 235, 235)
    line(screen, v, "Endless floors. A dragon every five. Keep moving.", -56)
    line(screen, v, "1: Easy      2: Normal      3: Hard", -6)
    color(screen, 250, 220, 120)
    line(screen, v, "Best score: " + best, 44)
    color(screen, 150, 150, 165)
    line(screen, v, "Press 1, 2 or 3 to start, Esc to quit", 84)
    presentScreen(screen)

func render(screen: anyptr, game: Game, botOn: bool, paused: bool, best: int, frameMs: int):
    v = init View(screen)
    color(screen, 10, 10, 16)
    clearScreen(screen)

    drawMap(screen, v, game)

    
    for i in range(len(game.items)):
        item = game.items.get(i)
        if not item.taken and game.level.canSee(game.hero.x, game.hero.y, item.x, item.y):
            drawLoot(screen, v, item.kind, v.sx(item.x), v.sy(item.y))

    for i in range(len(game.monsters)):
        m = game.monsters.get(i)
        if m.hp > 0 and game.level.canSee(game.hero.x, game.hero.y, m.x, m.y):
            if m.windup > 0 and (m.aimX != 0 or m.aimY != 0):
                drawAim(screen, v, game, m)
            drawMonster(screen, v, m, v.sx(m.x), v.sy(m.y))

    for i in range(len(game.shots)):
        s = game.shots.get(i)
        if s.alive and game.level.canSee(game.hero.x, game.hero.y, s.x, s.y):
            drawShot(screen, v, s)

    
    if game.hero.flash % 4 < 2:
        drawHero(screen, v, v.sx(game.hero.x), v.sy(game.hero.y))
    drawSwing(screen, v, game)
    drawHud(screen, v, game, botOn)
    color(screen, 150, 150, 165)
    drawScreenText(screen, "Draw " + frameMs + " ms", v.hudX + WINDOW_W - 140, v.hudY + 14 + 68)

    drawPopups(screen, v, game)

    if game.isOver():
        panel(screen, v, 420, 130)
        line(screen, v, "YOU DIED ON FLOOR " + game.depth, -40)
        line(screen, v, "Score " + game.score() + "    Best " + best, -8)
        line(screen, v, "R: play again    T: title screen", 28)
    else if game.choosing:
        panel(screen, v, 460, 170)
        line(screen, v, "Choose an upgrade", -60)
        line(screen, v, "1: Vitality  (+15 max HP, heal 25)", -24)
        line(screen, v, "2: Strength  (+3 attack)", 4)
        line(screen, v, "3: Agility   (faster, or +2 defense at max)", 32)
    else if paused:
        panel(screen, v, 300, 80)
        line(screen, v, "PAUSED", -18)
        line(screen, v, "Tab to continue", 10)

    presentScreen(screen)
