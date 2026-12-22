using collections.list
using graphics
using graphics.keys
using clock.time
using audio
using console

using creatures in self
using game in self
using bot in self
using render in self
using scores in self
using sounds in self


global BOT_REACTION: int = 6
global TICK: int = 16          
global MAX_STEPS: int = 5      


func keyboardInput(held: List<int>) -> Input:
    input = init Input()

    up = isKeyPressed(Keys::KEY_W) or isKeyPressed(Keys::KEY_UP)
    below = isKeyPressed(Keys::KEY_S) or isKeyPressed(Keys::KEY_DOWN)
    left = isKeyPressed(Keys::KEY_A) or isKeyPressed(Keys::KEY_LEFT)
    right = isKeyPressed(Keys::KEY_D) or isKeyPressed(Keys::KEY_RIGHT)
    down = [up, below, left, right]
    offX = [0, 0, -1, 1]
    offY = [-1, 1, 0, 0]

    newest: mut = 0
    for d in range(4):
        if not down[d]:
            held.set(d, 0)
        else if held.get(d) == 0:
            order = held.get(4) + 1
            held.set(4, order)
            held.set(d, order)

        if held.get(d) > newest:
            newest = held.get(d)
            input.dx = offX[d]
            input.dy = offY[d]

    input.attack = isKeyPressed(Keys::KEY_SPACE)
    input.dash = isKeyPressed(Keys::KEY_SHIFT)
    input.potion = isKeyPressed(Keys::KEY_P)
    return input


func menuKey() -> int:
    if isKeyPressed(Keys::KEY_1):
        return 49
    if isKeyPressed(Keys::KEY_2):
        return 50
    if isKeyPressed(Keys::KEY_3):
        return 51
    if isKeyPressed(Keys::KEY_TAB):
        return 9
    if isKeyPressed(Keys::KEY_B):
        return 66
    if isKeyPressed(Keys::KEY_R):
        return 82
    if isKeyPressed(Keys::KEY_T):
        return 84
    if isKeyPressed(Keys::KEY_M):
        return 77
    return 0

func main() -> int:
    Console::initConsole()
    Console::hide()
    
    screen = createScreen(WINDOW_W, WINDOW_H, "Dungeon")
    bank = init SoundBank()

    best: mut = loadBest()
    difficulty: mut = 1
    game: mut = newGame(Time::millis(), difficulty)

    onTitle: mut = true
    paused: mut = false
    botOn: mut = false
    scored: mut = false
    botUsed: mut = false
    lastKey: mut = 0
    thought: mut = init Input()
    ticks: mut = 0

    held = init List<int>(5)
    for _ in range(5):
        held.add(0)

    last: mut = Time::millis()
    owed: mut = 0      
    frameMs: mut = 0

    while isScreenRunning(screen):
        pollScreenEvents(screen)

        now = Time::millis()
        owed += cast<int>(now - last)
        last = now
        if owed > TICK * MAX_STEPS:
            owed = TICK * MAX_STEPS

        if isKeyPressed(Keys::KEY_ESCAPE):
            break

        
        key: mut = menuKey()
        if key == lastKey:
            key = 0
        lastKey = menuKey()

        if key == 77:
            bank.toggleMute()

        start: mut = false
        if onTitle:
            if key >= 49 and key <= 51:
                difficulty = key - 49
                start = true
        else:
            if key == 82:
                start = true
            else if key == 84:
                onTitle = true
                stopAllVoices()
            else if key == 9:
                paused = not paused
            else if key == 66:
                botOn = not botOn
            else if game.choosing and key >= 49 and key <= 51:
                game.chooseUpgrade(key - 48)

        if start:
            stopAllVoices()
            game = newGame(Time::millis(), difficulty)
            onTitle = false
            paused = false
            scored = false
            botUsed = false
            thought = init Input()
            ticks = 0

        if onTitle:
            drawTitle(screen, best)
            owed = 0
            Time::sleep(TICK)
            continue

        input = keyboardInput(held)

        
        while owed >= TICK:
            owed -= TICK
            ticks += 1
            if paused:
                continue

            if botOn:
                botUsed = true
                
                if game.choosing and ticks % 60 == 0:
                    game.chooseUpgrade(botUpgrade(game))
                else if ticks % BOT_REACTION == 0 and not game.isOver():
                    thought = botInput(game)
                game.update(thought)
            else:
                game.update(input)

        bank.playQueued(game)

        
        if game.isOver() and not scored:
            scored = true
            if not botUsed and game.score() > best:
                best = game.score()
                saveBest(best)

        drawStart = Time::millis()
        render(screen, game, botOn, paused, best, frameMs)
        frameMs = cast<int>(Time::millis() - drawStart)

        
        spent = cast<int>(Time::millis() - now)
        if spent < TICK:
            Time::sleep(TICK - spent)

    bank.free()
    shutdownAudio()
    closeScreen(screen)
    return 0
