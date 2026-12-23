// MYT-735: a variable is assigned before it is read.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Give { function give(): Apple; }
function f(): Apple {
    Apple a;
    Give g = () -> a;
    return g.give();
}
print(f().grams);
