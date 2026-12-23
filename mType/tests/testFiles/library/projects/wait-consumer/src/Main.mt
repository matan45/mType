import * from "primitives/Int.mt";
import lib "WaitLib";

@EntryPoint
class App {
    public static function async work(LibWaiter w): Promise<Int> {
        int total = 0;
        for (int i = 0; i < 305; i++) {
            total = total + (await LibWaiter::step(i)).getValue();
        }
        return new Int(total + (await w.sum(298, 5)).getValue());
    }

    // Not async: called by the host, or by the exe's launcher.
    public static function run(): void {
        LibWaiter w = new LibWaiter();
        Promise<Int> p = App::work(w);
        print("settled " + (p != null) + ", calls " + w.calls);
        App::show(p);
    }

    public static function async show(Promise<Int> p): Promise<Int> {
        Int v = await p;
        print("value " + v.getValue());
        return v;
    }

    public static function async again(): Promise<Int> {
        LibWaiter w = new LibWaiter();
        Int v = await App::work(w);
        print("awaited " + v.getValue() + ", calls " + w.calls);
        return v;
    }

    public static function main(string[] args): void {
        App::run();
        Promise<Int> p = App::again();
        print("main done " + (p != null));
    }
}
