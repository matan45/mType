// MYT-738: a value of a type parameter is not an array index.
import * from "../../lib/primitives/Int.mt";

class Table<T>
{
    private int[] numbers = [1, 2, 3];

    public constructor() {}

    public function at(T key): int
    {
        return this.numbers[key];
    }
}

print(new Table<Int>().at(new Int(1)));
