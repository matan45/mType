// MYT-699: a main that returns a promise is async
// Expected: Error - @EntryPoint requires a static main

@EntryPoint
class App {
    public static function main(string[] args): Promise<void> {
        return delay(1);
    }
}
