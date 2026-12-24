// A static field and an instance field have one name space: every use of the
// name found the instance's.
class Counter {
    public static int count = 0;
    private int count;
}
print("never");
