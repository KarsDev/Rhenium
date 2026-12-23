/*
<=------------------------=>|<=>|<=-----------------------=>
                    RHENIUM LANGUAGE REFERENCE
<=------------------------=>|<=>|<=-----------------------=>

This file documents almost every feature of the Rhenium Programming Language.

Almost every syntax feature, rule, and behavior supported by the
parser is demonstrated here.

*/

/*
<=------------------------=>|<=>|<=-----------------------=>
  MODULE SYSTEM
<=------------------------=>|<=>|<=-----------------------=>

Modules are imported with the keyword `using`.

Syntax:
    using <module>
    using <module> in <package>

- Modules are resolved using dot-notation
- Internally dots map to path separators
- `self` refers to the input file package
*/

using math
using list
using utils.helpers in "my_package"
using localModule in self

/*
Directory modules: mod.re

When a module name resolves to a directory rather than a single
file, the compiler looks for a file named `mod.re` at the root of
that directory and treats it as the entry point for the whole
package. This avoids having to name an internal file explicitly
and lets a directory be imported as one cohesive module.

Given the layout:

    utils/
      mod.re          <- entry point for the `utils` package
      helpers.re
      strings.re

The statement:

    using utils

resolves to `utils/mod.re`, NOT to an arbitrarily chosen file in
the directory. `mod.re` is typically used to re-export the pieces
of the package that should be publicly visible, for example:

    // utils/mod.re
    using utils.helpers in self
    using utils.strings in self

- If a directory has no `mod.re`, importing it directly is an error;
  you must `using` one of its files by name instead
  (e.g. `using utils.helpers`).
- `mod.re` is resolved automatically, so it is never named explicitly
  in a `using` statement.
- This mirrors the dot-notation -> path-separator rule above:
  `using utils` still maps to the `utils` directory, the compiler
  simply adds the `mod.re` lookup as the last resolution step.
*/

using utils // resolves to utils/mod.re if "utils.re" is not found

// The keyword 'export' is reserved for modules (files called "mod.re"), 
// and they use the following syntax:
// export <module>
export utils // exports utils.re in the same package

/*
<=------------------------=>|<=>|<=-----------------------=>
  BUILTIN AND INTERNAL DECLARATIONS
<=------------------------=>|<=>|<=-----------------------=>
*/

/*
Builtin functions bind RE functions to LLVM implementations.
They are declared using `_Builtin func`.
*/

_Builtin func toggleAlarm(msg: str) -> none = """
LLVM Implementation
"""

/*
IR declarations embed raw IR code.
*/

_IR """
LLVM Top code declarations
"""

/*
Native C++ bindings
*/

/*
 Loads the functions and the resource C++ file.
 This is usually only used by the compiler native interface.

 Using _Builtin doesn't actually define any function,
 making them not usable without the LLVM implementation
*/
_NativeCPP("math") int add(a: int, b: int) and int sub(a: int, b: int)

// If the C++ file is not in the resources it can be loaded with the extern keyword
// IMPORTANT: If the 'extern' keyword is used, the file extension MUST be specified
extern("math.cpp") _Builtin
// or
extern("math.cpp") int add(a: int, b: int)

/*
<=------------------------=>|<=>|<=-----------------------=>
  TYPES
<=------------------------=>|<=>|<=-----------------------=>

Supported type categories:
- Builtin types
- Struct types
- Pointer types
- Array types
- Lambda types
- Range types (Variables can't have range type)

Note:
    You don't need to specify the type when declaring a variable
*/

alpha: int = 10
beta: bool = true
gamma: char = 'x'
delta: str = "hello"

/*
Pointer types
Syntax:
    ptr -> <type>
*/

pointer_to_alpha: ptr -> int = ptr(alpha)

/*
Array types
Syntax:
    arr -> <type>
*/

arr_int: arr -> int = [1, 2, 3]

/*
Type queries
*/

// Get the string type reppresentation of the variable a
a_type: str = typeof(a)

/*
Type checking
*/

// Checks if a is an integer
is_int = a is int

// is can be associated with not for negation
not_int = a is not int


