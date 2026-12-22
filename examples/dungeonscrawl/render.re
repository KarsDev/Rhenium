using collections.list
using graphics

using level in self
using creatures in self
using game in self

global CELL: int = 24
global WINDOW_W: int = 1152   
global MAP_H: int = 432       
global WINDOW_H: int = 530

func color(screen: anyptr, r: int, g: int, b: int):
    setScreenColor(screen, r, g, b, 255)

func drawTile(screen: anyptr, tile: int, px: int, py: int, lit: bool):
    if tile == WALL:
        if lit:
            color(screen, 120, 92, 70)
        else:
            color(screen, 50, 46, 62)
        fillScreenRect(screen, px, py, CELL, CELL)
        
        if lit:
            color(screen, 80, 60, 46)
        else:
            color(screen, 34, 32, 44)
        drawScreenLine(screen, px, py + CELL / 2, px + CELL - 1, py + CELL / 2)
        drawScreenLine(screen, px + CELL / 2, py, px + CELL / 2, py + CELL / 2)
        drawScreenLine(screen, px, py + CELL - 1, px + CELL - 1, py + CELL - 1)
        return

    if lit:
        color(screen, 48, 42, 38)
    else:
        color(screen, 22, 22, 30)
    fillScreenRect(screen, px, py, CELL - 1, CELL - 1)

    if tile == STAIRS:
        if lit:
            color(screen, 90, 220, 120)
        else:
            color(screen, 40, 100, 60)
        for i in range(4):
            fillScreenRect(screen, px + 3 + i * 4, py + 4 + i * 4, CELL - 6 - i * 4, 3)

func drawLoot(screen: anyptr, kind: int, px: int, py: int):
    if kind == Loot.POTION:
        color(screen, 220, 60, 90)
        fillScreenCircle(screen, px + 12, py + 15, 6)
        color(screen, 210, 210, 220)
        fillScreenRect(screen, px + 10, py + 4, 4, 6)
    else if kind == Loot.GOLD:
        color(screen, 240, 195, 40)
        fillScreenCircle(screen, px + 9, py + 15, 5)
        fillScreenCircle(screen, px + 15, py + 11, 5)
    else if kind == Loot.SWORD:
        color(screen, 205, 215, 230)
        fillScreenTriangle(screen, px + 12, py + 2, px + 9, py + 15, px + 15, py + 15)
        color(screen, 170, 120, 60)
        fillScreenRect(screen, px + 6, py + 15, 12, 3)
        fillScreenRect(screen, px + 10, py + 18, 4, 4)
    else:
        color(screen, 90, 140, 220)
        fillScreenRect(screen, px + 6, py + 4, 12, 9)
        fillScreenTriangle(screen, px + 6, py + 13, px + 18, py + 13, px + 12, py + 21)

func drawHero(screen: anyptr, px: int, py: int):
    color(screen, 60, 170, 230)
    fillScreenRect(screen, px + 7, py + 11, 10, 10)
    color(screen, 240, 200, 160)
    fillScreenCircle(screen, px + 12, py + 7, 5)
    color(screen, 220, 225, 235)
    fillScreenRect(screen, px + 19, py + 3, 2, 14)


func body(screen: anyptr, m: Monster, r: int, g: int, b: int):
    if m.flash > 0:
        color(screen, 255, 255, 255)
    else:
        color(screen, r, g, b)

