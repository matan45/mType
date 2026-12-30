// The program's own file: `indexOf` is the program's function here too.
class Finder {
    public constructor() { }
    public function find(string text): int { return indexOf(text); }
}

function indexOf(string text): int { return 100 + strLength(text); }