// We can also use is and is not with null
x = ptr(a) if is_int else null

x_is_null = x is null       // same as x == null
x_not_null = x is not null  // same as x != null

/*
<=------------------------=>|<=>|<=-----------------------=>
  VARIABLES AND ASSIGNMENT
<=------------------------=>|<=>|<=-----------------------=>

Assignment forms:
    x = value
    x: type = value
    x: mut [type] = value

Note:
    Variables are IMMUTABLE by default
*/

// Deduced type: int
int_five = 5
int_ten: int = 10

// Here the compiler deduces the 'int' type and sets 'z' as mutable
mutable_variable: mut = 15

/*
Global variables:
- Must be constant
- Cannot be mutable
*/

global PI_INT: int = 3

/*
<=------------------------=>|<=>|<=-----------------------=>
  EXPRESSIONS AND OPERATORS
<=------------------------=>|<=>|<=-----------------------=>
*/

/*
Binary operators
*/

sum = a + b
diff = a - b
prod = a * b
div = a / b

/*
Unary operators
*/

neg = -a
pos = +a
bitnot = ~a

/*
Ternary operator
Syntax:
    then_expr if condition else else_expr
*/

max = a if a > b else b

/*
 Prefix and postfix increment/decrement are also supported
*/
x = 12
y = x++ // y=12, x=13
z = --x // z=12, x=12

/*
<=------------------------=>|<=>|<=-----------------------=>
  FUNCTIONS
<=------------------------=>|<=>|<=-----------------------=>

Function declaration syntax:
    func name(params...) -> return_type:
*/

func add(a: int, b: int) -> int:
    return a + b

/*
Functions without explicit return type return `none`
*/

func log(msg: str):
    println(msg)

/*
Mutable parameters
*/

func increment(x: mut int):
    x = x + 1

/*
Function calls
*/

result = add(1, 2)
log("hello")

/*
Inline functions
*/

// inlines the functions after compilation, purely a performance choice
func write(l: str) -> none inline:
  println(l)

// Generic functions can be inlined too
generic func sum<T>(a: T, b: T) -> T inline:
    return a + b

/*
<=------------------------=>|<=>|<=-----------------------=>
  CONTROL FLOW
<=------------------------=>|<=>|<=-----------------------=>
*/

/*
If / Else / Else If
*/

idx = 0

if idx > 0:
    println("positive")
else if idx < 0:
    println("negative")
else:
    println("zero")

/*
While loops
*/

while idx < 10:
    idx += 1
    if idx == 5:
        continue
    if idx == 8:
        break

/*
For loops
*/

for i in range(0, 10):
    println(i)

/*
Range forms

range(<start>[, <end>[, <step>]])
*/

range(5)        // from 0 to 5
range(0, 5)     // from 0 to 5
range(0, 10, 2) // from 0 to 10 by incrementing by 2 every time (0, 2, 4, 6, 8, 10)

/*
For loops also work with arrays with fixed size
*/
objs = [0, 1, 2, 3, 4]
copied_objs = init arr -> int(5) // constant for iteration

for obj in objs:
    copied[obj] = obj

for c in copied_objs:
    println(c)

// For loops also support unnamed variables:

// Ignores the value of the current range index and just repeats the loop 10 times
for _ in range(10):
  println("next")

// When using collections we can use for loop directly (since they inherit the 'Iterable' trait)
lst = init List<int>()
lst.enqueue(1)
lst.enqueue(2)
lst.enqueue(3)

for item in lst:
  println(item)


/*
<=------------------------=>|<=>|<=-----------------------=>
  MATCH STATEMENTS
<=------------------------=>|<=>|<=-----------------------=>
*/

tw = 7

// prints 7
// if 'tw' was not in the range [1,9] it would have went to digit out of bounds
match tw:    
    1:
      println("one")
    2:
      println("two")
    3:
      println("three")
    4:
      println("four")
    5:
      println("five")
    6:
      println("six")
    7:
      println("seven")
    8:
      println("eight")
    9:
      println("nine")
    _:
      println("Digit out of bounds [1, 9]: " + tw)

