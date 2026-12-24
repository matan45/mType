// MYT-744: a call of a library's function or static method converts its
// arguments, binds its type arguments and chooses its overload as a call of the
// program's own does.
import lib "FunctionLib";

@EntryPoint
class App {
    public static function main(string[] args): void {
        print(half(3) + " " + weigh(new Golden()) + " " + weigh(null));
        print(heavier(g -> new Apple(g * 2), 21).grams + " " + show<Apple>(new Apple(5), a -> "shows " + a.grams));

        Crate<Golden> golden = crate<Golden>(new Golden());
        print(holds<Golden>(golden) + " " + holds<Apple>(golden));
        print(count(new Golden()) + ", " + count<Apple>(new Golden(), 5));
        Apple[] apples = [new Apple(1), new Golden()];
        print(kind(golden) + ", " + kind(apples) + ", " + kind(g -> new Apple(g + 1)));

        print(Tools::holds<Golden>(golden) + " " + Tools::holds<Apple>(golden) + " " + Tools::kind(golden) + " "
            + Tools::half(3) + " " + new Tools().keeps<Golden>(golden));

        // A lambda keeps its interface from one program to the other.
        Grower mine = g -> new Apple(g + 1);
        print(isGrower(mine) + " " + isGrower(App::theirs()) + " " + ((Grower) App::theirs()).grow(6).grams + " "
            + (shower<Apple>("a") isClassOf Shower<Apple>) + " " + (shower<Apple>("a") isClassOf Shower<Part>));

        float sum = 0.0;
        for (int i = 0; i < 3000; i++) { sum = sum + half(i % 2); }
        print(sum);
        App::wait();
    }

    public static function theirs(): Object { return grower(); }
    public static function async wait(): Promise<void> { Part part = await later(6); print(part.size); }
}
