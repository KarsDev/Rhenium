using file
using number

global SCORE_FILE: str = "dungeon.scrawl"

func loadBest() -> int:
    file = init File(SCORE_FILE)
    if not file.exists():
        return 0

    reader = init FileReader(file)
    reader.open()
    best = reader.readInt32()
    reader.close()

    return best

func saveBest(points: int):
    file = init File(SCORE_FILE)
    if not file.exists():
        file.createNew()

    writer = init FileWriter(file)
    writer.open()
    writer.writeInt32(points)
    writer.close()
