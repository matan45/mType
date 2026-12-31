// blockOn(promise) gives the value of the promise, in code that cannot await.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

function async five(): Promise<Int> {
    return new Int(5);
}

function async maybe(bool isThere): Promise<Int?> {
    if (isThere) {
        return new Int(3);
    }
    return null;
}

function async say(string text): Promise<void> {
    print(text);
}

interface Source {
    function get(): Int;
}

class Reader {
    public static Int shared = blockOn(five());
    public Int own = blockOn(five());
    public int sum;

    public constructor() {
        this.sum = blockOn(five()) + this.own;
    }

    public function read(): int {
        return blockOn(five());
    }

    public static function readStatic(): Int {
        return blockOn(five());
    }
}

class Child extends Reader {
    public constructor() : super() {
        this.sum = this.sum + blockOn(five());
    }
}

// The value unboxes where an int is needed.
int number = blockOn(five());
print(number + 1);
print(blockOn(five()));

Int? none = blockOn(maybe(false));
print(none == null);
print(blockOn(maybe(true)));

// A Promise<void> has no value; the call is a statement.
blockOn(say("void"));

Object anything = five();
print(blockOn((Promise<Int>) anything));

print(Reader::shared);
print(new Reader().sum);
print(new Child().sum);
print(new Reader().read());
print(Reader::readStatic());

Source source = () -> blockOn(five());
print(source.get());

// It works in an async function too, where await is the better choice.
function async main(): Promise<String> {
    return new String("in async code: " + blockOn(five()));
}
print(await main());
