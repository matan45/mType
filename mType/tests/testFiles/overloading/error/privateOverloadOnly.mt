// ERROR: only the private overload takes a string.
class Safe {
    public function open(int n): string { return "public int"; }
    private function open(string s): string { return "private string"; }
}
print(new Safe().open("s"));