/*
<=------------------------=>|<=>|<=-----------------------=>
  ARRAYS
<=------------------------=>|<=>|<=-----------------------=>
*/

nums = [1, 2, 3] // creates the static array

first = nums[0] // arrays start at index 0

nums[1] = 42 // sets the nums array index 1 ( nums[1] = 2 ) to 42

size = len(nums) // returns 3

/*
 The 'len' keyword can also be used to call the 'length' function in struct implementations
*/

lst = init List<int>()
for i in range(5):
  lst.add(i)

length = len(lst) // same as lst.length()

// Arrays can also be dynamic, their memory must be handled using the 'delete' keyword

dynarr = init arr -> int(5) // creates an int array of size 5

delete dynarr

/*
<=------------------------=>|<=>|<=-----------------------=>
  STRUCTS
<=------------------------=>|<=>|<=-----------------------=>
*/

/*
Struct declaration
*/

// Structs field can either be mutable (mut <type>) or immutable

struct Vec2:
    x: mut int
    y: mut int

// Builtin structs cannot be initialized and are usually used by the compiler
_Builtin struct NotInit:
    handle: anyptr

/*
Struct initialization
*/

v = init Vec2(3, 4) // Uses the default constructor, sets x=3 and y=4

/*
Field access
*/

vx = v.x
vy = v.y

/*
Struct methods

Use this.<var> to access the struct variable or this.<func>([params]) to call a function

The 'self' keyword is the reppresentation of the current struct pointer,
instead, the 'this' keyword reppresents the dereference of the self (@self)
*/

impl Vec2:
    // Constructors are optional, in this case it's redundant, but it's still a good practice
    init(x: int, y: int):
      this.x = x
      this.y = y

    func length() -> int:
        return this.x * this.x + this.y * this.y

    func scale(f: this):
        this.x *= f
        this.y *= f

/*
Method calls
*/

len2 = len(v) // v.length()
v.scale(2)

/*
<=------------------------=>|<=>|<=-----------------------=>
  POINTERS AND REFERENCES
<=------------------------=>|<=>|<=-----------------------=>
*/

/*
Reference creation
*/

rp = ptr(v)

// Type anyptr: pointer to any object
// anyptr is the C++ equivalent to void*
intptr = ptr(0x01C433)



/*
Dereference
*/

dv = @rp

/*
Dereference assignment
  Note:
    Dereferencing a pointer of a not-mutable variable will
    NOT change the variable's value. It will still retain its
    original value.
*/
@rp = init Vec2(0, 0)

/*
<=------------------------=>|<=>|<=-----------------------=>
  CASTING AND SIZE
<=------------------------=>|<=>|<=-----------------------=>
*/

casted = cast<int>(a) // casts 'a' to an integer

sz = sizeof(a) // gets the size of a, it's the equivalent of sizeof(int)

/*
<=------------------------=>|<=>|<=-----------------------=>
  ERROR HANDLING
<=------------------------=>|<=>|<=-----------------------=>
*/

/*
Raise exceptions
*/

raise "something went wrong" // prints the error
raise none // doesn't print anything

/*
Try / Catch
*/

try:
    raise "error"
catch:
    println("caught error")

// Raising custom errors
struct TestError inherits Error:
    msg: str

impl TestError:
    func message() -> str: // override
        return "Test Message \"" + msg + "\""

try:
    raise init TestError("Err") // raising a custom error
catch TestError: // catching for the same error
    println("Catched successfully")
catch:
    raise "Unreachable" // The raised error is always 'TestError'

// It is also possible to catch and get the raised error
try:
    raise init TestError("Err")
catch TestError errorVariable: // catching TestError and setting creating 'errorVariable' with the raised value
    println("Catched TestError with message: " + errorVariable.msg)


// Async blocks

t = async:
  b = 12
  println("b = " + b)

// Runs the block asynchronously
t.run()

// Async blocks with return type anyptr, implicitly ptr -> str
t2 = async(str):
  return "Hello World!"

// Waits for the thread to run and get the result asynchronously, casting it to a string
result = Thread::awaitAndCast<str>(t2)

// Prints "Hello World!"
println(@result)

