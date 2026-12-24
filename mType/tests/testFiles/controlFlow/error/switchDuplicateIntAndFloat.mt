// 2 and 2.0 are equal in a switch, as in `==`.
float x = 2.0;
switch (x) {
    case 2: print("int"); break;
    case 2.0: print("float"); break;
}
