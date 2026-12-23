// Test: \uXXXX escapes give UTF-8 text. A surrogate pair is one character; a
// lone surrogate is an error that names what is missing.
import * from "../../lib/json/Json.mt";
import * from "../../lib/exceptions/Exception.mt";

class Doc {
    public string text;
    public constructor() { this.text = ""; }
}

function read(string escaped): string {
    Doc d = Json::deserializeAs("{\"text\":\"" + escaped + "\"}", "Doc");
    return d.text;
}

function check(string escaped, string expected): void {
    string got = read(escaped);
    print(escaped + " -> " + got + " " + (got == expected) + " " + strLength(got));
}

function fails(string escaped): void {
    try {
        print("read " + read(escaped));
    } catch (Exception e) {
        print(escaped + ": " + e.getMessage());
    }
}

check("\\u0041\\u007a", "Az");
check("caf\\u00e9", "café");
check("\\u07FF\\u0800", "߿ࠀ");
check("\\u65e5\\u672C\\u8a9e", "日本語");
check("\\uFFFD", "�");
check("a\\uD83D\\uDE00b", "a😀b");
check("\\ud800\\udc00 \\uDBFF\\uDFFF", "𐀀 􏿿");
print(read("x\\u000ay") == "x\ny");

// What was read is written as it is, and reads back the same.
Doc d = Json::deserializeAs("{\"text\":\"\\u20ac\\uD834\\uDD1E\"}", "Doc");
print(Json::serialize(d));
Doc again = Json::deserializeAs(Json::serialize(d), "Doc");
print(again.text == d.text);

// An escaped key names the field.
Doc keyed = Json::deserializeAs("{\"t\\u0065xt\":\"by key\"}", "Doc");
print(keyed.text);

fails("\\uD83D");
fails("\\uD83Dx");
fails("\\uD83D\\n");
fails("\\uD83D\\u0041");
fails("\\uD83D\\uD83D");
fails("\\uDE00");
fails("\\uD83D\\uDE0");
fails("\\u12G4");