func drawMonster(screen: anyptr, m: Monster, px: int, py: int):
    if m.kind == Kind.RAT:
        body(screen, m, 150, 135, 130)
        fillScreenCircle(screen, px + 11, py + 16, 5)
        fillScreenCircle(screen, px + 17, py + 14, 3)
        drawScreenLine(screen, px + 2, py + 12, px + 7, py + 16)
    else if m.kind == Kind.GOBLIN:
        body(screen, m, 110, 190, 70)
        fillScreenCircle(screen, px + 12, py + 11, 6)
        fillScreenTriangle(screen, px + 2, py + 6, px + 8, py + 9, px + 7, py + 13)
        fillScreenTriangle(screen, px + 22, py + 6, px + 16, py + 9, px + 17, py + 13)
        fillScreenRect(screen, px + 8, py + 16, 8, 6)
    else if m.kind == Kind.ARCHER:
        body(screen, m, 215, 210, 190)
        fillScreenCircle(screen, px + 9, py + 8, 5)
        fillScreenRect(screen, px + 7, py + 13, 5, 9)
        color(screen, 170, 120, 60)
        drawScreenLine(screen, px + 16, py + 4, px + 21, py + 12)
        drawScreenLine(screen, px + 21, py + 12, px + 16, py + 20)
        drawScreenLine(screen, px + 16, py + 4, px + 16, py + 20)
    else if m.kind == Kind.ORC:
        body(screen, m, 70, 130, 60)
        fillScreenRect(screen, px + 4, py + 6, 16, 16)
        color(screen, 240, 240, 220)
        fillScreenTriangle(screen, px + 7, py + 18, px + 9, py + 13, px + 11, py + 18)
        fillScreenTriangle(screen, px + 13, py + 18, px + 15, py + 13, px + 17, py + 18)
    else:
        body(screen, m, 210, 50, 40)
        fillScreenTriangle(screen, px, py + 2, px + 10, py + 10, px + 2, py + 17)
        fillScreenTriangle(screen, px + 23, py + 2, px + 14, py + 10, px + 22, py + 17)
        fillScreenCircle(screen, px + 12, py + 13, 8)

    color(screen, 255, 230, 60)
    if m.kind != Kind.RAT and m.kind != Kind.ARCHER:
        fillScreenRect(screen, px + 9, py + 9, 2, 2)
        fillScreenRect(screen, px + 14, py + 9, 2, 2)

    
    if m.windup > 0:
        color(screen, 255, 50, 40)
        drawScreenRect(screen, px, py, CELL, CELL)
        drawScreenRect(screen, px + 1, py + 1, CELL - 2, CELL - 2)

    if m.hp < m.maxHp:
        color(screen, 90, 20, 20)
        fillScreenRect(screen, px + 2, py, CELL - 4, 3)
        color(screen, 240, 70, 60)
        fillScreenRect(screen, px + 2, py, (CELL - 4) * m.hp / m.maxHp, 3)


func drawAim(screen: anyptr, game: Game, m: Monster):
    color(screen, 190, 60, 50)
    for i in range(1, 10):
        x = m.x + m.aimX * i
        y = m.y + m.aimY * i
        if isWall(game, x, y):
            break
        fillScreenRect(screen, x * CELL + 11, y * CELL + 11, 3, 3)

func drawShot(screen: anyptr, s: Shot):
    px = s.x * CELL + 12
    py = s.y * CELL + 12
    if s.fire:
        color(screen, 250, 120, 30)
        fillScreenCircle(screen, px, py, 8)
        color(screen, 255, 225, 90)
        fillScreenCircle(screen, px, py, 4)
    else:
        color(screen, 235, 225, 200)
        drawScreenLine(screen, px - s.dx * 9, py - s.dy * 9, px + s.dx * 7, py + s.dy * 7)
        fillScreenCircle(screen, px + s.dx * 7, py + s.dy * 7, 2)


func drawSwing(screen: anyptr, game: Game):
    h = game.hero
    if h.attackWait < h.swingTime - 7:
        return
    color(screen, 235, 240, 255)
    cx = (h.x + h.faceX) * CELL + 12
    cy = (h.y + h.faceY) * CELL + 12
    sx = h.faceY if h.faceY >= 0 else -h.faceY
    sy = h.faceX if h.faceX >= 0 else -h.faceX
    drawScreenLine(screen, cx - sx * 30, cy - sy * 30, cx + h.faceX * 6, cy + h.faceY * 6)
    drawScreenLine(screen, cx + h.faceX * 6, cy + h.faceY * 6, cx + sx * 30, cy + sy * 30)

func drawReady(screen: anyptr, caption: str, wait: int, full: int, x: int):
    color(screen, 45, 45, 60)
    fillScreenRect(screen, x, MAP_H + 68, 90, 8)
    if wait == 0:
        color(screen, 90, 220, 120)
    else:
        color(screen, 120, 120, 140)
    fillScreenRect(screen, x, MAP_H + 68, 90 * (full - wait) / full, 8)
    color(screen, 190, 190, 200)
    drawScreenText(screen, caption, x, MAP_H + 82)

func drawHud(screen: anyptr, game: Game, botOn: bool):
    h = game.hero
    shownHp = h.hp if h.hp > 0 else 0

    color(screen, 90, 20, 30)
    fillScreenRect(screen, 16, MAP_H + 14, 200, 14)
    color(screen, 220, 60, 70)
    fillScreenRect(screen, 16, MAP_H + 14, 200 * shownHp / h.maxHp, 14)

    color(screen, 235, 235, 235)
    drawScreenText(screen, "HP " + shownHp + "/" + h.maxHp, 230, MAP_H + 14)
    drawScreenText(screen, "Floor " + game.depth + "/" + LAST_FLOOR + "    Level " + h.rank + "    Attack " + h.attack + "    Defense " + h.defense + "    Potions " + h.potions + "    Gold " + h.gold, 330, MAP_H + 14)

    color(screen, 250, 220, 120)
    drawScreenText(screen, game.message, 16, MAP_H + 42)

    drawReady(screen, "SWORD", h.attackWait, h.swingTime, 16)
    drawReady(screen, "DASH", h.dashWait, h.dashTime, 126)

    color(screen, 150, 150, 165)
    drawScreenText(screen, "WASD/arrows: move   Space: swing   Shift: dash   P: potion   Tab: pause   B: bot   R: restart", 250, MAP_H + 72)

    if botOn:
        color(screen, 90, 220, 250)
        drawScreenText(screen, "BOT IS PLAYING", WINDOW_W - 140, MAP_H + 42)

