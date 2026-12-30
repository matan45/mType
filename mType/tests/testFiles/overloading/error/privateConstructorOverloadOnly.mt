// ERROR: only the private constructor takes a string.
class Safe {
    public constructor(int n) { }
    private constructor(string s) { }
}
new Safe("s");
