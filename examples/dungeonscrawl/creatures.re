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

struct Shot:
    x: mut int
    y: mut int
    dx: int
    dy: int
    fire: bool          
    timer: mut int
    alive: mut bool

impl Shot:
    init(x: int, y: int, dx: int, dy: int, fire: bool):
        this.x = x
        this.y = y
        this.dx = dx
        this.dy = dy
        this.fire = fire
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
    values = [8, 20, 15, 46, 220]
    return values[kind]

func monsterAttack(kind: int) -> int:
    values = [5, 9, 9, 15, 19]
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
