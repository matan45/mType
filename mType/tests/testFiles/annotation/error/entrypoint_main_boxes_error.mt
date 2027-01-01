// MYT-699: main takes the arguments of the command line as a string[], not as an array of the class String
// Expected: Error - @EntryPoint requires main(string[] args)

import * from "../../lib/primitives/String.mt";

@EntryPoint
class App {
    public static function main(String[] args): void {
        print("never");
    }
}
