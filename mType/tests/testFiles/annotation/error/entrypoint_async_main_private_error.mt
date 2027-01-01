// MYT-699: an async main is public
// Expected: Error - @EntryPoint requires a static main

@EntryPoint
class App {
    private static function async main(string[] args): Promise<void> {
        await delay(1);
    }
}
