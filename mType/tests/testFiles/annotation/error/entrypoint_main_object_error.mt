// MYT-699: main takes the arguments of the command line as a string[], not as an Object
// Expected: Error - @EntryPoint requires main(string[] args)

@EntryPoint
class App {
    public static function main(Object args): void {
        print("never");
    }
}
