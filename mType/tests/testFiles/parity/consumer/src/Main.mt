// MYT-592: the parity workloads called from a consumer exe; their code (and
// the standard library they use) comes precompiled from ParityLib.mtcLib.
import lib "ParityLib";

@EntryPoint
class App {
    public static function main(string[] args): void {
        Parity::collectionsCore();
        Parity::hashMapNativeAndUserKey();
        Parity::streamPipelineCollect();
        Parity::nullableTerminals();
        Parity::lambdaCapture();
        Parity::libraryLambdas(x -> new Int(App::triple(x.getValue()) - 1));
        App::useLibraryLambdas();
    }

    public static function triple(int v): int { return v * 3; }

    // MYT-636: lambdas the library made, called here.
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
