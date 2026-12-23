import * from "NetworkException.mt";

class DnsException extends NetworkException {
    public constructor(string msg) : super(msg) {
    }

    @Override
    public function toString(): string {
        return "DnsException: " + message;
    }
}
