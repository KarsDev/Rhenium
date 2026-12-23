using creatures in self
using game in self
using bot in self

func simulate(difficulty: int):
    deaths: mut = 0
    alive: mut = 0
    floors: mut = 0
    deepest: mut = 0
    dragons: mut = 0
    for seed in range(1, 101):
        g = newGame(cast<long>(seed), difficulty)
        for t in range(72000):
            if g.isOver():
                break
            if g.choosing:
                g.chooseUpgrade(botUpgrade(g))
            input = botInput(g)
            g.update(input)
        floors += g.depth
        dragons += g.dragonsSlain
        if g.depth > deepest:
            deepest = g.depth
        if g.isOver():
            deaths++
        else:
            alive++
    println("difficulty " + difficulty + ": deaths " + deaths + " still alive " + alive + " avgfloor*100 " + floors + " deepest " + deepest + " dragons slain " + dragons)

func main() -> int:
    for difficulty in range(3):
        simulate(difficulty)
    return 0
