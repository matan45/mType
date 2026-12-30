// MYT-718: Shared.mt is in the program and in the library.
import lib "SameNameLib";
import * from "Shared.mt";

@EntryPoint
class App {
    public static function main(string[] args): void {
        print("program " + new Shared().label(new Shared()));
        print(SharedUser::use());
        print("counter " + LibUser::counter());
    }
}
