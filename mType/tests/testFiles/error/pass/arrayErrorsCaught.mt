// What an array access raises when its receiver, typed Object or by a type
// parameter, holds no array, and what else goes wrong with an array: each is an
// exception of lib/exceptions, with one text in interpreted and compiled code.
// Every access runs 1500 times, so most of them run compiled.
import * from "../../lib/exceptions/ClassCastException.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/NullPointerException.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";
import * from "../../lib/exceptions/UnsupportedOperationException.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Access { function run(): string; }
interface Task { function go(): int; }
class Box<T> { public T value; public constructor(T value) { this.value = value; } }
value class Point { public int x; public constructor(int x) { this.x = x; } }

function element(Object source): Object { return source[0]; }
function <T> elementOf(T source): Object { return source[1]; }
function store(Object target): void { target[0] = new Int(9); }
function <T> storeInto(T target, Int item): void { target[0] = item; }
function count(Object source): int { return source.length; }
function <T> countOf(T source): int { return source.length; }
function step(Object target): void { target[0]++; }
function async later(): Promise<Int> { return new Int(1); }

function sized(int n): int { int[] made = new int[n]; return made.length; }
function <T> sizedOf(T sample, int n): int { T[] made = new T[n]; return made.length; }
function grid(int rows, int columns): int { int[][] made = new int[rows][columns]; return made.length; }
function replaceRow(int[][] rows): void { rows[1] = new int[2]; }
function replaceAny(Object rows): void { rows[1] = new int[2]; }
function putBox(Object boxes, Object box): void { boxes[0] = box; }

int cleanups = 0;
function kindOf(Access access): string {
    try {
        return access.run();
    } catch (ClassCastException e) {
        return "ClassCastException: " + e.getMessage();
    } catch (NullPointerException e) {
        return "NullPointerException: " + e.getMessage();
    } catch (IndexOutOfBoundsException e) {
        return "IndexOutOfBoundsException: " + e.getMessage();
    } catch (IllegalArgumentException e) {
        return "IllegalArgumentException: " + e.getMessage();
    } catch (UnsupportedOperationException e) {
        return "UnsupportedOperationException: " + e.getMessage();
    } finally {
        cleanups = cleanups + 1;
    }
}

function show(string name, Access access): void {
    string first = kindOf(access);
    int same = 0;
    for (int i = 0; i < 1500; i++) { if (kindOf(access) == first) { same = same + 1; } }
    print(name + " " + same + " " + first);
}

Object five = new Int(5);
Object numbers = new int[2];
show("element", () -> "" + element(five));
show("element of a list", () -> "" + element(new Box<Int>(new Int(1))));
show("element of a value", () -> "" + element(new Point(1)));
show("element of a lambda", () -> { Task task = () -> 1; return "" + element(task); });
show("element of a promise", () -> "" + element(later()));
show("element of an array", () -> "" + element(numbers));
show("element of T", () -> "" + elementOf<Int>(new Int(3)));
show("element of T, an array", () -> "" + elementOf<int[]>(new int[2]));
show("element out of bounds", () -> "" + elementOf<int[]>(new int[1]));
show("element of an element", () -> "" + element(element(numbers)));
show("store", () -> { store(five); return "stored"; });
show("store into T", () -> { storeInto<String>(new String("text"), new Int(1)); return "stored"; });
show("step", () -> { step(five); return "stepped"; });
show("length", () -> "" + count(five));
show("length of an array", () -> "" + count(numbers));
show("length of T", () -> "" + countOf<Point>(new Point(4)));
show("size", () -> "" + sized(-1));
show("size of a T[]", () -> "" + sizedOf<Int>(new Int(1), -2));
show("size of a grid", () -> "" + grid(-3, -4));
show("size of its rows", () -> "" + grid(2, -4));
show("row", () -> { replaceRow(new int[2][2]); return "replaced"; });
show("row of an Object", () -> { replaceAny(new int[2][2]); return "replaced"; });
show("row of an array of rows", () -> { replaceAny(new int[2][]); return "replaced"; });
show("box of another type", () -> { putBox(new Box<Int>[1], new Box<String>(new String("a"))); return "put"; });
show("box of its type", () -> { putBox(new Box<Int>[1], new Box<Int>(new Int(1))); return "put"; });
print("cleanups " + cleanups);
