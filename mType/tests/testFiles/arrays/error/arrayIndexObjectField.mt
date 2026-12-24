// MYT-738: the index of an element whose field is stored.
class Cell
{
    public int value = 1;

    public constructor() {}
}

Cell[] cells = [new Cell()];
cells["0"].value = 5;