// Variables in async blocks
s: mut = "FIRST"
x = async: // creates a snapshot of all the current variables, in this case only 's'
    println(s)
s = "SECOND"
x.run() // prints 'SECOND'


/*
<=------------------------=>|<=>|<=-----------------------=>
  GENERICS
<=------------------------=>|<=>|<=-----------------------=>
*/

// Declare a generic function with type 'T'
// T can be any type
generic func swap<T>(a: mut T, b: mut T):
    tmp = @a
    @a = @b
    @b = tmp

// Declare a generic struct with type 'T'
// T can be any type just like in functions
generic struct Box<T>:
    content: T

// Now just initialize the Box with the generic type <..>
b = init Box<int>(12)

/*
<=------------------------=>|<=>|<=-----------------------=>
  LAMBDA
<=------------------------=>|<=>|<=-----------------------=>
*/

// define lambda called square that takes a parameter called x with type int and multiplies it by itself
square = lambda(x: int) = x*x

// the lambda will be compiled as a function, so it's called as one

// call square lambda
v = square(2)

/*
<=------------------------=>|<=>|<=-----------------------=>
  NAMESPACES
<=------------------------=>|<=>|<=-----------------------=>
*/

// define namespace called Alpha
namespace Alpha:
  global I = -1

  func beta():
    println("called Alpha::beta()")

// calls function beta in namespace Alpha
Alpha::beta()

// gets the global variable I in namespace Alpha
Alpha::I

/*
<=------------------------=>|<=>|<=-----------------------=>
  TYPE
<=------------------------=>|<=>|<=-----------------------=>
*/

// creates an alias of ptr -> int
type IntPtr = ptr -> int

five: int = 5
five_ptr: IntPtr = ptr(five)

/*
<=------------------------=>|<=>|<=-----------------------=>
  ENUM
<=------------------------=>|<=>|<=-----------------------=>
*/

// declare enum colors
enum Colors:
  RED
  BLUE
  GREEN

// get field RED, equals to 0 as RED is index 0 in Colors
r = Colors.RED

// if we assign a constant to enums, getting fields return constants
enum Cars:
  MUSTANG = "Mustang"
  FORD = "Ford"
  FERRARI = "Ferrari"


/*
<=------------------------=>|<=>|<=-----------------------=>
  STRUCT INHERITANCE AND TRAITS
<=------------------------=>|<=>|<=----------------------=>
*/

// Defines trait Vehicle that requires a function called wroom
trait Vehicle:
  func wroom()

// Inherits all Vehicle function requirements
struct Car inherits Vehicle:
  name: str

impl Car:
  // Implements Vehicle#wroom()
  func wroom():
    println("The car is running")

// Define function wroomVehicle that accepts a T which must inherit Vehicle
generic func wroomVehicle<T inherits Vehicle>(vehicle: T):
  vehicle.wroom()

// If a struct must inherit multiple traits, they can be inherited by splitting them with ',':
struct Word inherits LetterContainer, Printable, Writeable:
  letters: arr -> char


/*
Generic traits

Traits can also accept generic type parameters.
This allows trait requirements to use types specified
when the trait is implemented.
*/

// Generic trait with one type parameter
generic trait Iterator<T>:
  func hasNext() -> bool
  func next() -> T

// Generic trait with multiple type parameters
generic trait Map<K, V>:
  func get(key: K) -> V
  func insert(key: K, value: V)

// Generic traits can be used as function constraints
generic func getNext<T inherits Iterator<int>>(iterator: T) -> int:
  return iterator.next()

// Generic traits can also be inherited by other traits
generic trait Iterable<T>:
  func iterator() -> Iterator<T>

// A generic trait can inherit another generic trait
generic trait Collection<T> inherits Iterable<T>:
  func add(value: T)
  func remove(value: T) -> bool
  func length() -> int

// Generic traits can be used alongside regular traits as constraints
generic func process<T inherits Collection<int>, Writeable>(value: T):
  value.add(10)
  println(value.length())

// Generic structs can inherit generic traits
generic struct ArrayList<T> inherits Iterable<T>:
  items: arr -> T

