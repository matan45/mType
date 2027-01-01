// MYT-699: the main of an @EntryPoint class may be async
// Expected: Pass - class has valid static async main(string[] args): Promise<void>

@EntryPoint
class App {
    public static function async main(string[] args): Promise<void> {
        print("arguments: " + args.length);
        await delay(1);
        print("Hello from async EntryPoint");
    }
}

await App::main(["one", "two"]);
