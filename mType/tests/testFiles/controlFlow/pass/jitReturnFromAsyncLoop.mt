// MYT-738: a loop of an async function that returns or throws is compiled while
// it runs. The promise holds the returned value, once.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";

int steps = 0;

class Node
{
    public int value;

    public constructor(int value)
    {
        this.value = value;
    }
}

function async number(int k): Promise<Int>
{
    for (int i = 0; i < 1500; i++)
    {
        steps = steps + 1;
        if (i == k)
        {
            return i;
        }
        if (i > 1400)
        {
            return new Int(-i);
        }
    }
    return 7;
}

function async text(int k): Promise<String>
{
    string s = "";
    for (int i = 0; i < 1500; i++)
    {
        if (i % 300 == 0)
        {
            s = s + i;
        }
        if (i == k)
        {
            return s;
        }
    }
    return "end";
}

function async node(int k): Promise<Node?>
{
    for (int i = 0; i < 1500; i++)
    {
        if (i == k)
        {
            return new Node(i);
        }
        if (i > 1200)
        {
            return null;
        }
    }
    return null;
}

function async caught(int k): Promise<Int>
{
    int count = 0;
    try
    {
        for (int i = 0; i < 1500; i++)
        {
            count = count + 1;
            if (i == k)
            {
                throw new Exception("at " + count);
            }
            if (count > 1300)
            {
                return count;
            }
        }
    }
    catch (Exception e)
    {
        return count * 2;
    }
    return 0;
}

function async run(): Promise<Int>
{
    int sum = 0;
    for (int round = 0; round < 15; round++)
    {
        Int n = await number(round * 110);
        String s = await text(round * 110);
        Node? found = await node(round * 110);
        Int c = await caught(round * 110);
        print(n.getValue() + " " + s + " " + (found == null ? -1 : found.value) + " " + c.getValue());
        sum = sum + n.getValue() + c.getValue();
    }
    return new Int(sum);
}

function async main(): Promise<void>
{
    Int sum = await run();
    print(sum.getValue());
    print(steps);
}

main();