// Generic traits can also be combined with multiple inheritance
generic struct WordList<T> inherits Iterable<T>, Writeable:
  items: arr -> T


/*
<=------------------------=>|<=>|<=-----------------------=>
  EXTERN FUNCTION
<=------------------------=>|<=>|<=-----------------------=>
*/

// declares an extern (see C++ docs) function, name won't be mangled
extern func write():
    println("Hello World!")

/*
<=------------------------=>|<=>|<=-----------------------=>
  DELETE
<=------------------------=>|<=>|<=-----------------------=>
*/

// The `delete` keyword is used to release resources owned by an object.
// A delete block behaves similarly to a destructor and is called when
// `delete <object>` is executed.
// The destructor of struct variables that are instantiated in a block 
// is automatically called when it falls out of scope.

using memory
struct CharBuf:
    inner: mut ptr -> char
    length: mut int

impl CharBuf:
    init(s: str):
        this.length = len(s)

        raw = Memory::malloc(this.length + 1)
        chars = cast<ptr -> char>(raw)

        Memory::memcpy(raw, cast<ptr -> char>(s), this.length)
        chars[this.length] = '\0'

        this.inner = chars

    delete:
        if this.inner is not null:
            Memory::free(cast<anyptr>(this.inner))
            this.inner = null

        this.length = 0

    func getInner() -> str:
        if this.inner is null:
            return ""

        return strFromChars(this.inner, this.length)

buf = init CharBuf("Hello World")
delete buf
buf.getInner() // Safe after deletion (the object invalidates itself)

/*
<=------------------------=>|<=>|<=-----------------------=>
  ZERO
<=------------------------=>|<=>|<=-----------------------=>
*/

/*
 The 'zero' keyword is used for initializing a variable without explicitly passing the value.
 The format is zero <type>
 Using the same variable won't cause any error.
*/

i = zero int

j: CharBuf = zero // type is not required in explicit variable declarations

// 'zero' can also be used for function returns as it's considered a value, but the type is explicitly required
func test() -> int:
  return zero int // returns 0

/*
<=------------------------=>|<=>|<=-----------------------=>
  COPY
<=------------------------=>|<=>|<=-----------------------=>
*/
alpha = init CharBuf("Alpha")

// Runs a deep copy of 'alpha'
copied = copy(alpha)

/*
<=------------------------=>|<=>|<=-----------------------=>
  LABELS
<=------------------------=>|<=>|<=-----------------------=>
*/

/*
 Rhenium supports named breakable blocks, similar to labeled
 blocks in Java.

 Syntax:
    label <name>:
        <code>

 To exit a named block:
    break <name>

 A named break exits the target label, including when used inside nested loops or conditional statements.
*/

label outer:
    println("Entering outer block")

    for i in range(10):
        println("Iteration: " + i)

        if i == 3:
            println("Leaving outer block")
            break outer

        println("Continuing iteration")

    // This is skipped because break outer exits the label.
  println("etc..")

println("Execution continued after outer")

/*
 Labels can also be nested.
 A named break targets the enclosing label with the specificied name.
*/

label first:
    println("Inside first")

    label second:
        println("Inside second")
        break first

        // Unreachable, produces a compilation error
        println("This will not execute")

    // Also skipped: breaking first exits both blocks.

println("Outside both labels")

/*
 A label can be used inside a loop.
 Breaking the label does not break the surrounding loop.
*/

for i in range(3):
    label iteration:
        println("Starting iteration: " + i)

        if i == 1:
            break iteration

        println("Finished iteration: " + i)

    println("Loop continues: " + i)

/*
<=------------------------=>|<=>|<=-----------------------=>
  ENTRY POINT
<=------------------------=>|<=>|<=-----------------------=>
*/

func main() -> int:
    println("RE language reference executed successfully")
    return 0

// Entry point overload that receives command-line arguments
// argc is the argument count
// args is the default passed arguments
// args[0] is always the executable path
func main(argc: int, args: ptr -> str) -> int:
    println("Specified " + argc + " args:")
    for i in range(argc):
        println("   - " + args[i])
    
    return 0