// A hole may hold another interpolated string.
class Tag {
    public string name = "t";
    public constructor() {}
}

string c = "x";
int n = 3;
print($"a {$"b {c} d"} e");
print($"{$"{c}{c}"}{c}");
print($"{$"{$"{n}{n}"}!"}?");
print($"[{n > 2 ? $"big {n}" : $"small {n}"}]");
print($"{ $"{n}" + $"{n + 1}" }");
print($"brace \{ {$"\{{c}\}"} \}");
print($"{$"plain"} {$""}|");
print($"{"q"} {$"{"r"}"}");

Tag? tag = null;
print($"{tag?.name} {$"{tag?.name}"}");

string last = "";
for (int i = 0; i < 3000; i++) {
    last = $"{i}:{$"{i % 2 == 0 ? "even" : "odd"} {c}"}";
}
print(last);
