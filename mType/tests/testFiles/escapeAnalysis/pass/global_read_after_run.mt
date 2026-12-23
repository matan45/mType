// The script's variables are globals when a function names them: the host
// calls the functions after the script's own code has ended.
class Log {
    public int n;
    public constructor(int n) { this.n = n; }
    public function bump(): int { this.n = this.n + 1; return this.n; }
}

Log log = new Log(1);
Log first = log;
final Log LAST = new Log(7);
for (int i = 0; i < 3; i++) { Log other = new Log(i); }

public function bump(): int { return log.bump(); }
public function readAlias(): int { Log noise = new Log(90); return first.n + noise.n; }
