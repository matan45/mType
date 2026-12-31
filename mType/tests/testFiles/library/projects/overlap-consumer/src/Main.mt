import * from "primitives/Int.mt";
import * from "exceptions/Exception.mt";
import lib "OverlapLib";

@EntryPoint
class App {
    public static function async overlap(): Promise<Int> {
        LibCalls calls = new LibCalls(2);
        Job job = async n -> {
            LibCalls::note("app" + n);
            await delay(30);
            LibCalls::note("app" + n + "+");
            return new Int(n);
        };
        Promise<Int> slow = LibCalls::step(1, 90);
        Promise<Int> fast = LibCalls::step(2, 1);
        Promise<Int> both = calls.both(job, 3);
        print("called: " + LibCalls::text);
        Promise<Int> failing = LibCalls::step(9, 150);
        string text = (await slow).getValue() + " " + (await fast).getValue() + " " + (await both).getValue();
        try {
            await failing;
        } catch (Exception e) {
            text = text + " " + e.getMessage();
        }
        print(text);
        print("then: " + LibCalls::text);
        return new Int(1);
    }

    public static function main(string[] args): void { App::overlap(); }
}
