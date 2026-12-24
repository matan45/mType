// MYT-738: a loop with a chain of three and more || or && is compiled.
class Cursor
{
    public int pos = 0;

    public constructor() {}

    public function skipBlanks(int[] text): int
    {
        int skipped = 0;
        while (this.pos < text.length)
        {
            int c = text[this.pos];
            if (c == 32 || c == 9 || c == 10 || c == 13)
            {
                skipped = skipped + 1;
            }
            else if (c > 64 && c < 91 && c != 70 && c != 75)
            {
                skipped = skipped + 100;
            }
            this.pos = this.pos + 1;
        }
        return skipped;
    }
}

bool on = true;
int asked = 0;

function isOn(int i): bool
{
    asked = asked + 1;
    return on && i % 2 == 0;
}

// The chains mix locals, a global and calls, which are only made when needed.
function count(int limit): int
{
    int hits = 0;
    for (int i = 0; i < limit; i++)
    {
        bool first = i == 3 || !on || i == limit - 1 || isOn(i);
        bool all = first && on && i > 2 && isOn(i + 1);
        if (first && !all)
        {
            hits = hits + i;
        }
        if (all)
        {
            hits = hits + 1000;
        }
    }
    return hits;
}

int[] text = new int[60];
for (int i = 0; i < 60; i++)
{
    text[i] = i % 5 == 0 ? 32 : 60 + i % 20;
}
int total = 0;
Cursor cursor = new Cursor();
for (int round = 0; round < 700; round++)
{
    cursor.pos = round % 50;
    total = total + cursor.skipBlanks(text);
    on = round % 3 != 0;
    total = total + count(12);
}
print(total);
print(asked);
print(count(2000));
