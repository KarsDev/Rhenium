using file
using number

global SCORE_FILE: str = "dungeon_best.txt"

func loadBest() -> int:
    file = init File(SCORE_FILE)
    if not file.exists():
        return 0

    reader = init FileReader(file)
    reader.open()
    text = reader.readLine()
    reader.close()

    if len(text) == 0:
        return 0
    return Number::parseInt(text)

func saveBest(points: int):
    file = init File(SCORE_FILE)
    if not file.exists():
        file.createNew()

    writer = init FileWriter(file)
    writer.open()
    writer.write(intToStr(points))
    writer.close()
