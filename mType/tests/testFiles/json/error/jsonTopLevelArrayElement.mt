import * from "../../lib/json/Json.mt";

int[] values = Json::deserializeAs("[1, \"two\"]", "int[]");
