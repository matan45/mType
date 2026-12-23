import * from "../../lib/json/Json.mt";
import * from "../../lib/exceptions/RuntimeException.mt";
// What is wrong with a JSON text or file is a RuntimeException the script can
// catch, whichever code (interpreted or compiled) makes the call.
class Item { public int n; public constructor() { this.n = 0; } }
class Loop { public Loop? next; public constructor() { this.next = null; } }

function read(string json, string type): Object { Object read = Json::deserializeAs(json, type); return read; }
function tryRead(string json, string type): string {
    try { read(json, type); return "no error"; }
    catch (RuntimeException e) { return e.getMessage(); }
}
function show(string json, string type): void { print(tryRead(json, type)); }

show("{oops}", "Item");
show("", "Item");
show("{\"n\": 1", "Item");
show("{\"n\": \"\\uZZZZ\"}", "Item");
show("{\"n\": \"one\"}", "Item");
show("{\"n\": 1}", "Missing");
try { print(Json::format("[1, 2")); } catch (RuntimeException e) { print(e.getMessage()); }

string deep = "[";
for (int i = 0; i < 14; i++) { deep = deep + deep; }
show(deep, "Item[]");

Loop loop = new Loop();
loop.next = loop;
try { print(Json::compact(loop)); } catch (RuntimeException e) { print(e.getMessage()); }
try { Item _none = Json::readFromFile("no/such/file.json", "Item"); print("no error"); }
catch (Exception e) { print(e.getMessage()); }

int caught = 0;
int good = 0;
for (int i = 0; i < 1500; i++) {
    string answer = tryRead(i % 3 == 0 ? "{\"n\": 1}" : i % 3 == 1 ? "{\"n\": true}" : "{", "Item");
    if (answer == "no error") { good = good + 1; } else { caught = caught + 1; }
}
print("caught " + caught + ", good " + good);
