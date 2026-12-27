// Literals that only the arguments of a call refer to.
class Words {
    public function same(string a, string b): bool {
        return a == b;
    }
}

function pick(string word, int i): string {
    if (i % 2 == 0) { return word; }
    return "odd";
}

Words words = new Words();
int equal = 0;
int odd = 0;
for (int i = 0; i < 20000; i++) {
    if (words.same("literalArguments first", "literalArguments second")) { equal++; }
    if (words.same("literalArguments first", "literalArguments first")) { equal++; }
    if (pick("literalArguments third", i) == "odd") { odd++; }
}
print(equal + " " + odd + " " + pick("literalArguments third", 2));
