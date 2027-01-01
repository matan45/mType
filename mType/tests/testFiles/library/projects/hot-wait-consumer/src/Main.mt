import * from "primitives/Int.mt";
import lib "HotWaitLib";

// Waits for the library, and the library for it.
class Mine implements Source {
    public function async next(int i): Promise<Int> {
        int own = i;
        Int value = await Taker::late(i);
        Taker::note("P", i);
        return new Int(value.getValue() + own);
    }
}

@EntryPoint
class App {
    public static function async takeAll(): Promise<Int> {
        Taker taker = new Taker();
        Mine mine = new Mine();
        Promise<Int>[] taken = new Promise<Int>[155];
        for (int i = 0; i < 155; i++) {
            taken[i] = taker.take(mine, i);
            Taker::note("c", i);
        }
        int sum = 0;
        for (int i = 0; i < 155; i++) {
            sum = sum + (await taken[i]).getValue();
        }
        print(Taker::trace + "sum " + sum);
        return new Int(sum);
    }

    public static function run(): void {
        Promise<Int> all = App::takeAll();
        print("called " + (all != null));
    }

    public static function main(string[] args): void {
        App::run();
    }
}
