// MYT-549: reflective calls in a hot loop give the same answers in both tiers
// (every test runs with and without the JIT; 20000 iterations reach OSR).
// Covers the interop entry's dispatch (an override runs for a subclass
// receiver), a static invoke, construction through a constructor that runs
// bytecode, a target that throws now and then (caught in the loop, with a
// finally), and an invoke from inside a lambda.
import * from "../../lib/reflect/Class.mt";

class Shape {
    public int side;

    public constructor(int side) {
        this.side = side;
    }

    public function area(): int {
        return this.side * this.side;
    }

    public static function twice(int x): int {
        return x * 2;
    }
}

class Square extends Shape {
    public constructor(int side) : super(side) {
    }

    public function area(): int {
        return this.side * this.side + 1;
    }
}

class Risky {
    public constructor() {
    }

    public function check(int i): int {
        if (i % 1000 == 0) {
            throw new IllegalArgumentException("bad " + i);
        }
        return i % 7;
    }
}

interface IntFn {
    function apply(int x): int;
}

Method area = Class::forName("Shape").getMethod("area", 0);
Method twice = Class::forName("Shape").getMethod("twice", 1);
Constructor squareCtor = Class::forName("Square").getConstructor(1);
Method check = Class::forName("Risky").getMethod("check", 1);

Shape base = new Shape(3);
Shape square = new Square(3);
Risky risky = new Risky();
int[] none = new int[0];

IntFn viaLambda = x -> {
    int[] lambdaArgs = new int[1];
    lambdaArgs[0] = x;
    int doubled = __reflect_invokeStaticMethod(twice.getClassHandle(), twice.getNativeHandle(), lambdaArgs, true);
    return doubled;
};

int areaSum = 0;
int staticSum = 0;
int builtSum = 0;
int checkSum = 0;
int caught = 0;
int finallies = 0;
int lambdaSum = 0;
for (int i = 0; i < 20000; i = i + 1) {
    Object receiver = base;
    if (i % 2 == 1) {
        receiver = square;
    }
    int a = __reflect_invokeMethod(receiver, area.getNativeHandle(), none, true);
    areaSum = areaSum + a;

    int[] one = new int[1];
    one[0] = i % 50;
    int t = __reflect_invokeStaticMethod(twice.getClassHandle(), twice.getNativeHandle(), one, true);
    staticSum = staticSum + t;

    if (i % 100 == 0) {
        int[] sideArg = new int[1];
        sideArg[0] = (i / 100) % 10 + 1;
        Object made = __reflect_newInstanceWithArgs(squareCtor.getClassHandle(), squareCtor.getNativeHandle(),
                                                    sideArg, true);
        int builtArea = __reflect_invokeMethod(made, area.getNativeHandle(), none, true);
        builtSum = builtSum + builtArea;
    }

    try {
        int[] checkArg = new int[1];
        checkArg[0] = i;
        int c = __reflect_invokeMethod(risky, check.getNativeHandle(), checkArg, true);
        checkSum = checkSum + c;
    } catch (InvocationTargetException e) {  // MYT-552: the target's exception, wrapped
        caught = caught + 1;
    } finally {
        finallies = finallies + 1;
    }

    if (i % 500 == 0) {
        lambdaSum = lambdaSum + viaLambda.apply(i);
    }
}

print("area sum: " + areaSum);
print("static sum: " + staticSum);
print("built sum: " + builtSum);
print("check sum: " + checkSum);
print("caught: " + caught + ", finally blocks: " + finallies);
print("lambda sum: " + lambdaSum);

// Expected output:
// area sum: 190000
// static sum: 980000
// built sum: 7900
// check sum: 59935
// caught: 20, finally blocks: 20000
// lambda sum: 780000
