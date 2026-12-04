// MYT-612: a case label must have the switch expression's type (int and
// float mix). `case 1:` on a bool switch compiled and matched only through
// the run-time rule `true == 1`, which is gone.
bool flag = true;
switch (flag) {
    case 0:
        print("false");
        break;
    case 1:
        print("true");
        break;
}
