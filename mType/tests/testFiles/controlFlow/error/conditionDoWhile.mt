// The condition of a do loop is checked like that of a while loop.
class Page {
    public Page? next = null;
    public constructor() {}
}

Page? page = new Page();
int count = 0;
do {
    count++;
    page = page?.next;
} while (page);
print(count);
