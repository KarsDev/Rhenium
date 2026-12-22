using collections.list

enum Kind:
    RAT
    GOBLIN
    ARCHER
    ORC
    DRAGON

enum Loot:
    POTION
    GOLD
    SWORD
    ARMOUR

struct Monster:
    kind: int
    x: mut int
    y: mut int
    hp: mut int
    maxHp: int
    awake: mut bool
    cooldown: mut int   
    windup: mut int     
    flash: mut int      
    aimX: mut int       
    aimY: mut int

struct Shot:
    x: mut int
    y: mut int
    dx: int
    dy: int
    fire: bool          
    timer: mut int
    alive: mut bool

struct Item:
    kind: int
    x: int
    y: int
    taken: mut bool

struct Hero:
    x: mut int
    y: mut int
    hp: mut int
    maxHp: mut int
    attack: mut int
    defense: mut int
    potions: mut int
    gold: mut int
    xp: mut int
    rank: mut int
    faceX: mut int
    faceY: mut int
    moveWait: mut int
    attackWait: mut int
    dashWait: mut int
    potionWait: mut int
    safe: mut int       
    flash: mut int
    swingTime: mut int  
    dashTime: mut int   


struct Popup:
    x: int
    y: int
    amount: int
    onHero: bool
    age: mut int


struct Input:
    dx: mut int
    dy: mut int
    attack: mut bool
    dash: mut bool
    potion: mut bool

func monsterHealth(kind: int) -> int:
    values = [8, 20, 15, 46, 220]
    return values[kind]

func monsterAttack(kind: int) -> int:
    values = [5, 9, 7, 15, 19]
    return values[kind]


func monsterSpeed(kind: int) -> int:
    values = [10, 16, 24, 26, 20]
    return values[kind]


func monsterWindup(kind: int) -> int:
    values = [12, 16, 24, 22, 26]
    return values[kind]

func monsterXp(kind: int) -> int:
    values = [3, 7, 9, 16, 100]
    return values[kind]
