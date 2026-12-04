// MYT-612: a string case label never matches an int switch.
int code = 2;
switch (code) {
    case 1:
        print("one");
        break;
    case "2":
        print("two");
        break;
}
