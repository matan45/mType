// The second of two equal labels can never match.
int x = 5;
switch (x) {
    case 5: print("first"); break;
    case 6: print("six"); break;
    case 5: print("second"); break;
}
