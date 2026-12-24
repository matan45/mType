// Value patterns are checked like the labels of a switch.
int count = 2;
match (count) {
    case 2 -> { print("two"); }
    case "two" -> { print("never"); }
}
