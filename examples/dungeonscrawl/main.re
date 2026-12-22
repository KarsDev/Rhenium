using graphics
using graphics.keys
using clock.time

using creatures in self
using game in self
using bot in self
using render in self
using scores in self


global BOT_REACTION: int = 6

func keyboardInput() -> Input:
    input = init Input(0, 0, false, false, false)

    if isKeyPressed(Keys::KEY_W) or isKeyPressed(Keys::KEY_UP):
        input.dy = -1
    else if isKeyPressed(Keys::KEY_S) or isKeyPressed(Keys::KEY_DOWN):
        input.dy = 1
    else if isKeyPressed(Keys::KEY_A) or isKeyPressed(Keys::KEY_LEFT):
        input.dx = -1
    else if isKeyPressed(Keys::KEY_D) or isKeyPressed(Keys::KEY_RIGHT):
        input.dx = 1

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
    return 0

func main() -> int:
    screen = createScreen(WINDOW_W, WINDOW_H, "Dungeon")

    best: mut = loadBest()
    difficulty: mut = 1
    game: mut = newGame(Time::millis(), difficulty)

    onTitle: mut = true
    paused: mut = false
    botOn: mut = false
    scored: mut = false
    botUsed: mut = false
    lastKey: mut = 0
    thought: mut = init Input(0, 0, false, false, false)
    ticks: mut = 0

    while isScreenRunning(screen):
        pollScreenEvents(screen)

        if isKeyPressed(Keys::KEY_ESCAPE):
            break

        
        key: mut = menuKey()
        if key == lastKey:
            key = 0
        lastKey = menuKey()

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
            else if key == 9:
                paused = not paused
            else if key == 66:
                botOn = not botOn
            else if game.choosing and key >= 49 and key <= 51:
                chooseUpgrade(game, key - 48)

        if start:
            game = newGame(Time::millis(), difficulty)
            onTitle = false
            paused = false
            scored = false
            botUsed = false

        if onTitle:
            drawTitle(screen, best)
            Time::sleep(16)
            continue

        ticks += 1
        if not paused:
            if botOn:
                botUsed = true
                
                if game.choosing and ticks % 60 == 0:
                    chooseUpgrade(game, botUpgrade(game))
                else if ticks % BOT_REACTION == 0 and not isOver(game):
                    thought = botInput(game)
                update(game, thought)
            else:
                input = keyboardInput()
                update(game, input)

        
        if isOver(game) and not scored:
            scored = true
            if not botUsed and score(game) > best:
                best = score(game)
                saveBest(best)

        render(screen, game, botOn, paused, best)
        Time::sleep(16)

    closeScreen(screen)
    return 0
