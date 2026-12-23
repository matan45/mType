// MYT-727: a Loop Variable Over Nullable Elements.
import * from "../../lib/collections/ArrayList.mt";
class Apple {
    public int grams = 4;
    public constructor() { }
}

ArrayList<Apple?> xs = new ArrayList<Apple?>();
print("unreachable");
for (Apple x : xs) { print(x.grams); }
