// Fixture for the host-API interface hierarchy test (interpreter callback):
// IGreeter is implemented by GreeterBase; GreeterChild inherits the
// implementation through extends. IRoot is five levels above IGreeter
// (MYT-742). IFarewell is declared but implemented by nobody, guarding against
// false positives. Declarations only — no output.

interface IRoot { }
interface ILevel1 extends IRoot { }
interface ILevel2 extends ILevel1 { }
interface ILevel3 extends ILevel2 { }
interface ILevel4 extends ILevel3 { }

interface IGreeter extends ILevel4 {
    function greet(): void;
}

interface IFarewell {
    function farewell(): void;
}

public class GreeterBase implements IGreeter {
    public constructor() { }

    @Override
    public function greet(): void {
        print("hello");
    }
}

public class GreeterChild extends GreeterBase {
    public constructor() : super() { }
}
