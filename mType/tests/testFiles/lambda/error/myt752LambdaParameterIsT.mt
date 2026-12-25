// MYT-752 (2): x is a T of the function being compiled, not an Int.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Act<A> { function run(A value): void; }

class My<T> {
    public T value;

    public constructor(T value) { this.value = value; }

    public function each(Act<T> action): void { action.run(this.value); }
}

function <T> run(My<T> own): void { own.each(x -> { Int y = x; print(y); }); }

run<String>(new My<String>("s"));
