// Object's methods take their own number of arguments on every class.
class Pet {
}

function call(): void {
    print(new Pet().hashCode(1));
}
print("unreachable");
