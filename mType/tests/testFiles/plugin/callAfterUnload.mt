// MYT-754: run with the plugin of the tests loaded, which is unloaded between
// two calls of sum().
class App {
    public static function sevenMore(int i): int { int x = __pt_fixture_plus_seven(i); return x; }
    public static function sum(int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) { sum = sum + App::sevenMore(i); }
        return sum;
    }
}
print(App::sum(2000));
