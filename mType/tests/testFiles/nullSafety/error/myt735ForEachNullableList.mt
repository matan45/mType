// MYT-735: nullable elements need a nullable loop variable.
import * from "../../lib/collections/ArrayList.mt";
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
ArrayList<Apple?> apples = new ArrayList<Apple?>();
for (Apple a : apples) { print(a.grams); }
