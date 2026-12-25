// MYT-757: a list in use, longer than the collector used to follow. The walk
// that gives the counts back stopped at 10000 waiting objects, and the values
// behind them were cleared as garbage.
class Data {
    public int id;
    public Data? twin;
    public constructor(int i) { this.id = i; this.twin = null; }
}

class Link {
    public Data? value;
    public Link? next;
    public constructor() { this.value = null; this.next = null; }
}

class Kept {
    public static Link? head = null;
}

function keep(int count): void {
    Link last = new Link();
    Kept::head = last;
    for (int i = 0; i < count; i++) {
        Data d = new Data(i);
        d.twin = new Data(-i);
        Link link = new Link();
        link.value = d;
        last.next = link;
        last = link;
    }
}

function lost(): int {
    int count = 0;
    Link? at = Kept::head;
    while (at != null) {
        Data? d = at.value;
        if (d != null && d.twin == null) { count++; }
        at = at.next;
    }
    return count;
}
