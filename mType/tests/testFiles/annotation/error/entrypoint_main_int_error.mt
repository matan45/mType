// MYT-699: main takes the arguments of the command line as a string[], not as an int
// Expected: Error - @EntryPoint requires main(string[] args)

@EntryPoint
class App {
    public static function main(int n): void {
        print("never");
    }
}
