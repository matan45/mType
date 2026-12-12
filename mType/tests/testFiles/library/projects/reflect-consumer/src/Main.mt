// MYT-538: main-program side of the cross-library reflection canaries
// (LibraryTestSuite, "MYT-549 ..."). Class and Method come from ReflectLib,
// which imports them; this program does not import them a second time.
import lib "ReflectLib";

class MainGreeter {
    public constructor() { }

    public function greet(): string {
        return "main greeter";
    }
}

@EntryPoint
class App {
    public static function main(string[] args): void {
        App::libCallsMain();
        App::mainCallsLib();
    }

    // Code of the library invokes a method of this program.
    public static function libCallsMain(): void {
        print("c: " + Reflector::invokeNoArgs(new MainGreeter(), "MainGreeter", "greet"));
    }

    // Code of this program invokes a method of the library.
    public static function mainCallsLib(): void {
        Object[] noArgs = new Object[0];
        Object target = LibGreeter::create();
        print("d: " + Class::forName("LibGreeter").getMethod("greet", 0).invoke(target, noArgs));
    }
}
