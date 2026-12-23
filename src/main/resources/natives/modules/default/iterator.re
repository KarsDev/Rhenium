generic trait Iterator<T>:
    func hasNext() -> bool
    func next() -> T

generic trait Iterable<T>:
    func iterator() -> Iterator<T>