// MYT-558: a method or constructor looked up through a closed generic type
// reports substituted return, parameter and Parameter types; a method's own
// type parameter (U) stays a type variable, and a composite mentioning it is
// erased (Pair<U, T> -> Pair). A bounded class parameter substitutes too. The
// substituted parameter types find the same Method again.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Pair<A, B> {
    public A first;
    public B second;

    public constructor(A first, B second) {
        this.first = first;
        this.second = second;
    }

    public function getFirst(): A {
        return this.first;
    }

    public function swap(B newFirst, A newSecond): Pair<B, A> {
        return new Pair<B, A>(newFirst, newSecond);
    }

    public function <U> withFirst(U other): Pair<U, B> {
        return new Pair<U, B>(other, this.second);
    }

    public function <U> keep(U other, B mine): U {
        return other;
    }
}

class Shape {
    public constructor() { }
}

class Square extends Shape {
    public constructor() : super() { }
}

class Holder<T extends Shape> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }

    public function get(): T {
        return this.item;
    }
}

function names(Class[] types): string {
    string text = "";
    for (int i = 0; i < types.length; i = i + 1) {
        if (i > 0) {
            text = text + ", ";
        }
        text = text + types[i].getName();
    }
    return "[" + text + "]";
}

Class pair = Class::forName("Pair<String, Int>");
print("getFirst: " + pair.getMethod("getFirst", 0).getReturnType().getName());
Method swap = pair.getMethod("swap", 2);
print("swap: " + names(swap.getParameterTypes()) + " -> " + swap.getReturnType().getName());
Parameter[] params = swap.getParameters();
print("swap parameters: " + params[0].getName() + ":" + params[0].getType().getName() + " " +
      params[1].getName() + ":" + params[1].getType().getName());
Method withFirst = pair.getMethod("withFirst", 1);
print("withFirst: " + names(withFirst.getParameterTypes()) + " -> " + withFirst.getReturnType().getName());
Method keep = pair.getMethod("keep", 2);
print("keep: " + names(keep.getParameterTypes()) + " -> " + keep.getReturnType().getName() +
      " U is type parameter=" + keep.getReturnType().isTypeParameter());
print("names: " + keep.getParameterTypeNames()[0] + ", " + keep.getParameterTypeNames()[1]);
print("by types: " + (pair.getMethod("swap", swap.getParameterTypes()) == swap));
Constructor ctor = pair.getConstructor(2);
print("constructor: " + names(ctor.getParameterTypes()) + " declared by " + ctor.getDeclaringClass().getName());

Class holder = Class::forName("Holder<Square>");
print("bounded: " + holder.getMethod("get", 0).getReturnType().getName() + ", open: " +
      Class::forName("Holder").getMethod("get", 0).getReturnType().getName());

// Expected output:
// getFirst: String
// swap: [Int, String] -> Pair<Int,String>
// swap parameters: newFirst:Int newSecond:String
// withFirst: [U] -> Pair
// keep: [U, Int] -> U U is type parameter=true
// names: U, B
// by types: true
// constructor: [String, Int] declared by Pair<String,Int>
// bounded: Square, open: T
