// MYT-744: nothing would bind the type parameter.
interface Pair<A, B> { function first(A a): B; }
interface Same<T> extends Pair { }
