// MYT-724: getClass(), isInstance, isAssignableFrom and getSuperclass agree that
// a promise is an Object; Object's methods run reflectively on the values that
// have no class definition (arrays, promises).
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/InvocationTargetException.mt";

class Done {
    public int n;
    public constructor(int n) { this.n = n; }
    public function toString(): string { return "Done " + this.n; }
}

class Job {
    public constructor() { }
    public function async make(int n): Promise<Done> { return new Done(n); }
    public function async count(int n): Promise<Int> { return n; }
}

function async main(): Promise<Done> {
    Job job = new Job();
    Promise<Done> p = job.make(1);
    Object inlineForm = job.count(5);
    Class promise = Class::forName("Promise");
    Class object = Class::forName("Object");

    print(p.getClass().getName() + " " + (p.getClass() == promise) + " " + (inlineForm.getClass() == promise));
    print("super: " + (p.getClass().getSuperclass() == object));
    print("Object: " + object.isInstance(p) + " " + object.isAssignableFrom(p.getClass()));
    print("Promise: " + promise.isInstance(p) + " " + promise.isInstance(inlineForm) + " " + promise.isInstance(job));

    int[] numbers = [1, 2, 3];
    Object numbersObject = numbers;
    Method toText = object.getDeclaredMethod("toString", 0);
    Method hash = object.getDeclaredMethod("hashCode", 0);
    Method same = object.getDeclaredMethod("equals", 1);
    print("invoke: " + toText.invoke(p, []) + " " + toText.invoke(numbers, []));
    print("invoke hash: " + ((Int) hash.invoke(p, []) == p.hashCode()) + " " + ((Int) hash.invoke(numbers, []) == numbersObject.hashCode()));
    print("invoke equals: " + same.invoke(p, [p]) + " " + same.invoke(numbers, [numbers]) + " " + same.invoke(numbers, [p]));
    try {
        Class::forName("Job").getDeclaredMethod("make", 1).invoke(p, [new Int(1)]);
        print("unreachable");
    } catch (Exception e) {
        print(e.getMessage());
    }
    return new Done(0);
}

main();
