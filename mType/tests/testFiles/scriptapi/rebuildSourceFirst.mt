// Two builds of one script, run from source (rebuildSourceSecond.mt).
interface Shape {
    function area(): int;
}

class Square implements Shape {
    public constructor() { }
    public function area(): int { return 1; }
}

function describe(): string {
    return "first build " + new Square().area();
}

print(describe());
