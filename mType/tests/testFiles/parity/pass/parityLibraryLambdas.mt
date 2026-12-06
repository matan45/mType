// MYT-592 / MYT-636: the libraryLambdas parity workload from source (and,
// registered as MTC_ROUNDTRIP, from .mtc). The .mtcLib and exe forms run the
// same code (parity/consumer, parity/exe): there the caller's lambdas live in
// another program than the library's.
import * from "../lib/src/Parity.mt";

class Caller {
    public static function triple(int v): int { return v * 3; }

    // Lambdas the library made, called here.
    public static function useLibraryLambdas(): void {
        Function<Int, Int> add = Parity::adder(10);
        int addSum = 0;
        for (int i = 0; i < 2000; i = i + 1) {
            addSum = addSum + add.apply(new Int(i % 10)).getValue();
        }
        print("returned lambda " + add.apply(new Int(4)) + " sum " + addSum);
        try {
            Parity::failing().apply(new Int(-2));
            print("no exception");
        } catch (IllegalStateException e) {
            print("caught " + e.getMessage());
        }
        print("after catch " + Parity::failing().apply(new Int(8)));
    }
}

Parity::libraryLambdas(x -> new Int(Caller::triple(x.getValue()) - 1));
Caller::useLibraryLambdas();

// Expected output:
// library lambda 7 sum 20000
// caller lambda 14 sum 25000
// stream of library lambda [3, 5, 7]
// returned lambda 18 sum 38000
// caught negative -2
// after catch 8
