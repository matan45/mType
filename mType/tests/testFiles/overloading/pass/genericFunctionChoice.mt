// MYT-744: the choice among generic overloads. Without a plain overload the
// function declared last ran, whatever the arguments were; a plain overload that
// did not fit hid the generic ones; and an array argument went to Object.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Box<T> { public T value; public constructor(T value) { this.value = value; } }
class Fruit { public constructor() { } }
class Apple extends Fruit { public constructor() : super() { } }

function <T> count(T a): string { return "one " + a; }
function <T> count(T a, int b): string { return "two " + a + " " + b; }
function <T> shape(Box<T> b): string { return "box"; }
function <T> shape(T[] a): string { return "array"; }
function <T> either(T v): string { return "any"; }
function either(Box<Int> b): string { return "box of Int"; }
function <T> list(T[] a): string { return "T[]"; }
function list(string[] a): string { return "string[]"; }
function <T> given(T v): string { return "one"; }
function <T> given(Box<T> v): string { return "box"; }
function <T, U> given(T v, U w): string { return "two"; }
function <A, B> swap(Box<A> a, Box<B> b): string { return "boxes"; }
function <A, B> swap(A[] a, Box<B> b): string { return "array and box"; }
function <A, B> swapped(Box<A> a, Box<B> b, B[] c): string { return swap<B, A>(b, a) + ", " + swap<B, A>(c, a); }
function kind(int[] a): string { return "int[]"; }
function kind(Apple[] a): string { return "Apple[]"; }
function kind(Object o): string { return "Object"; }

print(count(new Int(1)) + ", " + count(new Int(1), 5) + ", " + count<Int>(new Int(1)) + ", " + count<Int>(2, 5));
Fruit[] fruits = [new Apple()];
Apple[] apples = [new Apple()];
int[] ints = [1];
print(shape(new Box<Int>(new Int(1))) + " " + shape(fruits) + " " + shape<Fruit>(fruits));
print(either(new Box<Int>(new Int(1))) + ", " + either(new Int(1)) + ", " + either(new Box<String>(new String("s"))));
print(list(fruits) + " " + list(["s"]));
print(given<Fruit>(new Apple()) + " " + given<Int>(new Box<Int>(new Int(1))) + " " + given<Fruit, Int>(new Apple(), 1));
print(swapped<Int, String>(new Box<Int>(new Int(1)), new Box<String>(new String("s")), [new String("s")]));
print(kind(ints) + " " + kind(apples) + " " + kind(fruits) + " " + kind([1, 2]) + " " + kind(new Apple()));
