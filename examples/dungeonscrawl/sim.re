using creatures in self
using game in self
using bot in self

func simulate(difficulty: int):
    wins: mut = 0
    deaths: mut = 0
    stuck: mut = 0
    floors: mut = 0
    frames: mut = 0
    dragon: mut = 0
    for seed in range(1, 101):
        g = newGame(cast<long>(seed), difficulty)
        for t in range(36000):
            if isOver(g):
                break
            if g.choosing:
                chooseUpgrade(g, botUpgrade(g))
            input = botInput(g)
            update(g, input)
            frames++
        floors += g.depth
        if g.depth == LAST_FLOOR:
            dragon++
        if g.won:
            wins++
        else if g.hero.hp <= 0:
            deaths++
        else:
            stuck++
    println("difficulty " + difficulty + ": wins " + wins + " deaths " + deaths + " stuck " + stuck + " reached5 " + dragon + " avgfloor*100 " + floors + " frames " + frames)

func main() -> int:
    for difficulty in range(3):
        simulate(difficulty)
    return 0
