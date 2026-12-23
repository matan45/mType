// MYT-718: see twin-loop-lib/src/Twin.mt. AppTwin has to stay the first class.
import lib "TwinLoopLib";

class AppTwin {
    public static function run(int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) { sum = sum + 3; }
        return sum;
    }
}

@EntryPoint
class App {
    public static function main(string[] args): void {
        print(AppTwin::run(5000) + " " + LibTwin::run(5000) + " " + AppTwin::run(5000));
    }
}
