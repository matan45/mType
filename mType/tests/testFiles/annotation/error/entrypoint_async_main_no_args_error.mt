// MYT-699: an async main takes the arguments, as a main that is not async does
// Expected: Error - @EntryPoint requires a static main

@EntryPoint
class App {
    public static function async main(): Promise<void> {
        await delay(1);
    }
}
