import * from "../../lib/primitives/Int.mt";

// Casts inside generic functions: an Object cast to a type that mentions the
// function's own type parameter (`(Container<T>) o`), with the type argument
// given explicitly or inferred from the arguments. (MYT-630: repaired; it
// used `Container<?>` and `as`, which mType does not have.)
class Container<T> {
    private T item;

    public constructor(T item) {
        this.item = item;
    }

    public function getItem(): T {
        return this.item;
    }
}

function <T> identity(T value): T {
    return value;
}

function <T> extractFromContainer(Container<T> container): T {
    return container.getItem();
}

function <T> castAndExtract(Object erased): T {
    Container<T> typed = (Container<T>) erased;
    return typed.getItem();
}

function <T> createContainer(T value): Container<T> {
    return new Container<T>(value);
}

function main(): void {
    Int intValue = identity(new Int(42));
    print("Identity result: " + intValue);

    Container<Int> intContainer = new Container<Int>(new Int(100));
    Int extracted = extractFromContainer(intContainer);
    print("Extracted: " + extracted);

    Object erased = intContainer;
    Int castExtracted = castAndExtract<Int>(erased);
    print("Cast extracted: " + castExtracted);

    Container<Int> newContainer = createContainer(new Int(200));
    print("From new container: " + newContainer.getItem());

    Container<Int> chained = createContainer(identity(new Int(300)));
    Int chainedValue = extractFromContainer(chained);
    print("Chained result: " + chainedValue);

    print("Generic method inference cast successful");
}

main();

// Expected output:
// Identity result: 42
// Extracted: 100
// Cast extracted: 100
// From new container: 200
// Chained result: 300
// Generic method inference cast successful
