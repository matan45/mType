// MYT-748 error: a call to a void function has no value, here as the
// subject of a match.
function quiet(): void { print("ran"); }

match (quiet()) {
    case 1 -> print("one");
    default -> print("other");
}
