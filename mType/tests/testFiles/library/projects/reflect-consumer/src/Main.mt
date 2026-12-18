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
        App::mainConstructsLib();
        App::mainCallsLibStatic();
        App::libTargetCatches();
        App::libClassIsObject();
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

    // MYT-549: a library class's constructor runs its bytecode.
    public static function mainConstructsLib(): void {
        Constructor ctor = Class::forName("LibCounter").getConstructor(1);
        Object[] ctorArgs = new Object[1];
        ctorArgs[0] = 41;
        Object counter = ctor.newInstance(ctorArgs);
        Object[] noArgs = new Object[0];
        print("e: " + Class::forName("LibCounter").getMethod("value", 0).invoke(counter, noArgs));
    }

    // MYT-549: a static method of the library.
    public static function mainCallsLibStatic(): void {
        Method shout = Class::forName("LibGreeter").getMethod("shout", 1);
        Object[] shoutArgs = new Object[1];
        shoutArgs[0] = "hey";
        Object loud = shout.invoke(null, shoutArgs);
        print("f: " + loud);
    }

    // MYT-549: an exception thrown and caught inside the library target.
    public static function libTargetCatches(): void {
        Method divide = Class::forName("LibThrower").getMethod("safeDivide", 2);
        Object thrower = Class::forName("LibThrower").getConstructor(0).newInstance(new Object[0]);
        Object[] divArgs = new Object[2];
        divArgs[0] = 7;
        divArgs[1] = 0;
        Object caught = divide.invoke(thrower, divArgs);
        divArgs[1] = 7;
        Object ok = divide.invoke(thrower, divArgs);
        print("g: " + caught + " / " + ok);
    }

    // MYT-648 (fixed with MYT-548's loader fix: a library class with no
    // recorded parent gets the implicit Object): a class of the library
    // converts to Object in this program's compile.
    public static function libClassIsObject(): void {
        Object greeter = new LibGreeter();
        print("h: " + Class::forName("LibGreeter").isInstance(greeter));
    }
}
