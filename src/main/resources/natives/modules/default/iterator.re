/*
    Iterator<T>

    A generic interface for sequentially traversing a collection
    of elements of type T.

    An iterator maintains its own traversal state and provides
    methods for checking whether more elements are available
    and retrieving the next element.

    Functions:
    - hasNext() : Returns true if another element is available.
                  Returns false when the iteration is complete.
    - next()    : Returns the next element of type T and advances
                  the iterator to the following position.
*/
generic trait Iterator<T>:
    func hasNext() -> bool
    func next() -> T


/*
    Iterable<T>

    A generic interface for objects that can provide an iterator
    over their elements of type T.

    An iterable object acts as a source of elements that can be
    traversed sequentially through an Iterator<T>.

    Functions:
    - iterator() : Creates and returns an iterator capable of
                   traversing the object's elements.
*/
generic trait Iterable<T>:
    func iterator() -> Iterator<T>