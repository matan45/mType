// MYT-752: the loop variable says what the elements of a call are when only a
// lambda does. The error named the type parameter of the method: "element type 'R'".
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Collectors.mt";

class Animal {
    public int age;
    public constructor(int age) { this.age = age; }
    public function name(): string { return "animal" + this.age; }
}
class Dog extends Animal {
    public constructor(int age) : super(age) { }
    @Override public function name(): string { return "dog" + this.age; }
}
class Cat extends Animal {
    public constructor(int age) : super(age) { }
    @Override public function name(): string { return "cat" + this.age; }
}

interface Repository {
    function <R> each(Function<Animal, R> how): List<R>;
    function <R> array(Function<Animal, R> how): R[];
    function <T> listOf(T item): List<T>;
}
class Animals implements Repository {
    public constructor() { }
    public function <R> each(Function<Animal, R> how): List<R> {
        List<R> result = new ArrayList<R>();
        result.add(how.apply(new Dog(1)));
        result.add(how.apply(new Cat(2)));
        return result;
    }
    public function <R> array(Function<Animal, R> how): R[] {
        R[] result = new R[1];
        result[0] = how.apply(new Dog(3));
        return result;
    }
    public function <T> listOf(T item): List<T> {
        List<T> result = new ArrayList<T>();
        result.add(item);
        return result;
    }
}
function <A, B> each(List<A> list, Function<A, B> how): List<B> {
    List<B> result = new ArrayList<B>();
    for (A one : list) { result.add(how.apply(one)); }
    return result;
}
Repository repository = new Animals();
for (String name : repository.each(a -> a.name())) { print(name); }
for (Animal animal : repository.each(a -> a)) { print(animal.age); }
for (String name : repository.array(a -> a.name())) { print(name); }
for (Int number : repository.listOf(4)) { print(number); }
for (Animal animal : repository.listOf(new Dog(5))) { print(animal.name()); }
for (Object any : repository.listOf(new Dog(6))) { print(any != null); }
List<Int> numbers = repository.each(a -> a.age);
for (Int number : each(numbers, x -> x + 1)) { print(number); }
for (Int number : numbers.stream().collect(Collectors::toList<Int>())) { print(number); }
