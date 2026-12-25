// MYT-748 error: a call to a void function has no value, here as the
// subject of a switch.
function quiet(): void { print("ran"); }

switch (quiet()) {
    case 1: print("one"); break;
    default: print("other"); break;
}
