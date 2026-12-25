import * from "../../lib/primitives/String.mt";

// MYT-752: a generic method takes its type arguments from the arguments, as a
// function does. This was an error ("requires explicit type arguments").

class Container {
    public function <T> identity(T value): T {
        return value;
    }
}

function main(): void {
    Container container = new Container();

    String result = container.identity(new String("hello"));
    print(result.getValue());
}

main();
