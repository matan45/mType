// A variable declared in a switch with string labels ends with the switch.
string k = "a";
switch (k) {
    case "a": int n = 5; break;
}
print(n);
