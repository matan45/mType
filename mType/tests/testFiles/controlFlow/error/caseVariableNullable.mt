class A { public constructor() {} }
int x = 2;
switch (x) {
    case 1: A? a = new A(); break;
    case 2: print(a == null); break;
}
