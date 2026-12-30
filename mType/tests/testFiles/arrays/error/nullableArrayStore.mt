// MYT-749 error: a store to an array that may be null.
class Row { public int[]? cells = null; public constructor() { } }
Row row = new Row();
row.cells[0] = 1;
