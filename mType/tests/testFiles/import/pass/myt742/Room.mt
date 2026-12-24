import * from "./Area.mt";

function area(int width, int depth): int { return width * depth; }
function room(int side): int { return area(side) + area(side, 1); }
