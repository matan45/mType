// getClass() without an import: every build brings lib/reflect in again.
class Probe {
    public constructor() { }
}

function describe(): string {
    return new Probe().getClass().getName();
}

print(describe());
