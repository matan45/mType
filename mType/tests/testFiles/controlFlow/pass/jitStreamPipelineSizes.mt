// MYT-738: a stream pipeline ends when the loop of its terminal operation and
// the loops of its iterators are compiled while they run. MYT-254 reported that
// it could run forever from about 6 elements on.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

function sequence(int size): ArrayList<Int>
{
    ArrayList<Int> list = new ArrayList<Int>();
    for (int i = 0; i < size; i++)
    {
        list.add(new Int(i));
    }
    return list;
}

function filtered(ArrayList<Int> list): int
{
    return list.stream().filter(x -> x.getValue() % 2 == 0).map(x -> new Int(x.getValue() * 3)).count();
}

function lastOnly(ArrayList<Int> list): int
{
    return list.stream().filter(x -> x.getValue() == list.size() - 1).count();
}

function distinct(ArrayList<Int> list): int
{
    return list.stream().map(x -> new Int(x.getValue() % 5)).distinct().count();
}

function nested(ArrayList<Int> list): int
{
    return list.stream().filter(x -> x.getValue() < 3)
        .flatMap<Int>(x -> Streams::fromIterable<Int>(list).filter(y -> y.getValue() != 1)).count();
}

int[] sizes = [0, 1, 2, 5, 6, 7, 10, 16, 33, 64];
for (int s = 0; s < sizes.length; s++)
{
    ArrayList<Int> list = sequence(sizes[s]);
    int a = 0;
    int b = 0;
    int c = 0;
    int d = 0;
    for (int round = 0; round < 120; round++)
    {
        a = a + filtered(list);
        b = b + lastOnly(list);
        c = c + distinct(list);
        d = d + nested(list);
    }
    print(sizes[s] + " " + a + " " + b + " " + c + " " + d);
}

// Terminal operations that are called once: only their loops are compiled.
int seen = 0;
Streams::range(0, 3000).filter(x -> x.getValue() % 3 != 0).forEach(x -> { seen = seen + x.getValue(); });
Int summed = Streams::range(0, 3000).map(x -> new Int(x.getValue() % 7)).reduce(new Int(0), (x, y) -> new Int(x.getValue() + y.getValue()));
Int[] doubled = Streams::range(0, 3000).map(x -> new Int(x.getValue() * 2)).toArray();
print(seen + " " + summed.getValue() + " " + doubled.length + " " + doubled[2999].getValue());