func drawPopups(screen: anyptr, game: Game):
    for i in range(len(game.popups)):
        p = game.popups.get(i)
        if p.age >= 40:
            continue
        if p.onHero:
            color(screen, 255, 90, 90)
        else:
            color(screen, 255, 240, 150)
        drawScreenText(screen, intToStr(p.amount), p.x * CELL + 7, p.y * CELL - p.age / 3)


func panel(screen: anyptr, w: int, h: int):
    color(screen, 8, 8, 14)
    fillScreenRect(screen, WINDOW_W / 2 - w / 2, MAP_H / 2 - h / 2, w, h)
    color(screen, 250, 220, 120)
    drawScreenRect(screen, WINDOW_W / 2 - w / 2, MAP_H / 2 - h / 2, w, h)

func line(screen: anyptr, text: str, y: int):
    
    drawScreenText(screen, text, WINDOW_W / 2 - len(text) * 3, y)

func drawTitle(screen: anyptr, best: int):
    color(screen, 10, 10, 16)
    clearScreen(screen)
    panel(screen, 520, 260)

    color(screen, 210, 50, 40)
    line(screen, "D U N G E O N", 120)
    color(screen, 235, 235, 235)
    line(screen, "Five floors. One dragon. Keep moving.", 160)
    line(screen, "1: Easy      2: Normal      3: Hard", 210)
    color(screen, 250, 220, 120)
    line(screen, "Best score: " + best, 260)
    color(screen, 150, 150, 165)
    line(screen, "Press 1, 2 or 3 to start, Esc to quit", 300)
    presentScreen(screen)

func render(screen: anyptr, game: Game, botOn: bool, paused: bool, best: int):
    color(screen, 10, 10, 16)
    clearScreen(screen)

    for y in range(HEIGHT):
        for x in range(WIDTH):
            index = y * WIDTH + x
            lit = canSee(game.level, game.hero.x, game.hero.y, x, y)
            if lit:
                game.level.seen.set(index, true)
            if game.level.seen.get(index):
                drawTile(screen, tileAt(game.level, x, y), x * CELL, y * CELL, lit)

    
    for i in range(len(game.items)):
        item = game.items.get(i)
        if not item.taken and canSee(game.level, game.hero.x, game.hero.y, item.x, item.y):
            drawLoot(screen, item.kind, item.x * CELL, item.y * CELL)

    for i in range(len(game.monsters)):
        m = game.monsters.get(i)
        if m.hp > 0 and canSee(game.level, game.hero.x, game.hero.y, m.x, m.y):
            if m.windup > 0 and (m.aimX != 0 or m.aimY != 0):
                drawAim(screen, game, m)
            drawMonster(screen, m, m.x * CELL, m.y * CELL)

    for i in range(len(game.shots)):
        s = game.shots.get(i)
        if s.alive and canSee(game.level, game.hero.x, game.hero.y, s.x, s.y):
            drawShot(screen, s)

    
    if game.hero.flash % 4 < 2:
        drawHero(screen, game.hero.x * CELL, game.hero.y * CELL)
    drawSwing(screen, game)
    drawHud(screen, game, botOn)

    drawPopups(screen, game)

    if isOver(game):
        panel(screen, 420, 130)
        title: mut = "YOU DIED"
        if game.won:
            title = "THE DRAGON IS DEAD. YOU WIN!"
        line(screen, title, MAP_H / 2 - 40)
        line(screen, "Score " + score(game) + "    Best " + best, MAP_H / 2 - 8)
        line(screen, "R: play again    T: title screen", MAP_H / 2 + 28)
    else if game.choosing:
        panel(screen, 460, 170)
        line(screen, "Choose an upgrade", MAP_H / 2 - 60)
        line(screen, "1: Vitality  (+15 max HP, heal 25)", MAP_H / 2 - 24)
        line(screen, "2: Strength  (+3 attack)", MAP_H / 2 + 4)
        line(screen, "3: Agility   (faster dash and sword)", MAP_H / 2 + 32)
    else if paused:
        panel(screen, 300, 80)
        line(screen, "PAUSED", MAP_H / 2 - 18)
        line(screen, "Tab to continue", MAP_H / 2 + 10)

    presentScreen(screen)
