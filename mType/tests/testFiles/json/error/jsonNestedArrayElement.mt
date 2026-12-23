import * from "../../lib/json/Json.mt";

class Board {
    public int[][] cells;
    public constructor() { this.cells = new int[1][1]; }
}

Board board = Json::deserializeAs("{\"cells\": [[1, 2], 3]}", "Board");
