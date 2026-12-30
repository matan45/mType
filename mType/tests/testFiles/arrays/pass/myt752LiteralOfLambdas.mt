// MYT-752 (3): an array literal takes lambdas for a functional interface with
// type arguments. Each lambda is checked against them and keeps them at run
// time. It used to be refused as a covariance error.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Fn<A, B> { function apply(A a): B; }

class Steps<T> {
    public constructor() { }
    public function run(T value): T {
        Fn<T, T>[] steps = [x -> x, x -> { return x; }];
        T result = value;
        for (int i = 0; i < steps.length; i++) { result = steps[i].apply(result); }
        return result;
    }
}

Fn<Int, Int>[] steps = [x -> x, x -> x + 1, x -> x * 2];
print(steps[1].apply(4));
print(steps[2].apply(4));

Object first = steps[0];
print(first isClassOf Fn<Int, Int>);
print(first isClassOf Fn<String, String>);

print(new Steps<String>().run("same"));

int sum = 0;
for (int i = 0; i < 3000; i++) {
    Fn<Int, Int>[] pair = [x -> x + 1, x -> x + 2];
    sum = sum + pair[i % 2].apply(i).getValue();
}
print(sum);
