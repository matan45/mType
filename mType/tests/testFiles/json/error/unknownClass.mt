// Test that deserializing to an unknown class throws an error

import * from "../../lib/json/Json.mt";

string json = "{\"__type\":\"NonExistentClass\",\"x\":42}";
// MYT-602: T is given explicitly; without it, inference of T for the static
// call fails at compile time and the unknown class is never reached.
Json::deserialize<Object>(json);
