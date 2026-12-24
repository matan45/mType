Object? o = null;
match (o) {
    case null -> print("first");
    case Object x -> print("object");
    case null -> print("second");
}
