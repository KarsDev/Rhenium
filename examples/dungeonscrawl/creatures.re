using collections.list

enum Kind:
    RAT
    GOBLIN
    ARCHER
    ORC
    DRAGON
    BAT
    SPIDER
    SKELETON
    SLIME
    SLIMELING
    BOMBER
    SHAMAN
    WRAITH
    MAGE
    TROLL
    GOLEM
    DEMON

enum Loot:
    POTION
    GOLD
    SWORD
    ARMOUR

enum Sfx:
    SWING
    HIT
    KILL
    HURT
    DASH
    ARROW
    FIRE
    ROAR
    GOLD
    PICKUP
    DRINK
    UPGRADE
    LEVELUP
    STAIRS
    DIE
    WIN

struct SoundEvent:
    id: int
    x: int
    y: int

impl SoundEvent:
    init(id: int, x: int, y: int):
        this.id = id
        this.x = x
        this.y = y

global KIND_COUNT: int = 17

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
    revived: mut bool

impl Monster:
    init(kind: int, x: int, y: int, hp: int):
        this.kind = kind
        this.x = x
        this.y = y
        this.hp = hp
        this.maxHp = hp
        this.awake = false
        this.cooldown = 30
        this.windup = 0
        this.flash = 0
        this.aimX = 0
        this.aimY = 0
        this.revived = false

struct Shot:
    x: mut int
    y: mut int
    dx: int
    dy: int
    fire: bool          
    source: int
    timer: mut int
    alive: mut bool

impl Shot:
    init(x: int, y: int, dx: int, dy: int, source: int):
        this.x = x
        this.y = y
        this.dx = dx
        this.dy = dy
        this.fire = source != Kind.ARCHER
        this.source = source
        this.timer = 0
        this.alive = true

struct Item:
    kind: int
    x: int
    y: int
    taken: mut bool

impl Item:
    init(kind: int, x: int, y: int):
        this.kind = kind
        this.x = x
        this.y = y
        this.taken = false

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

impl Hero:
    init():
        this.x = 0
        this.y = 0
        this.hp = 40
        this.maxHp = 40
        this.attack = 6
        this.defense = 1
        this.potions = 2
        this.gold = 0
        this.xp = 0
        this.rank = 1
        this.faceX = 1
        this.faceY = 0
        this.moveWait = 0
        this.attackWait = 0
        this.dashWait = 0
        this.potionWait = 0
        this.safe = 0
        this.flash = 0
        this.swingTime = 20
        this.dashTime = 75

struct Popup:
    x: int
    y: int
    amount: int
    onHero: bool
    age: mut int

impl Popup:
    init(x: int, y: int, amount: int, onHero: bool):
        this.x = x
        this.y = y
        this.amount = amount
        this.onHero = onHero
        this.age = 0

struct Input:
    dx: mut int
    dy: mut int
    attack: mut bool
    dash: mut bool
    potion: mut bool

impl Input:
    init():
        this.dx = 0
        this.dy = 0
        this.attack = false
        this.dash = false
        this.potion = false

func monsterHealth(kind: int) -> int:
    values = [8, 20, 15, 46, 220, 6, 14, 24, 34, 10, 16, 22, 26, 20, 60, 100, 55]
    return values[kind]

func monsterAttack(kind: int) -> int:
    values = [5, 9, 9, 15, 19, 4, 8, 10, 9, 6, 22, 6, 13, 13, 14, 22, 17]
    return values[kind]

func monsterSpeed(kind: int) -> int:
    values = [10, 16, 24, 26, 20, 6, 8, 18, 22, 12, 12, 20, 10, 24, 24, 34, 16]
    return values[kind]

func monsterWindup(kind: int) -> int:
    values = [12, 16, 24, 22, 26, 10, 8, 16, 18, 14, 24, 18, 14, 22, 20, 30, 16]
    return values[kind]

func monsterXp(kind: int) -> int:
    values = [3, 7, 9, 16, 100, 3, 6, 10, 9, 3, 8, 12, 14, 14, 22, 30, 24]
    return values[kind]

func monsterName(kind: int) -> str:
    values = ["rat", "goblin", "archer", "orc", "dragon", "bat", "spider", "skeleton", "slime", "slimeling", "bomber", "shaman", "wraith", "mage", "troll", "golem", "demon"]
    return values[kind]

func monsterFloor(kind: int) -> int:
    values = [1, 1, 2, 3, 999, 2, 3, 4, 6, 999, 7, 8, 9, 11, 12, 13, 14]
    return values[kind]

func isRanged(kind: int) -> bool:
    return kind == Kind.ARCHER or kind == Kind.DRAGON or kind == Kind.MAGE or kind == Kind.DEMON
