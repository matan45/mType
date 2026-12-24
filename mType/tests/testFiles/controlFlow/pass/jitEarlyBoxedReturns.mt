// MYT-738: a function that returns an object, a value object or a string from
// several places of a loop is compiled.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Node
{
    public int value;
    public Node? next;

    public constructor(int value)
    {
        this.value = value;
        this.next = null;
    }
}

value class Pair
{
    public int left;
    public string right;

    public constructor(int left, string right)
    {
        this.left = left;
        this.right = right;
    }
}

function find(Node? head, int wanted): Node?
{
    Node? current = head;
    while (current != null)
    {
        if (current.value == wanted)
        {
            return current;
        }
        if (wanted < 0)
        {
            return null;
        }
        if (wanted > 90)
        {
            return head;
        }
        current = current.next;
    }
    return null;
}

function pair(int k): Pair
{
    string dots = "";
    for (int i = 0; i < 50; i++)
    {
        if (i == k)
        {
            return new Pair(i, dots);
        }
        if (i > 40)
        {
            return new Pair(-i, "late");
        }
        if (k < 0)
        {
            return new Pair(0, "none");
        }
        if (i % 10 == 0)
        {
            dots = dots + ".";
        }
    }
    return new Pair(7, "end");
}

function text(int k): string
{
    string s = "";
    for (int i = 0; i < 40; i++)
    {
        if (i == k)
        {
            return s + i;
        }
        if (i % 9 == 0)
        {
            s = s + "-";
        }
        if (k == -1 && i > 20)
        {
            return s;
        }
    }
    return "end" + s;
}

function any(int k): Object?
{
    for (int i = 0; i < 40; i++)
    {
        if (i == k)
        {
            return new Int(i);
        }
        if (i == 30)
        {
            return new Node(3);
        }
        if (k < -5)
        {
            return null;
        }
    }
    return null;
}

Node head = new Node(0);
Node tail = head;
for (int i = 1; i < 80; i++)
{
    Node node = new Node(i);
    tail.next = node;
    tail = node;
}

int sum = 0;
for (int round = 0; round < 700; round++)
{
    Node? node = find(head, round % 100 - 3);
    sum = sum + (node == null ? 1000 : node.value);
    Pair p = pair(round % 60 - 2);
    sum = sum + p.left + p.right.length();
    sum = sum + text(round % 50 - 1).length();
    Object? o = any(round % 45 - 8);
    if (o == null)
    {
        sum = sum + 5;
    }
    else if (o isClassOf Int)
    {
        sum = sum + 1;
    }
    else
    {
        sum = sum + 2;
    }
}
print(sum);
