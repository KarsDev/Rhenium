using errors.IndexOutOfBoundsError
using errors.IllegalArgumentError
/*
    A dynamically-sized contiguous collection of values.

    List<T> stores elements in a resizable array and automatically grows
    its internal storage as new items are added.

    Features:
    - O(1) indexed access
    - Amortized O(1) append operations
    - Automatic capacity growth
    - Generic over any element type T

    The List maintains two separate values:
    - size     : the number of elements currently stored
    - capacity : the amount of allocated storage available

    When the List becomes full, its capacity is automatically doubled.

    Example:
    nums = init List<int>()
    nums.add(10)
    nums.add(20)

    println(nums.get(0))
    println(nums.length())
*/

generic struct List<T>:
    items: mut ptr -> T
    size: mut int
    capacity: mut int

impl List<T>:
    // Creates a List with a given capacity
    init(capacity: mut int):
        if capacity <= 0:
            raise init IllegalArgumentError("Capacity must be positive")
        this.size = 0
        this.capacity = capacity
        this.items = init arr -> T(capacity)

    // Creates a List with default capacity (5)
    init():
        this.size = 0
        this.capacity = 5
        this.items = init arr -> T(this.capacity)

    // Resizes the List, doubling the capacity
    func resize() -> none:
        this.capacity *= 2
        newItems = init arr -> T(this.capacity)
        for i in range(this.size):
            newItems[i] = this.items[i]
        this.items = newItems

    // Adds an element to the List
    func add(v: T) -> none:
        if this.size == this.capacity:
            this.resize()
        this.items[this.size] = v
        this.size++
    
    // Gets an element at a given index
    func get(idx: int) -> T:
        if idx < 0 or idx >= this.size:
            raise init IndexOutOfBoundsError(idx, this.size)
        return this.items[idx]

    // Sets an element in the List at a given index
    func set(idx: int, v: T) -> none:
        if idx < 0 or idx >= this.size:
            raise init IndexOutOfBoundsError(idx, this.size)
        this.items[idx] = v

    // Inserts an element at a given index, creating space if necessary
    func insert(idx: int, v: T) -> none:
        if idx < 0 or idx > this.size:
            raise init IndexOutOfBoundsError(idx, this.size)
        if this.size == this.capacity:
            this.resize()
        for i in range(this.size, idx, -1):
            this.items[i] = this.items[i - 1]
        this.items[idx] = v
        this.size++

    // Removes an element at a given index
    func remove(idx: int) -> T:
        if idx < 0 or idx >= this.size:
            raise init IndexOutOfBoundsError(idx, this.size)
        val = this.items[idx]
        for i in range(idx, this.size - 1):
            this.items[i] = this.items[i + 1]
        this.size--
        return val

    // Removes and gets the last element from the List
    func pop() -> T:
        if this.size == 0:
            raise init IndexOutOfBoundsError(0, 0)

        this.size--
        return this.items[this.size]

    // Checks whether the List contains a specific element
    func contains(v: T) -> bool:
        for i in range(this.size):
            if this.items[i] == v:
                return true
        return false

    // Gets the index of an element in the List
    func indexOf(v: T) -> int:
        for i in range(this.size):
            if this.items[i] == v:
                return i
        return -1

    // Clears the List, setting its size to 0
    func clear() -> none:
        this.size = 0

    // Checks whether the List is empty
    func isEmpty() -> bool:
        return this.size == 0

    // Gives the length (or size) of the List. This can also be called using len(<List object>)
    func length() -> int:
        return this.size

    // Ensures the List can hold at least newCap elements without resizing
    func reserve(newCap: int) -> none:
        if newCap <= this.capacity:
            return
        newItems = init arr -> T(newCap)
        for i in range(this.size):
            newItems[i] = this.items[i]
        this.items = newItems
        this.capacity = newCap

    // Reduces capacity to match the current size
    func shrinkToFit() -> none:
        if this.size == this.capacity:
            return
        newItems = init arr -> T(this.size)
        for i in range(this.size):
            newItems[i] = this.items[i]
        this.items = newItems
        this.capacity = this.size
        
    // Calls the given lambda once for every element in the List, in order (index 0 to size - 1)
    func forEach(l: lambda(T) -> none) -> none:
        for i in range(this.size):
            item = this.get(i)
            l(item)

    /*
    * Sorts the List in place using a comparator lambda.
    * Stable merge sort: O(n log n)
    * cmp(a, b) must return a negative number if 'a' belongs before 'b',
    * zero if they are equivalent, and a positive number if a belongs after b
    * 
    * For example, with ascending integers: nums.sort(lambda(a: int, b: int) = a - b)
    */
    func sort(cmp: lambda(T, T) -> int) -> none:
        if len(this) < 2:
            return

        buf = init arr -> T(this.size)
        width: mut = 1
        while width < this.size:
            lo: mut = 0
            while lo < this.size:
                mid: mut = lo + width
                if mid > this.size:
                    mid = this.size
                hi: mut = lo + 2 * width
                if hi > this.size:
                    hi = this.size
                i: mut = lo
                j: mut = mid
                for k in range(lo, hi):
                    if i < mid and (j >= hi or cmp(this.items[i], this.items[j]) <= 0):
                        buf[k] = this.items[i]
                        i++
                    else:
                        buf[k] = this.items[j]
                        j++
                lo += 2 * width
            for k in range(this.size):
                this.items[k] = buf[k]
            width *= 2
    
    /*
    * Shuffles the List in place (Fisher-Yates, O(n)).
    * The same seed always produces the same order.
    */
    func shuffle(seed: int) -> none:
        state: mut = seed % 2147483647
        if state < 0:
            state = -state
        if state == 0:
            state = 1

        for i in range(this.size - 1, 0, -1):
            state = (state * 16807) % 2147483647
            j = state % (i + 1)
            tmp = this.items[i]
            this.items[i] = this.items[j]
            this.items[j] = tmp